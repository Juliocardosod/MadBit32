#ifndef MADBIT_GITHUB_ACTIVITY_H
#define MADBIT_GITHUB_ACTIVITY_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <string.h>
#include "BootTrace.h"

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
        : status_("Aguardando configuracao"), baselineOwn_(false),
          baselineReceived_(false), attempted_(false), lastAttempt_(0),
          lastSuccess_(0), hasSuccess_(false), lastHttpStatus_(0),
          syncStage_(SYNC_IDLE), syncInProgress_(false), repositoryPage_(1),
          repositoryCount_(0), repositoryIndex_(0),
          repositoryPageHasMore_(false), missingPermission_(false),
          pendingOwnBaselineSave_(false) {}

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
        syncStage_ = SYNC_IDLE;
        syncInProgress_ = false;
        pendingOwnBaselineSave_ = false;
        repositoryPage_ = 1;
        repositoryCount_ = 0;
        pendingResult_ = GitHubUpdate();
        preferences_.remove("gh_events_id");
        preferences_.remove("gh_recv_id");
        preferences_.remove("gh_events_base");
        preferences_.remove("gh_recv_base");
        status_ = "Token salvo; aguardando consulta";
    }

    void refreshAfterReconnect() {
        attempted_ = false;
        lastAttempt_ = 0;
        if (syncStage_ == SYNC_SAVE_OWN_CURSOR) return;
        syncStage_ = SYNC_IDLE;
        syncInProgress_ = false;
    }

    bool pollDue(uint32_t now, uint8_t intervalMinutes) const {
        uint32_t intervalMs = static_cast<uint32_t>(intervalMinutes) * 60000UL;
        if (intervalMinutes < 5) intervalMs = 5UL * 60000UL;
        if (intervalMinutes > 60) intervalMs = 60UL * 60000UL;
        return syncInProgress_ || !attempted_ ||
               now - lastAttempt_ >= intervalMs;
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
        if (syncInProgress_ && syncStage_ == SYNC_SAVE_OWN_CURSOR) {
            bootTraceStage = BOOT_TRACE_GITHUB_OWN_EVENTS_STORE_ID;
            const size_t cursorBytes = preferences_.putString(
                "gh_events_id", lastOwnEventId_.c_str());
            if (lastOwnEventId_.length() && !cursorBytes) {
                failSync(-4, now, result);
                return true;
            }
            if (pendingOwnBaselineSave_) {
                bootTraceStage = BOOT_TRACE_GITHUB_OWN_EVENTS_STORE_BASELINE;
                if (!preferences_.putBool("gh_events_base", true)) {
                    failSync(-4, now, result);
                    return true;
                }
                pendingOwnBaselineSave_ = false;
            }
            syncStage_ = SYNC_RECEIVED_EVENTS;
            status_ = "GitHub: eventos proprios";
            return false;
        }
        if (!wifiConnected) {
            status_ = "Aguardando Wi-Fi";
            return false;
        }

        uint32_t intervalMs = static_cast<uint32_t>(intervalMinutes) * 60000UL;
        if (intervalMinutes < 5) intervalMs = 5UL * 60000UL;
        if (intervalMinutes > 60) intervalMs = 60UL * 60000UL;
        if (!syncInProgress_) {
            if (attempted_ && now - lastAttempt_ < intervalMs) return false;
            startSync(now);
        }

        // Avanca uma requisicao HTTPS por chamada. Assim o loop do Cardputer
        // pode retornar e alimentar o watchdog entre etapas da sincronizacao.
        const size_t documentCapacity = syncStage_ == SYNC_OWN_EVENTS
            ? 8192 : 32768;
        if (syncStage_ == SYNC_OWN_EVENTS) {
            bootTraceStage = BOOT_TRACE_GITHUB_OWN_EVENTS_ALLOC;
        }
        DynamicJsonDocument document(documentCapacity);
        if (document.capacity() < documentCapacity) {
            failSync(-3, now, result);
            return true;
        }
        int statusCode = 0;
        switch (syncStage_) {
            case SYNC_OWN_EVENTS:
                bootTraceStage = BOOT_TRACE_GITHUB_OWN_EVENTS_HTTP;
                if (!fetch("events", token, document, statusCode,
                           FILTER_OWN_EVENTS)) {
                    failSync(statusCode, now, result);
                    return true;
                }
                bootTraceStage = BOOT_TRACE_GITHUB_OWN_EVENTS_PROCESS;
                syncStage_ = processOwnEvents(
                    document.as<JsonArray>(), xpEnabled, pendingResult_)
                    ? SYNC_SAVE_OWN_CURSOR : SYNC_RECEIVED_EVENTS;
                status_ = "GitHub: eventos proprios";
                return false;

            case SYNC_RECEIVED_EVENTS:
                bootTraceStage = BOOT_TRACE_GITHUB_RECEIVED_EVENTS;
                if (!fetch("received_events", token, document, statusCode,
                           FILTER_RECEIVED_EVENTS)) {
                    failSync(statusCode, now, result);
                    return true;
                }
                processReceivedEvents(document.as<JsonArray>(),
                                      notificationsEnabled, pendingResult_);
                syncStage_ = SYNC_REPOSITORY_PAGE;
                status_ = "GitHub: repositorios";
                return false;

            case SYNC_REPOSITORY_PAGE:
                return fetchRepositoryPage(token, now, document, result);

            case SYNC_WORKFLOW_RUNS:
                return fetchRepositoryWorkflows(
                    token, notificationsEnabled, now, document, result);

            case SYNC_PULL_REQUESTS:
                return fetchRepositoryPulls(
                    token, notificationsEnabled, now, document, result);

            case SYNC_IDLE:
            default:
                return false;
        }
    }

    const String& status() const { return status_; }
    bool hasSuccessfulSync() const { return hasSuccess_; }
    uint32_t lastSuccessAt() const { return lastSuccess_; }
    int lastHttpStatus() const { return lastHttpStatus_; }

private:
    enum FilterKind {
        FILTER_OWN_EVENTS,
        FILTER_RECEIVED_EVENTS,
        FILTER_REPOSITORIES,
        FILTER_WORKFLOWS,
        FILTER_PULL_REQUESTS
    };

    enum SyncStage {
        SYNC_IDLE,
        SYNC_OWN_EVENTS,
        SYNC_SAVE_OWN_CURSOR,
        SYNC_RECEIVED_EVENTS,
        SYNC_REPOSITORY_PAGE,
        SYNC_WORKFLOW_RUNS,
        SYNC_PULL_REQUESTS
    };

    struct RepositoryRef {
        uint32_t id;
        String fullName;
    };

    static constexpr uint8_t REPOSITORIES_PER_PAGE = 20;
    static constexpr uint8_t MAX_REPOSITORY_PAGES = 10;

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
    SyncStage syncStage_;
    bool syncInProgress_;
    uint8_t repositoryPage_;
    uint8_t repositoryCount_;
    uint8_t repositoryIndex_;
    bool repositoryPageHasMore_;
    bool missingPermission_;
    bool pendingOwnBaselineSave_;
    RepositoryRef repositories_[REPOSITORIES_PER_PAGE];
    GitHubUpdate pendingResult_;

    bool fetch(const char* feed, const String& token,
               DynamicJsonDocument& document, int& statusCode,
               FilterKind filterKind) {
        const String url = String("https://api.github.com/users/") + USERNAME +
            "/" + feed + "?per_page=20";
        return fetchUrl(url, token, document, statusCode, filterKind);
    }

    bool fetchUrl(const String& url, const String& token,
                  DynamicJsonDocument& document, int& statusCode,
                  FilterKind filterKind) {
        const bool ownEvents = filterKind == FILTER_OWN_EVENTS;
        if (ownEvents) bootTraceStage = BOOT_TRACE_GITHUB_OWN_EVENTS_TLS;
        WiFiClientSecure client;
        client.setCACert(ROOT_CA);
        client.setTimeout(1500);

        if (ownEvents) {
            bootTraceStage = BOOT_TRACE_GITHUB_OWN_EVENTS_HTTP_BEGIN;
        }
        HTTPClient http;
        http.setConnectTimeout(1500);
        http.setTimeout(1500);
        http.setReuse(false);
        if (!http.begin(client, url)) {
            statusCode = -1;
            return false;
        }
        http.addHeader("Accept", "application/vnd.github+json");
        http.addHeader("Authorization", String("Bearer ") + token);
        http.addHeader("X-GitHub-Api-Version", "2022-11-28");
        if (ownEvents) {
            bootTraceFreeHeapBytes = esp_get_free_heap_size();
            bootTraceLargestHeapBlockBytes =
                heap_caps_get_largest_free_block(MALLOC_CAP_8BIT);
            bootTraceStage = BOOT_TRACE_GITHUB_OWN_EVENTS_TLS_GET;
        }
        statusCode = http.GET();
        lastHttpStatus_ = statusCode;
        if (statusCode != HTTP_CODE_OK) {
            if (ownEvents) {
                bootTraceStage = BOOT_TRACE_GITHUB_OWN_EVENTS_HTTP_END;
            }
            http.end();
            return false;
        }

        StaticJsonDocument<2048> filter;
        if (filterKind == FILTER_OWN_EVENTS) {
            bootTraceStage = BOOT_TRACE_GITHUB_OWN_EVENTS_FILTER;
            JsonObject event = filter[0].to<JsonObject>();
            event["id"] = true;
            event["type"] = true;
            event["payload"]["action"] = true;
            event["payload"]["issue"]["pull_request"]["url"] = true;
            event["payload"]["pull_request"]["merged"] = true;
        } else if (filterKind == FILTER_RECEIVED_EVENTS) {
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

        if (filterKind == FILTER_OWN_EVENTS) {
            bootTraceStage = BOOT_TRACE_GITHUB_OWN_EVENTS_JSON;
        }
        const DeserializationError error = deserializeJson(
            document, http.getStream(), DeserializationOption::Filter(filter));
        http.end();
        if (error) statusCode = -2;
        return !error;
    }

    bool processOwnEvents(JsonArray events, bool xpEnabled,
                          GitHubUpdate& result) {
        if (!events.size()) {
            if (!baselineOwn_) {
                baselineOwn_ = true;
                lastOwnEventId_ = "";
                pendingOwnBaselineSave_ = true;
                return true;
            }
            return false;
        }
        bootTraceStage = BOOT_TRACE_GITHUB_OWN_EVENTS_CURSOR;
        const char* newestId = events[0]["id"] | "";
        if (!newestId[0]) return false;
        if (!baselineOwn_) {
            lastOwnEventId_ = newestId;
            baselineOwn_ = true;
            pendingOwnBaselineSave_ = true;
            return true;
        }

        bootTraceStage = BOOT_TRACE_GITHUB_OWN_EVENTS_SCAN;
        uint8_t examined = 0;
        for (JsonObject event : events) {
            const char* id = event["id"] | "";
            if (id[0] && strcmp(id, lastOwnEventId_.c_str()) == 0) break;
            if (++examined > 20) break;
            if (xpEnabled && result.completedMilestones < 3 &&
                isCompletedMilestone(event)) {
                ++result.completedMilestones;
            }
        }
        if (strcmp(newestId, lastOwnEventId_.c_str()) != 0) {
            lastOwnEventId_ = newestId;
            return true;
        }
        return false;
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

    void startSync(uint32_t now) {
        attempted_ = true;
        lastAttempt_ = now;
        syncStage_ = SYNC_OWN_EVENTS;
        syncInProgress_ = true;
        repositoryPage_ = 1;
        repositoryCount_ = 0;
        repositoryIndex_ = 0;
        repositoryPageHasMore_ = false;
        missingPermission_ = false;
        pendingResult_ = GitHubUpdate();
        status_ = "Consultando GitHub...";
    }

    void failSync(int statusCode, uint32_t now, GitHubUpdate& result) {
        setError(statusCode);
        result = pendingResult_;
        syncStage_ = SYNC_IDLE;
        syncInProgress_ = false;
        lastAttempt_ = now;
    }

    void finishSync(uint32_t now, GitHubUpdate& result) {
        bootTraceStage = BOOT_TRACE_GITHUB_FINISH;
        lastSuccess_ = now;
        hasSuccess_ = true;
        lastHttpStatus_ = HTTP_CODE_OK;
        status_ = missingPermission_
            ? "Actions/PR: permissao ou limite API"
            : "Sincronizado; eventos podem atrasar";
        result = pendingResult_;
        syncStage_ = SYNC_IDLE;
        syncInProgress_ = false;
        lastAttempt_ = now;
    }

    bool fetchRepositoryPage(const String& token, uint32_t now,
                            DynamicJsonDocument& document,
                            GitHubUpdate& result) {
        bootTraceStage = BOOT_TRACE_GITHUB_REPOSITORIES;
        const String url = String("https://api.github.com/user/repos") +
            "?per_page=" + String(REPOSITORIES_PER_PAGE) +
            "&page=" + String(repositoryPage_) + "&sort=updated";
        int statusCode = 0;
        if (!fetchUrl(url, token, document, statusCode,
                      FILTER_REPOSITORIES)) {
            failSync(statusCode, now, result);
            return true;
        }

        const JsonArray repos = document.as<JsonArray>();
        repositoryPageHasMore_ = repos.size() >= REPOSITORIES_PER_PAGE;
        repositoryCount_ = 0;
        for (JsonObject repo : repos) {
            const uint32_t repoId = repo["id"] | 0UL;
            const String fullName = String(repo["full_name"] | "");
            if (!repoId || fullName.indexOf('/') <= 0) continue;
            RepositoryRef& destination = repositories_[repositoryCount_++];
            destination.id = repoId;
            destination.fullName = fullName;
            if (repositoryCount_ >= REPOSITORIES_PER_PAGE) break;
        }

        repositoryIndex_ = 0;
        if (!repositoryCount_) {
            if (repositoryPageHasMore_ &&
                repositoryPage_ < MAX_REPOSITORY_PAGES) {
                ++repositoryPage_;
                status_ = "GitHub: proxima pagina";
                return false;
            }
            finishSync(now, result);
            return true;
        }

        syncStage_ = SYNC_WORKFLOW_RUNS;
        status_ = "GitHub: Actions dos repos";
        return false;
    }

    bool fetchRepositoryWorkflows(const String& token,
                                  bool notificationsEnabled, uint32_t now,
                                  DynamicJsonDocument& document,
                                  GitHubUpdate& result) {
        bootTraceStage = BOOT_TRACE_GITHUB_WORKFLOWS;
        const RepositoryRef& repo = repositories_[repositoryIndex_];
        const String url = String("https://api.github.com/repos/") +
            repo.fullName + "/actions/runs?per_page=10&status=completed";
        int statusCode = 0;
        if (fetchUrl(url, token, document, statusCode, FILTER_WORKFLOWS)) {
            processWorkflowRuns(document["workflow_runs"].as<JsonArray>(),
                                repo, notificationsEnabled, pendingResult_);
        } else if (statusCode == 403) {
            missingPermission_ = true;
        }

        syncStage_ = SYNC_PULL_REQUESTS;
        status_ = "GitHub: PRs dos repos";
        (void)result;
        (void)now;
        return false;
    }

    bool fetchRepositoryPulls(const String& token,
                              bool notificationsEnabled, uint32_t now,
                              DynamicJsonDocument& document,
                              GitHubUpdate& result) {
        bootTraceStage = BOOT_TRACE_GITHUB_PULL_REQUESTS;
        const RepositoryRef& repo = repositories_[repositoryIndex_];
        const String url = String("https://api.github.com/repos/") +
            repo.fullName +
            "/pulls?state=open&sort=updated&direction=desc&per_page=20";
        int statusCode = 0;
        if (fetchUrl(url, token, document, statusCode,
                     FILTER_PULL_REQUESTS)) {
            processPullRequests(document.as<JsonArray>(), repo,
                                notificationsEnabled, pendingResult_);
        } else if (statusCode == 403) {
            missingPermission_ = true;
        }

        ++repositoryIndex_;
        if (repositoryIndex_ < repositoryCount_) {
            syncStage_ = SYNC_WORKFLOW_RUNS;
            return false;
        }
        if (repositoryPageHasMore_ &&
            repositoryPage_ < MAX_REPOSITORY_PAGES) {
            ++repositoryPage_;
            syncStage_ = SYNC_REPOSITORY_PAGE;
            return false;
        }

        finishSync(now, result);
        return true;
    }

    void processWorkflowRuns(JsonArray runs, const RepositoryRef& repo,
                             bool notificationsEnabled,
                             GitHubUpdate& result) {
        if (!runs.size()) return;
        const String runCursorKey = String("ghr") + String(repo.id);
        const String oldRunCursor = preferences_.getString(
            runCursorKey.c_str(), "");
        const String newestRunId = String(runs[0]["id"] | "");
        const String newestRunCursor = newestRunId.length()
            ? newestRunId + ":" + String(runs[0]["run_attempt"] | 1)
            : String();
        String failedWorkflow;
        if (oldRunCursor.length() && notificationsEnabled) {
            for (JsonObject run : runs) {
                const String runId = String(run["id"] | "");
                const String runCursor = runId + ":" +
                    String(run["run_attempt"] | 1);
                const bool legacyCursorMatch = oldRunCursor.indexOf(':') < 0 &&
                                               runId == oldRunCursor;
                if (runCursor == oldRunCursor || legacyCursorMatch) break;
                if (!failedWorkflow.length() &&
                    String(run["conclusion"] | "") == "failure") {
                    failedWorkflow = String(run["name"] | "workflow");
                }
            }
        }
        if (failedWorkflow.length()) {
            result.hasNotice = true;
            result.noticeTitle = "BUILD FALHOU";
            const int slash = repo.fullName.lastIndexOf('/');
            const String name = repo.fullName.substring(slash + 1);
            result.noticeDetail = name + " " + failedWorkflow;
            if (result.noticeDetail.length() > 31) {
                result.noticeDetail = result.noticeDetail.substring(0, 28) + "...";
            }
        }
        if (newestRunCursor.length() > 1) {
            preferences_.putString(runCursorKey.c_str(), newestRunCursor);
        }
    }

    void processPullRequests(JsonArray pulls, const RepositoryRef& repo,
                             bool notificationsEnabled,
                             GitHubUpdate& result) {
        const String pullCursorKey = String("ghp") + String(repo.id);
        const String oldPullCursor = preferences_.getString(
            pullCursorKey.c_str(), "");
        // Chaves antigas guardavam updated_at; migra sem avisar sobre pedidos anteriores.
        const bool hasPullBaseline = oldPullCursor.length() &&
                                     oldPullCursor.indexOf('T') < 0;
        String requestedPulls = "|";
        const int slash = repo.fullName.lastIndexOf('/');
        const String name = repo.fullName.substring(slash + 1);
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
                    oldPullCursor.indexOf(marker) < 0 && !result.hasNotice) {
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
            status_ = statusCode == -3
                ? "Memoria insuficiente GitHub"
                : statusCode == -4 ? "Falha ao salvar cursor GitHub"
                : statusCode == -2 ? "Resposta GitHub invalida"
                                   : "Falha HTTPS ao GitHub";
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
