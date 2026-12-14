#ifndef MADBIT_BUDDY_STATS_STORAGE_H
#define MADBIT_BUDDY_STATS_STORAGE_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <FS.h>
#include <SD.h>
#include <diskio.h>
#include <diskio_impl.h>
#include <sd_diskio.h>
#include <SPI.h>
#include <mbedtls/md.h>
#include <vfs_api.h>
#include <string.h>
#include "personality/BuddyProgress.h"

// Keep this key stable so SD backups remain verifiable after an NVS erase.
static const uint8_t BUDDY_STATS_HMAC_KEY[] = {
    0x6D, 0x42, 0x91, 0xE7, 0x13, 0x5C, 0xA8, 0x34,
    0xF2, 0x07, 0xCD, 0x69, 0x80, 0xAB, 0x46, 0xD1,
    0x2E, 0x73, 0xB5, 0x0C, 0x9A, 0xF8, 0x21, 0x64,
    0xD7, 0x3B, 0x85, 0x10, 0xCE, 0x52, 0xA4, 0x39
};

class GptAwareSDFS : public fs::SDFS {
public:
    GptAwareSDFS() : fs::SDFS(fs::FSImplPtr(new VFSImpl())) {}

    bool beginCard(uint8_t cs, SPIClass& spi, uint32_t frequency,
                   const char* mountpoint, uint8_t maxFiles) {
        if (_pdrv != 0xFF) return true;
        if (!spi.begin()) return false;

        _pdrv = sdcard_init(cs, &spi, frequency);
        if (_pdrv == 0xFF) return false;
        if (disk_initialize(_pdrv) & STA_NOINIT) return cleanupFailedMount();

        unsigned long sectorCount = 0;
        if (disk_ioctl(_pdrv, GET_SECTOR_COUNT, &sectorCount) != RES_OK ||
            sectorCount == 0) {
            return cleanupFailedMount();
        }

        uint8_t mbr[512];
        if (!sd_read_raw(_pdrv, mbr, 0)) return cleanupFailedMount();
        if (mbr[510] == 0x55 && mbr[511] == 0xAA &&
            mbr[450] == 0xEE) {
            uint32_t partitionStart = 0;
            uint32_t partitionCount = 0;
            if (!findFat32GptPartition(_pdrv, sectorCount, partitionStart,
                                       partitionCount)) {
                log_e("SD: GPT detectado, mas não encontrei partição FAT32 válida");
                return cleanupFailedMount();
            }

            GptDiskState& disk = gptDiskState();
            disk.active = true;
            disk.pdrv = _pdrv;
            disk.sectorCount = static_cast<uint32_t>(sectorCount);
            disk.partitionStart = partitionStart;
            disk.partitionCount = partitionCount;
            ff_diskio_register(_pdrv, &gptDiskDriver());
            log_i("SD: FAT32 em GPT, início=%lu setores=%lu; MBR virtual em RAM",
                  static_cast<unsigned long>(partitionStart),
                  static_cast<unsigned long>(partitionCount));
        }

        if (!sdcard_mount(_pdrv, mountpoint, maxFiles, false)) {
            log_e("SD: falha ao montar o sistema de arquivos");
            return cleanupFailedMount();
        }
        _impl->mountpoint(mountpoint);
        return true;
    }

private:
    struct GptDiskState {
        bool active;
        uint8_t pdrv;
        uint32_t sectorCount;
        uint32_t partitionStart;
        uint32_t partitionCount;
    };

    static GptDiskState& gptDiskState() {
        static GptDiskState state = {};
        return state;
    }

    static uint32_t readLe32(const uint8_t* value) {
        return static_cast<uint32_t>(value[0]) |
               (static_cast<uint32_t>(value[1]) << 8) |
               (static_cast<uint32_t>(value[2]) << 16) |
               (static_cast<uint32_t>(value[3]) << 24);
    }

    static uint64_t readLe64(const uint8_t* value) {
        return static_cast<uint64_t>(readLe32(value)) |
               (static_cast<uint64_t>(readLe32(value + 4)) << 32);
    }

    static bool isFat32BootSector(const uint8_t* sector) {
        return sector[510] == 0x55 && sector[511] == 0xAA &&
               memcmp(sector + 82, "FAT32   ", 8) == 0;
    }

    static bool findFat32GptPartition(uint8_t pdrv, uint32_t sectorCount,
                                      uint32_t& partitionStart,
                                      uint32_t& partitionCount) {
        static const uint8_t basicDataGuid[16] = {
            0xA2, 0xA0, 0xD0, 0xEB, 0xE5, 0xB9, 0x33, 0x44,
            0x87, 0xC0, 0x68, 0xB6, 0xB7, 0x26, 0x99, 0xC7
        };
        uint8_t header[512];
        if (sectorCount < 2 || !sd_read_raw(pdrv, header, 1) ||
            memcmp(header, "EFI PART", 8) != 0) {
            log_e("SD: cabeçalho GPT inválido");
            return false;
        }

        const uint64_t tableLba = readLe64(header + 72);
        const uint32_t entryCount = readLe32(header + 80);
        const uint32_t entrySize = readLe32(header + 84);
        if (tableLba == 0 || tableLba >= sectorCount || entryCount == 0 ||
            entrySize < 128 || entrySize > 512 || 512 % entrySize != 0) {
            log_e("SD: tabela GPT fora dos limites suportados");
            return false;
        }

        const uint64_t tableSectors =
            (static_cast<uint64_t>(entryCount) * entrySize + 511) / 512;
        if (tableLba + tableSectors > sectorCount) {
            log_e("SD: tabela GPT excede a capacidade do cartão");
            return false;
        }

        uint8_t tableSector[512];
        uint32_t loadedLba = 0xFFFFFFFFUL;
        const uint32_t entriesToCheck = entryCount < 128 ? entryCount : 128;
        for (uint32_t i = 0; i < entriesToCheck; ++i) {
            const uint64_t byteOffset =
                static_cast<uint64_t>(i) * entrySize;
            const uint64_t entryLba = tableLba + byteOffset / 512;
            if (entryLba > 0xFFFFFFFFULL) return false;
            if (loadedLba != static_cast<uint32_t>(entryLba)) {
                loadedLba = static_cast<uint32_t>(entryLba);
                if (!sd_read_raw(pdrv, tableSector, loadedLba)) return false;
            }

            const uint8_t* entry =
                tableSector + static_cast<uint32_t>(byteOffset % 512);
            if (memcmp(entry, basicDataGuid, sizeof(basicDataGuid)) != 0) {
                continue;
            }

            const uint64_t firstLba = readLe64(entry + 32);
            const uint64_t lastLba = readLe64(entry + 40);
            if (firstLba == 0 || lastLba < firstLba ||
                lastLba >= sectorCount || lastLba > 0xFFFFFFFFULL) {
                continue;
            }

            uint8_t bootSector[512];
            if (!sd_read_raw(pdrv, bootSector,
                             static_cast<uint32_t>(firstLba)) ||
                !isFat32BootSector(bootSector)) {
                continue;
            }

            partitionStart = static_cast<uint32_t>(firstLba);
            partitionCount =
                static_cast<uint32_t>(lastLba - firstLba + 1);
            return true;
        }
        return false;
    }

    static void makeSyntheticMbr(uint8_t* sector) {
        GptDiskState& disk = gptDiskState();
        memset(sector, 0, 512);
        sector[446 + 4] = 0x0C;
        sector[446 + 8] = static_cast<uint8_t>(disk.partitionStart);
        sector[446 + 9] = static_cast<uint8_t>(disk.partitionStart >> 8);
        sector[446 + 10] = static_cast<uint8_t>(disk.partitionStart >> 16);
        sector[446 + 11] = static_cast<uint8_t>(disk.partitionStart >> 24);
        sector[446 + 12] = static_cast<uint8_t>(disk.partitionCount);
        sector[446 + 13] = static_cast<uint8_t>(disk.partitionCount >> 8);
        sector[446 + 14] = static_cast<uint8_t>(disk.partitionCount >> 16);
        sector[446 + 15] = static_cast<uint8_t>(disk.partitionCount >> 24);
        sector[510] = 0x55;
        sector[511] = 0xAA;
    }

    static bool validDrive(uint8_t pdrv) {
        const GptDiskState& disk = gptDiskState();
        return disk.active && disk.pdrv == pdrv;
    }

    static DSTATUS gptDiskInitialize(unsigned char pdrv) {
        return validDrive(pdrv) ? 0 : STA_NOINIT;
    }

    static DSTATUS gptDiskStatus(unsigned char pdrv) {
        return validDrive(pdrv) ? 0 : STA_NOINIT;
    }

    static DRESULT gptDiskRead(unsigned char pdrv, unsigned char* buffer,
                               uint32_t sector, unsigned count) {
        const GptDiskState& disk = gptDiskState();
        if (!validDrive(pdrv) || buffer == nullptr || count == 0 ||
            sector >= disk.sectorCount || count > disk.sectorCount - sector) {
            return RES_PARERR;
        }
        for (unsigned i = 0; i < count; ++i) {
            uint8_t* destination = buffer + static_cast<size_t>(i) * 512;
            if (sector + i == 0) {
                makeSyntheticMbr(destination);
            } else if (!sd_read_raw(pdrv, destination, sector + i)) {
                return RES_ERROR;
            }
        }
        return RES_OK;
    }

    static DRESULT gptDiskWrite(unsigned char pdrv, const unsigned char* buffer,
                                uint32_t sector, unsigned count) {
        const GptDiskState& disk = gptDiskState();
        if (!validDrive(pdrv) || buffer == nullptr || count == 0 ||
            sector >= disk.sectorCount || count > disk.sectorCount - sector) {
            return RES_PARERR;
        }
        uint8_t sectorBuffer[512];
        for (unsigned i = 0; i < count; ++i) {
            if (sector + i == 0) continue;
            const uint8_t* source = buffer + static_cast<size_t>(i) * 512;
            memcpy(sectorBuffer, source, sizeof(sectorBuffer));
            if (!sd_write_raw(pdrv, sectorBuffer, sector + i)) {
                return RES_ERROR;
            }
        }
        return RES_OK;
    }

    static DRESULT gptDiskIoctl(unsigned char pdrv, unsigned char command,
                                void* buffer) {
        if (!validDrive(pdrv)) return RES_PARERR;
        const GptDiskState& disk = gptDiskState();
        switch (command) {
            case CTRL_SYNC:
                return RES_OK;
            case GET_SECTOR_COUNT:
                if (buffer == nullptr) return RES_PARERR;
                *static_cast<unsigned long*>(buffer) = disk.sectorCount;
                return RES_OK;
            case GET_SECTOR_SIZE:
                if (buffer == nullptr) return RES_PARERR;
                *static_cast<WORD*>(buffer) = 512;
                return RES_OK;
            case GET_BLOCK_SIZE:
                if (buffer == nullptr) return RES_PARERR;
                *static_cast<uint32_t*>(buffer) = 1;
                return RES_OK;
            default:
                return RES_PARERR;
        }
    }

    static const ff_diskio_impl_t& gptDiskDriver() {
        static const ff_diskio_impl_t driver = {
            gptDiskInitialize, gptDiskStatus, gptDiskRead, gptDiskWrite,
            gptDiskIoctl
        };
        return driver;
    }

    bool cleanupFailedMount() {
        if (_pdrv != 0xFF) {
            sdcard_unmount(_pdrv);
            sdcard_uninit(_pdrv);
            _pdrv = 0xFF;
        }
        gptDiskState().active = false;
        return false;
    }
};

struct BuddyStatsSnapshot {
    uint8_t level;
    uint16_t xp;
    uint32_t totalXp;
    uint32_t actionCounts[BUDDY_ACTION_COUNT];
    uint32_t achievementMask;
};

struct BuddySettingsSnapshot {
    uint8_t colorIndex;
    bool filled;
};

enum { BUDDY_TASKS_MAX = 20, BUDDY_TASK_TITLE_MAX = 26 };

struct BuddyTasksSnapshot {
    uint8_t count;
    String titles[BUDDY_TASKS_MAX];
    bool done[BUDDY_TASKS_MAX];
};

class BuddyStatsStorage {
public:
    BuddyStatsStorage()
        : sdSpi_(FSPI), cardFs_(), mounted_(false), mountAttempted_(false),
          lastMountAttempt_(0) {}

    bool begin() { return mount(); }
    bool available() const { return mounted_; }

    bool load(BuddyStatsSnapshot& stats) {
        if (!mount()) return false;
        if (readStatsFile("/MadBit32/buddy_stats.json", stats)) return true;
        if (readStatsFile("/MadBit32/buddy_stats.tmp", stats)) return true;
        return readStatsFile("/MadBit32/buddy_stats.bak", stats);
    }

    bool loadSettings(BuddySettingsSnapshot& settings) {
        if (!mount()) return false;
        if (readSettingsFile("/MadBit32/buddy_settings.json", settings)) {
            return true;
        }
        if (readSettingsFile("/MadBit32/buddy_settings.tmp", settings)) {
            return true;
        }
        return readSettingsFile("/MadBit32/buddy_settings.bak", settings);
    }

    bool loadTasks(BuddyTasksSnapshot& tasks) {
        if (!mount()) return false;
        if (readTasksFile("/MadBit32/buddy_tasks.json", tasks)) return true;
        if (readTasksFile("/MadBit32/buddy_tasks.tmp", tasks)) return true;
        return readTasksFile("/MadBit32/buddy_tasks.bak", tasks);
    }

    bool save(const BuddyStatsSnapshot& stats) {
        if (!mount() || !ensureDirectory()) return false;

        StaticJsonDocument<512> document;
        fillStatsDocument(document, stats);
        char payload[512];
        char signature[65];
        if (!makeStatsPayload(document, payload, sizeof(payload)) ||
            !makeSignature(payload, strlen(payload), signature)) {
            return false;
        }
        document["hmac"] = signature;

        return saveDocumentAtomically(
            document, "/MadBit32/buddy_stats.json",
            "/MadBit32/buddy_stats.tmp", "/MadBit32/buddy_stats.bak",
            "SD stats");
    }

    bool saveTasks(const BuddyTasksSnapshot& tasks) {
        if (tasks.count > BUDDY_TASKS_MAX ||
            !mount() || !ensureDirectory()) {
            return false;
        }

        StaticJsonDocument<2048> document;
        document["version"] = 1;
        JsonArray taskList = document.createNestedArray("tasks");
        for (uint8_t i = 0; i < tasks.count; ++i) {
            if (!tasks.titles[i].length() ||
                tasks.titles[i].length() > BUDDY_TASK_TITLE_MAX) {
                log_e("SD tasks: título inválido no índice %u",
                      static_cast<unsigned int>(i));
                return false;
            }
            JsonObject task = taskList.createNestedObject();
            task["title"] = tasks.titles[i];
            task["done"] = tasks.done[i];
        }
        return saveDocumentAtomically(
            document, "/MadBit32/buddy_tasks.json",
            "/MadBit32/buddy_tasks.tmp", "/MadBit32/buddy_tasks.bak",
            "SD tasks");
    }

    bool saveSettings(const BuddySettingsSnapshot& settings) {
        if (settings.colorIndex >= 9 || !mount() || !ensureDirectory()) {
            return false;
        }

        StaticJsonDocument<128> document;
        document["version"] = 1;
        document["buddy_color"] = settings.colorIndex;
        document["buddy_fill"] = settings.filled;
        return saveDocumentAtomically(
            document, "/MadBit32/buddy_settings.json",
            "/MadBit32/buddy_settings.tmp", "/MadBit32/buddy_settings.bak",
            "SD settings");
    }

private:
    static constexpr int SD_CS = 12;
    static constexpr int SD_SCK = 40;
    static constexpr int SD_MISO = 39;
    static constexpr int SD_MOSI = 14;

    // M5GFX usa SPI3 no display do Cardputer; o SD fica em SPI2.
    SPIClass sdSpi_;
    GptAwareSDFS cardFs_;
    bool mounted_;
    bool mountAttempted_;
    uint32_t lastMountAttempt_;

    bool ensureDirectory() {
        if (cardFs_.exists("/MadBit32")) return true;
        if (cardFs_.mkdir("/MadBit32")) return true;
        log_e("SD: falha ao criar /MadBit32");
        return false;
    }

    static void fillStatsDocument(StaticJsonDocument<512>& document,
                                  const BuddyStatsSnapshot& stats) {
        document["version"] = 2;
        document["level"] = stats.level;
        document["xp"] = stats.xp;
        document["total_xp"] = stats.totalXp;
        document["achievement_mask"] = stats.achievementMask;
        JsonArray counts = document.createNestedArray("actions");
        for (uint8_t i = 0; i < BUDDY_ACTION_COUNT; ++i) {
            counts.add(stats.actionCounts[i]);
        }
    }

    bool makeStatsPayload(StaticJsonDocument<512>& document, char* payload,
                          size_t capacity) const {
        const size_t expectedSize = measureJson(document);
        const size_t written = serializeJson(document, payload, capacity);
        if (!expectedSize || written != expectedSize || written >= capacity) {
            log_e("SD stats: falha ao montar conteúdo para assinatura");
            return false;
        }
        payload[written] = '\0';
        return true;
    }

    bool makeSignature(const char* payload, size_t length,
                       char (&signature)[65]) const {
        const mbedtls_md_info_t* digest =
            mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
        uint8_t digestBytes[32];
        if (digest == nullptr ||
            mbedtls_md_hmac(digest, BUDDY_STATS_HMAC_KEY,
                            sizeof(BUDDY_STATS_HMAC_KEY),
                            reinterpret_cast<const unsigned char*>(payload),
                            length, digestBytes) != 0) {
            log_e("SD stats: falha ao calcular assinatura HMAC");
            return false;
        }
        static const char hex[] = "0123456789abcdef";
        for (size_t i = 0; i < sizeof(digestBytes); ++i) {
            signature[i * 2] = hex[digestBytes[i] >> 4];
            signature[i * 2 + 1] = hex[digestBytes[i] & 0x0F];
        }
        signature[64] = '\0';
        return true;
    }

    bool saveDocumentAtomically(JsonDocument& document, const char* path,
                                const char* temporaryPath,
                                const char* backupPath,
                                const char* logPrefix) {
        cardFs_.remove(temporaryPath);
        File file = cardFs_.open(temporaryPath, FILE_WRITE);
        if (!file) {
            log_e("%s: falha ao abrir arquivo temporário", logPrefix);
            return false;
        }
        const size_t expectedSize = measureJson(document);
        const size_t written = serializeJson(document, file);
        file.flush();
        const size_t fileSize = file.size();
        file.close();
        if (!expectedSize || written != expectedSize ||
            fileSize != expectedSize) {
            log_e("%s: gravação incompleta, esperado=%u serializado=%u arquivo=%u",
                  logPrefix,
                  static_cast<unsigned int>(expectedSize),
                  static_cast<unsigned int>(written),
                  static_cast<unsigned int>(fileSize));
            return false;
        }

        cardFs_.remove(backupPath);
        const bool hadCurrent = cardFs_.exists(path);
        if (hadCurrent && !cardFs_.rename(path, backupPath)) {
            log_e("%s: falha ao preservar arquivo atual", logPrefix);
            return false;
        }
        if (!cardFs_.rename(temporaryPath, path)) {
            log_e("%s: falha ao finalizar arquivo", logPrefix);
            if (hadCurrent) cardFs_.rename(backupPath, path);
            return false;
        }
        cardFs_.remove(backupPath);
        return true;
    }

    bool mount() {
        if (mounted_) return true;
        if (mountAttempted_ && millis() - lastMountAttempt_ < 30000UL) {
            return false;
        }
        mountAttempted_ = true;
        lastMountAttempt_ = millis();
        sdSpi_.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
        delay(10);
        mounted_ = cardFs_.beginCard(SD_CS, sdSpi_, 4000000, "/sd", 5);
        if (mounted_) {
            Serial.println("SD stats: cartão montado a 4 MHz");
        } else {
            Serial.println("SD stats: falha ao montar o cartão a 4 MHz");
        }
        return mounted_;
    }

    bool readStatsFile(const char* path, BuddyStatsSnapshot& stats) {
        File file = cardFs_.open(path, FILE_READ);
        if (!file) return false;
        StaticJsonDocument<512> document;
        const DeserializationError error = deserializeJson(document, file);
        file.close();
        if (error || document["version"] != 2) return false;
        JsonArrayConst counts = document["actions"].as<JsonArrayConst>();
        if (counts.size() != BUDDY_ACTION_COUNT) return false;

        BuddyStatsSnapshot candidate = {};
        candidate.level = document["level"] | 0;
        candidate.xp = document["xp"] | 0;
        if (candidate.level < 1 || candidate.level > 99) return false;
        candidate.totalXp = document["total_xp"] | 0UL;
        candidate.achievementMask = document["achievement_mask"] | 0UL;
        for (uint8_t i = 0; i < BUDDY_ACTION_COUNT; ++i) {
            candidate.actionCounts[i] = counts[i] | 0UL;
        }

        StaticJsonDocument<512> payloadDocument;
        fillStatsDocument(payloadDocument, candidate);
        char payload[512];
        char expectedSignature[65];
        if (!makeStatsPayload(payloadDocument, payload, sizeof(payload)) ||
            !makeSignature(payload, strlen(payload), expectedSignature)) {
            return false;
        }
        const char* storedSignature = document["hmac"] | "";
        if (strlen(storedSignature) != 64) return false;
        uint8_t difference = 0;
        for (size_t i = 0; i < 64; ++i) {
            difference |= static_cast<uint8_t>(
                expectedSignature[i] ^ storedSignature[i]);
        }
        if (difference != 0) {
            log_w("SD stats: assinatura inválida; arquivo pode ter sido alterado");
            return false;
        }
        stats = candidate;
        return true;
    }

    bool readSettingsFile(const char* path, BuddySettingsSnapshot& settings) {
        File file = cardFs_.open(path, FILE_READ);
        if (!file) return false;
        StaticJsonDocument<128> document;
        const DeserializationError error = deserializeJson(document, file);
        file.close();
        if (error || document["version"] != 1 ||
            !document["buddy_color"].is<uint8_t>() ||
            !document["buddy_fill"].is<bool>()) {
            return false;
        }
        const uint8_t colorIndex = document["buddy_color"].as<uint8_t>();
        if (colorIndex >= 9) return false;
        settings.colorIndex = colorIndex;
        settings.filled = document["buddy_fill"].as<bool>();
        return true;
    }

    bool readTasksFile(const char* path, BuddyTasksSnapshot& tasks) {
        File file = cardFs_.open(path, FILE_READ);
        if (!file) return false;
        StaticJsonDocument<2048> document;
        const DeserializationError error = deserializeJson(document, file);
        file.close();
        if (error || document["version"] != 1 ||
            !document["tasks"].is<JsonArrayConst>()) {
            return false;
        }

        JsonArrayConst taskList = document["tasks"].as<JsonArrayConst>();
        if (taskList.size() > BUDDY_TASKS_MAX) return false;
        BuddyTasksSnapshot candidate = {};
        for (JsonObjectConst task : taskList) {
            if (!task["title"].is<const char*>() ||
                !task["done"].is<bool>()) {
                return false;
            }
            const char* title = task["title"].as<const char*>();
            const size_t titleLength = strlen(title);
            if (!titleLength || titleLength > BUDDY_TASK_TITLE_MAX) {
                return false;
            }
            candidate.titles[candidate.count] = title;
            candidate.done[candidate.count] = task["done"].as<bool>();
            ++candidate.count;
        }
        tasks = candidate;
        return true;
    }
};

#endif
