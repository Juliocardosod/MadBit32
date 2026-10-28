#ifndef MADBIT_GITHUB_ACTIVITY_H
#define MADBIT_GITHUB_ACTIVITY_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <string.h>

struct GitHubUpdate {
    uint8_t completedMilestones;
    bool hasNotice;
    String noticeTitle;
    String noticeDetail;

    GitHubUpdate() : completedMilestones(0), hasNotice(false) {}
};

class GitHubActivity {
public:
    GitHubActivity()
        : baselineOwn_(false), baselineReceived_(false), attempted_(false),
          lastAttempt_(0), lastSuccess_(0), hasSuccess_(false),
          lastHttpStatus_(0), status_("Aguardando configuracao") {}

    void begin() {
        preferences_.begin("madbit", false);
        lastOwnEventId_ = preferences_.getString("gh_events_id", "");
        lastReceivedEventId_ = preferences_.getString("gh_recv_id", "");
        baselineOwn_ = preferences_.getBool("gh_events_base", false);
        baselineReceived_ = preferences_.getBool("gh_recv_base", false);
    }

    void resetForNewToken() {
        lastOwnEventId_ = "";
        lastReceivedEventId_ = "";
        baselineOwn_ = false;
        baselineReceived_ = false;
        attempted_ = false;
        hasSuccess_ = false;
        lastAttempt_ = 0;
        preferences_.remove("gh_events_id");
        preferences_.remove("gh_recv_id");
        preferences_.remove("gh_events_base");
        preferences_.remove("gh_recv_base");
        status_ = "Token salvo; aguardando consulta";
    }

    void refreshAfterReconnect() {
        attempted_ = false;
        lastAttempt_ = 0;
    }

    bool pollDue(uint32_t now, uint8_t intervalMinutes) const {
        uint32_t intervalMs = static_cast<uint32_t>(intervalMinutes) * 60000UL;
        if (intervalMinutes < 5) intervalMs = 5UL * 60000UL;
        if (intervalMinutes > 60) intervalMs = 60UL * 60000UL;
        return !attempted_ || now - lastAttempt_ >= intervalMs;
    }

    bool update(const String& token, bool enabled, bool notificationsEnabled,
                bool xpEnabled, bool wifiConnected, uint8_t intervalMinutes,
                uint32_t now, GitHubUpdate& result) {
        result = GitHubUpdate();
        if (!enabled) {
            status_ = "Monitor desativado";
            return false;
        }
        if (!token.length()) {
            status_ = "Cadastre um token somente leitura";
            return false;
        }
        if (!wifiConnected) {
            status_ = "Aguardando Wi-Fi";
            return false;
        }

        uint32_t intervalMs = static_cast<uint32_t>(intervalMinutes) * 60000UL;
        if (intervalMinutes < 5) intervalMs = 5UL * 60000UL;
        if (intervalMinutes > 60) intervalMs = 60UL * 60000UL;
        if (attempted_ && now - lastAttempt_ < intervalMs) return false;

        attempted_ = true;
        lastAttempt_ = now;
        status_ = "Consultando GitHub...";

        DynamicJsonDocument document(49152);
        int statusCode = 0;
        if (!fetch("events", token, document, statusCode)) {
            setError(statusCode);
            return true;
        }
        processOwnEvents(document.as<JsonArray>(), xpEnabled, result);

        document.clear();
        statusCode = 0;
        if (!fetch("received_events", token, document, statusCode)) {
            setError(statusCode);
            return true;
        }
        processReceivedEvents(document.as<JsonArray>(), notificationsEnabled,
                              result);

        bool missingPermission = false;
        for (uint8_t page = 1; page <= 10; ++page) {
            document.clear();
            statusCode = 0;
            const String reposUrl = String("https://api.github.com/user/repos") +
                "?per_page=100&page=" + String(page) + "&sort=updated";
            if (!fetchUrl(reposUrl, token, document, statusCode,
                          FILTER_REPOSITORIES)) {
                setError(statusCode);
                return true;
            }
            const JsonArray repos = document.as<JsonArray>();
            scanRepositories(repos, token, notificationsEnabled, result,
                             missingPermission);
            if (repos.size() < 100) break;
        }

        lastSuccess_ = now;
        hasSuccess_ = true;
        lastHttpStatus_ = HTTP_CODE_OK;
        status_ = missingPermission
            ? "Actions/PR: permissao ou limite API"
            : "Sincronizado; eventos podem atrasar";
        return true;
    }

    const String& status() const { return status_; }
    bool hasSuccessfulSync() const { return hasSuccess_; }
    uint32_t lastSuccessAt() const { return lastSuccess_; }
    int lastHttpStatus() const { return lastHttpStatus_; }

private:
    enum FilterKind {
        FILTER_EVENTS,
        FILTER_REPOSITORIES,
        FILTER_WORKFLOWS,
        FILTER_PULL_REQUESTS
    };

    static const char* const USERNAME;
    static const char* const ROOT_CA;

    Preferences preferences_;
    String lastOwnEventId_;
    String lastReceivedEventId_;
    String status_;
    bool baselineOwn_;
    bool baselineReceived_;
    bool attempted_;
    uint32_t lastAttempt_;
    uint32_t lastSuccess_;
    bool hasSuccess_;
    int lastHttpStatus_;

    bool fetch(const char* feed, const String& token,
               DynamicJsonDocument& document, int& statusCode) {
        const String url = String("https://api.github.com/users/") + USERNAME +
            "/" + feed + "?per_page=30";
        return fetchUrl(url, token, document, statusCode, FILTER_EVENTS);
    }

    bool fetchUrl(const String& url, const String& token,
                  DynamicJsonDocument& document, int& statusCode,
                  FilterKind filterKind) {
        WiFiClientSecure client;
        client.setCACert(ROOT_CA);
        client.setTimeout(5000);

        HTTPClient http;
        http.setTimeout(5000);
        http.setReuse(false);
        if (!http.begin(client, url)) {
            statusCode = -1;
            return false;
        }
        http.addHeader("Accept", "application/vnd.github+json");
        http.addHeader("Authorization", String("Bearer ") + token);
        http.addHeader("X-GitHub-Api-Version", "2022-11-28");
        statusCode = http.GET();
        lastHttpStatus_ = statusCode;
        if (statusCode != HTTP_CODE_OK) {
            http.end();
            return false;
        }

        StaticJsonDocument<2048> filter;
        if (filterKind == FILTER_EVENTS) {
            JsonObject event = filter[0].to<JsonObject>();
            event["id"] = true;
            event["type"] = true;
            event["actor"]["login"] = true;
            event["repo"]["name"] = true;
            event["payload"]["action"] = true;
            event["payload"]["issue"]["number"] = true;
            event["payload"]["issue"]["title"] = true;
            event["payload"]["issue"]["pull_request"] = true;
            event["payload"]["assignee"]["login"] = true;
            event["payload"]["assignees"][0]["login"] = true;
            event["payload"]["pull_request"]["number"] = true;
            event["payload"]["pull_request"]["title"] = true;
            event["payload"]["pull_request"]["merged"] = true;
            event["payload"]["pull_request"]["user"]["login"] = true;
            event["payload"]["review"]["state"] = true;
            event["payload"]["release"]["tag_name"] = true;
        } else if (filterKind == FILTER_REPOSITORIES) {
            JsonObject repo = filter[0].to<JsonObject>();
            repo["id"] = true;
            repo["full_name"] = true;
        } else if (filterKind == FILTER_WORKFLOWS) {
            filter["workflow_runs"][0]["id"] = true;
            filter["workflow_runs"][0]["name"] = true;
            filter["workflow_runs"][0]["conclusion"] = true;
            filter["workflow_runs"][0]["status"] = true;
            filter["workflow_runs"][0]["run_attempt"] = true;
        } else {
            JsonObject pull = filter[0].to<JsonObject>();
            pull["number"] = true;
            pull["title"] = true;
            pull["updated_at"] = true;
            pull["requested_reviewers"] = true;
        }

        const DeserializationError error = deserializeJson(
            document, http.getStream(), DeserializationOption::Filter(filter));
        http.end();
        if (error) statusCode = -2;
        return !error;
    }

    void processOwnEvents(JsonArray events, bool xpEnabled,
                          GitHubUpdate& result) {
        if (!events.size()) {
            if (!baselineOwn_) {
                baselineOwn_ = true;
                preferences_.putString("gh_events_id", "");
                preferences_.putBool("gh_events_base", true);
            }
            return;
        }
        const String newestId = String(events[0]["id"] | "");
        if (!baselineOwn_) {
            lastOwnEventId_ = newestId;
            baselineOwn_ = true;
            preferences_.putString("gh_events_id", lastOwnEventId_);
            preferences_.putBool("gh_events_base", true);
            return;
        }

        bool foundCursor = false;
        uint8_t examined = 0;
        for (JsonObject event : events) {
            const String id = String(event["id"] | "");
            if (id == lastOwnEventId_) {
                foundCursor = true;
                break;
            }
            if (++examined > 20) break;
            if (xpEnabled && result.completedMilestones < 3 &&
                isCompletedMilestone(event)) {
                ++result.completedMilestones;
            }
        }
        (void)foundCursor;
        lastOwnEventId_ = newestId;
        preferences_.putString("gh_events_id", lastOwnEventId_);
    }

    void processReceivedEvents(JsonArray events, bool notificationsEnabled,
                               GitHubUpdate& result) {
        if (!events.size()) {
            if (!baselineReceived_) {
                baselineReceived_ = true;
                preferences_.putString("gh_recv_id", "");
                preferences_.putBool("gh_recv_base", true);
            }
            return;
        }
        const String newestId = String(events[0]["id"] | "");
        if (!baselineReceived_) {
            lastReceivedEventId_ = newestId;
            baselineReceived_ = true;
            preferences_.putString("gh_recv_id", lastReceivedEventId_);
            preferences_.putBool("gh_recv_base", true);
            return;
        }

        uint8_t examined = 0;
        for (JsonObject event : events) {
            const String id = String(event["id"] | "");
            if (id == lastReceivedEventId_) break;
            if (++examined > 20) break;
            if (notificationsEnabled && !result.hasNotice) {
                makeNotice(event, result);
            }
        }
        lastReceivedEventId_ = newestId;
        preferences_.putString("gh_recv_id", lastReceivedEventId_);
    }

    void scanRepositories(JsonArray repos, const String& token,
                          bool notificationsEnabled, GitHubUpdate& result,
                          bool& missingPermission) {
        DynamicJsonDocument document(49152);
        for (JsonObject repo : repos) {
            const uint32_t repoId = repo["id"] | 0UL;
            const String fullName = String(repo["full_name"] | "");
            const int slash = fullName.indexOf('/');
            if (!repoId || slash <= 0) continue;
            const String owner = fullName.substring(0, slash);
            const String name = fullName.substring(slash + 1);
            const String runCursorKey = String("ghr") + String(repoId);
            const String pullCursorKey = String("ghp") + String(repoId);

            String url = String("https://api.github.com/repos/") + owner +
                "/" + name + "/actions/runs?per_page=10&status=completed";
            int statusCode = 0;
            document.clear();
            if (fetchUrl(url, token, document, statusCode, FILTER_WORKFLOWS)) {
                const JsonArray runs = document["workflow_runs"].as<JsonArray>();
                if (runs.size()) {
                    const String oldRunCursor = preferences_.getString(
                        runCursorKey.c_str(), "");
                    const String newestRunId = String(runs[0]["id"] | "");
                    const String newestRunCursor = newestRunId.length()
                        ? newestRunId + ":" +
                            String(runs[0]["run_attempt"] | 1)
                        : String();
                    String failedWorkflow;
                    if (oldRunCursor.length() && notificationsEnabled) {
                        for (JsonObject run : runs) {
                            const String runId = String(run["id"] | "");
                            const String runCursor = runId + ":" +
                                String(run["run_attempt"] | 1);
                            const bool legacyCursorMatch =
                                oldRunCursor.indexOf(':') < 0 &&
                                runId == oldRunCursor;
                            if (runCursor == oldRunCursor || legacyCursorMatch) {
                                break;
                            }
                            if (!failedWorkflow.length() &&
                                String(run["conclusion"] | "") == "failure") {
                                failedWorkflow = String(run["name"] | "workflow");
                            }
                        }
                    }
                    if (failedWorkflow.length()) {
                        result.hasNotice = true;
                        result.noticeTitle = "BUILD FALHOU";
                        result.noticeDetail = name + " " + failedWorkflow;
                        if (result.noticeDetail.length() > 31) {
                            result.noticeDetail = result.noticeDetail.substring(0, 28) + "...";
                        }
                    }
                    if (newestRunCursor.length() > 1) {
                        preferences_.putString(
                            runCursorKey.c_str(), newestRunCursor);
                    }
                }
            } else if (statusCode == 403) {
                missingPermission = true;
            }

            url = String("https://api.github.com/repos/") + owner + "/" +
                name + "/pulls?state=open&sort=updated&direction=desc&per_page=100";
            statusCode = 0;
            document.clear();
            if (!fetchUrl(url, token, document, statusCode,
                         FILTER_PULL_REQUESTS)) {
                if (statusCode == 403) missingPermission = true;
                continue;
            }

            const String oldPullCursor = preferences_.getString(
                pullCursorKey.c_str(), "");
            // Antes desta versao, a chave guardava updated_at. Fazemos uma
            // sincronizacao sem aviso para migrar esse cursor sem alarmes antigos.
            const bool hasPullBaseline = oldPullCursor.length() &&
                oldPullCursor.indexOf('T') < 0;
            String requestedPulls = "|";
            const JsonArray pulls = document.as<JsonArray>();
            for (JsonObject pull : pulls) {
                const String pullNumber = String(
                    static_cast<unsigned int>(pull["number"] | 0));
                bool requested = false;
                for (JsonObject reviewer :
                     pull["requested_reviewers"].as<JsonArray>()) {
                    const String login = String(reviewer["login"] | "");
                    if (!login.equalsIgnoreCase(USERNAME)) continue;
                    requested = true;
                    const String marker = String("|") + pullNumber + "|";
                    if (notificationsEnabled && hasPullBaseline &&
                        oldPullCursor.indexOf(marker) < 0 &&
                        !result.hasNotice) {
                        result.hasNotice = true;
                        result.noticeTitle = "REVIEW PEDIDA";
                        result.noticeDetail = name + " #" + pullNumber;
                    }
                    break;
                }
                if (requested) requestedPulls += pullNumber + "|";
            }
            preferences_.putString(pullCursorKey.c_str(), requestedPulls);
        }
    }

    bool isCompletedMilestone(const JsonObject& event) const {
        const char* type = event["type"] | "";
        const JsonObject payload = event["payload"].as<JsonObject>();
        const char* action = payload["action"] | "";
        if (strcmp(type, "PullRequestEvent") == 0 &&
            strcmp(action, "closed") == 0) {
            return payload["pull_request"]["merged"] | false;
        }
        if (strcmp(type, "IssuesEvent") == 0 &&
            strcmp(action, "closed") == 0) {
            return !payload["issue"].containsKey("pull_request");
        }
        return strcmp(type, "ReleaseEvent") == 0 &&
               strcmp(action, "published") == 0;
    }

    void makeNotice(const JsonObject& event, GitHubUpdate& result) const {
        const char* type = event["type"] | "";
        const JsonObject payload = event["payload"].as<JsonObject>();
        const char* action = payload["action"] | "";
        const String repo = String(event["repo"]["name"] | "projeto");
        String item = repo.substring(repo.lastIndexOf('/') + 1);
        String title = "";
        String detail = "";
        uint32_t number = 0;

        if (strcmp(type, "IssuesEvent") == 0 &&
            strcmp(action, "assigned") == 0 &&
            assignedToCurrentUser(payload)) {
            title = "TAREFA ATRIBUIDA";
            number = payload["issue"]["number"] | 0UL;
            detail = item + " #" + String(number);
        } else if (strcmp(type, "PullRequestReviewEvent") == 0 &&
                   strcmp(action, "created") == 0) {
            const String owner = String(
                payload["pull_request"]["user"]["login"] | "");
            if (!owner.equalsIgnoreCase(USERNAME)) return;
            const String state = String(payload["review"]["state"] | "");
            if (state == "approved") title = "PR APROVADO";
            else if (state == "changes_requested") title = "AJUSTES NO PR";
            if (!title.length()) return;
            number = payload["pull_request"]["number"] | 0UL;
            detail = item + " #" + String(number);
        } else if (strcmp(type, "PullRequestEvent") == 0 &&
                   strcmp(action, "closed") == 0 &&
                   (payload["pull_request"]["merged"] | false)) {
            title = "PR INTEGRADO";
            number = payload["pull_request"]["number"] | 0UL;
            detail = item + " #" + String(number);
        } else if (strcmp(type, "IssuesEvent") == 0 &&
                   strcmp(action, "closed") == 0 &&
                   !payload["issue"].containsKey("pull_request")) {
            title = "ISSUE CONCLUIDA";
            number = payload["issue"]["number"] | 0UL;
            detail = item + " #" + String(number);
        } else if (strcmp(type, "ReleaseEvent") == 0 &&
                   strcmp(action, "published") == 0) {
            title = "VERSAO PUBLICADA";
            detail = item + " " + String(
                payload["release"]["tag_name"] | "");
        }

        if (title.length()) {
            result.hasNotice = true;
            result.noticeTitle = title;
            result.noticeDetail = detail;
        }
    }

    bool assignedToCurrentUser(const JsonObject& payload) const {
        const String assignee = String(payload["assignee"]["login"] | "");
        if (assignee.equalsIgnoreCase(USERNAME)) return true;
        for (JsonObject item : payload["assignees"].as<JsonArray>()) {
            const String login = String(item["login"] | "");
            if (login.equalsIgnoreCase(USERNAME)) return true;
        }
        return false;
    }

    void setError(int statusCode) {
        lastHttpStatus_ = statusCode;
        if (statusCode == 401) {
            status_ = "Token invalido ou expirado";
        } else if (statusCode == 403) {
            status_ = "Permissao ausente ou limite API";
        } else if (statusCode < 0) {
            status_ = statusCode == -2
                ? "Resposta GitHub invalida" : "Falha HTTPS ao GitHub";
        } else {
            status_ = String("GitHub HTTP ") + statusCode;
        }
    }
};

const char* const GitHubActivity::USERNAME = "Juliocardosod";
const char* const GitHubActivity::ROOT_CA =
    "-----BEGIN CERTIFICATE-----\n"
    "MIICjzCCAhWgAwIBAgIQXIuZxVqUxdJxVt7NiYDMJjAKBggqhkjOPQQDAzCBiDEL\n"
    "MAkGA1UEBhMCVVMxEzARBgNVBAgTCk5ldyBKZXJzZXkxFDASBgNVBAcTC0plcnNl\n"
    "eSBDaXR5MR4wHAYDVQQKExVUaGUgVVNFUlRSVVNUIE5ldHdvcmsxLjAsBgNVBAMT\n"
    "JVVTRVJUcnVzdCBFQ0MgQ2VydGlmaWNhdGlvbiBBdXRob3JpdHkwHhcNMTAwMjAx\n"
    "MDAwMDAwWhcNMzgwMTE4MjM1OTU5WjCBiDELMAkGA1UEBhMCVVMxEzARBgNVBAgT\n"
    "Ck5ldyBKZXJzZXkxFDASBgNVBAcTC0plcnNleSBDaXR5MR4wHAYDVQQKExVUaGUg\n"
    "VVNFUlRSVVNUIE5ldHdvcmsxLjAsBgNVBAMTJVVTRVJUcnVzdCBFQ0MgQ2VydGlm\n"
    "aWNhdGlvbiBBdXRob3JpdHkwdjAQBgcqhkjOPQIBBgUrgQQAIgNiAAQarFRaqflo\n"
    "I+d61SRvU8Za2EurxtW20eZzca7dnNYMYf3boIkDuAUU7FfO7l0/4iGzzvfUinng\n"
    "o4N+LZfQYcTxmdwlkWOrfzCjtHDix6EznPO/LlxTsV+zfTJ/ijTjeXmjQjBAMB0G\n"
    "A1UdDgQWBBQ64QmG1M8ZwpZ2dEl23OA1xmNjmjAOBgNVHQ8BAf8EBAMCAQYwDwYD\n"
    "VR0TAQH/BAUwAwEB/zAKBggqhkjOPQQDAwNoADBlAjA2Z6EWCNzklwBBHU6+4WMB\n"
    "zzuqQhFkoJ2UOQIReVx7Hfpkue4WQrO/isIJxOzksU0CMQDpKmFHjFJKS04YcPbW\n"
    "RNZu9YO6bVi9JNlWSOrvxKJGgYhqOkbRqZtNyWHa0V1Xahg=\n"
    "-----END CERTIFICATE-----\n";

#endif
