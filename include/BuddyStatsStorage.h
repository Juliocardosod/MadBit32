#ifndef MADBIT_BUDDY_STATS_STORAGE_H
#define MADBIT_BUDDY_STATS_STORAGE_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <FS.h>
#include <SD.h>
#include <SPI.h>
#include "personality/BuddyProgress.h"

struct BuddyStatsSnapshot {
    uint8_t level;
    uint16_t xp;
    uint32_t totalXp;
    uint32_t actionCounts[BUDDY_ACTION_COUNT];
    uint32_t achievementMask;
};

class BuddyStatsStorage {
public:
    BuddyStatsStorage() : mounted_(false), mountAttempted_(false),
                          lastMountAttempt_(0) {}

    bool begin() { return mount(); }
    bool available() const { return mounted_; }

    bool load(BuddyStatsSnapshot& stats) {
        if (!mount()) return false;
        if (readFile("/MadBit32/buddy_stats.json", stats)) return true;
        if (readFile("/MadBit32/buddy_stats.tmp", stats)) return true;
        return readFile("/MadBit32/buddy_stats.bak", stats);
    }

    bool save(const BuddyStatsSnapshot& stats) {
        if (!mount()) return false;
        if (!SD.exists("/MadBit32") && !SD.mkdir("/MadBit32")) return false;

        StaticJsonDocument<512> document;
        document["version"] = 1;
        document["level"] = stats.level;
        document["xp"] = stats.xp;
        document["total_xp"] = stats.totalXp;
        document["achievement_mask"] = stats.achievementMask;
        JsonArray counts = document.createNestedArray("actions");
        for (uint8_t i = 0; i < BUDDY_ACTION_COUNT; ++i) {
            counts.add(stats.actionCounts[i]);
        }

        SD.remove("/MadBit32/buddy_stats.tmp");
        File file = SD.open("/MadBit32/buddy_stats.tmp", FILE_WRITE);
        if (!file) return false;
        const size_t written = serializeJson(document, file);
        file.flush();
        file.close();
        if (!written) return false;

        SD.remove("/MadBit32/buddy_stats.bak");
        const bool hadCurrent = SD.exists("/MadBit32/buddy_stats.json");
        if (hadCurrent &&
            !SD.rename("/MadBit32/buddy_stats.json",
                       "/MadBit32/buddy_stats.bak")) {
            return false;
        }
        if (!SD.rename("/MadBit32/buddy_stats.tmp",
                       "/MadBit32/buddy_stats.json")) {
            if (hadCurrent) {
                SD.rename("/MadBit32/buddy_stats.bak",
                          "/MadBit32/buddy_stats.json");
            }
            return false;
        }
        SD.remove("/MadBit32/buddy_stats.bak");
        return true;
    }

private:
    static constexpr int SD_CS = 12;
    bool mounted_;
    bool mountAttempted_;
    uint32_t lastMountAttempt_;

    bool mount() {
        if (mounted_) return true;
        if (mountAttempted_ && millis() - lastMountAttempt_ < 30000UL) {
            return false;
        }
        mountAttempted_ = true;
        lastMountAttempt_ = millis();
        SPI.begin(40, 39, 14, SD_CS);
        mounted_ = SD.begin(SD_CS, SPI, 25000000);
        return mounted_;
    }

    static bool readFile(const char* path, BuddyStatsSnapshot& stats) {
        File file = SD.open(path, FILE_READ);
        if (!file) return false;
        StaticJsonDocument<512> document;
        const DeserializationError error = deserializeJson(document, file);
        file.close();
        if (error || document["version"] != 1) return false;
        JsonArrayConst counts = document["actions"].as<JsonArrayConst>();
        if (counts.size() != BUDDY_ACTION_COUNT) return false;

        const uint8_t level = document["level"] | 0;
        const uint16_t xp = document["xp"] | 0;
        if (level < 1 || level > 99) return false;
        stats.level = level;
        stats.xp = xp;
        stats.totalXp = document["total_xp"] | 0UL;
        stats.achievementMask = document["achievement_mask"] | 0UL;
        for (uint8_t i = 0; i < BUDDY_ACTION_COUNT; ++i) {
            stats.actionCounts[i] = counts[i] | 0UL;
        }
        return true;
    }
};

#endif
