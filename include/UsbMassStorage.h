#ifndef MADBIT_USB_MASS_STORAGE_H
#define MADBIT_USB_MASS_STORAGE_H

#include <Arduino.h>
#include <M5Cardputer.h>
#include <SPI.h>
#include <SD.h>
#include <USB.h>
#include <USBMSC.h>
#include <tusb.h>
#include <cstring>

class UsbMassStorage {
public:
    bool begin() {
        if (active_) return true;
        sectorCount_ = 0;
        ejected_ = false;

        SPI.begin(SD_SCK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);
        if (!SD.begin(SD_CS_PIN, SPI, SD_SPI_FREQUENCY, "/sd", 2, false)) {
            Serial.println("[USB MSC] Falha ao inicializar microSD");
            SPI.end();
            return false;
        }

        const size_t sectors = SD.numSectors();
        const size_t sectorSize = SD.sectorSize();
        if (!sectors || sectors > UINT32_MAX || sectorSize != SECTOR_SIZE) {
            Serial.println("[USB MSC] Capacidade/formato de setor invalido");
            SD.end();
            SPI.end();
            return false;
        }

        msc_.vendorID("MadBit32");
        msc_.productID("Buddy Storage");
        msc_.productRevision("1.0");
        msc_.isWritable(true);
        msc_.onRead(readSector);
        msc_.onWrite(writeSector);
        msc_.onStartStop(startStop);
        sectorCount_ = static_cast<uint32_t>(sectors);
        if (!msc_.begin(static_cast<uint32_t>(sectors), SECTOR_SIZE)) {
            Serial.println("[USB MSC] Falha ao iniciar unidade USB");
            SD.end();
            SPI.end();
            sectorCount_ = 0;
            return false;
        }

        msc_.mediaPresent(true);
        active_ = true;
        if (tud_disconnect()) {
            delay(250);
            if (!tud_connect()) {
                Serial.println("[USB MSC] Falha ao reconectar dispositivo USB");
            }
        } else {
            Serial.println("[USB MSC] Falha ao reinicializar conexao USB");
        }
        return true;
    }

    bool active() const { return active_; }
    bool ejected() const { return ejected_; }

    void stopAndRestart() {
        if (active_) {
            msc_.mediaPresent(false);
            SD.end();
            SPI.end();
            active_ = false;
        }
        M5Cardputer.Display.fillScreen(BLACK);
        M5Cardputer.Display.setTextSize(1);
        M5Cardputer.Display.setTextColor(WHITE, BLACK);
        M5Cardputer.Display.drawCenterString("Saindo do armazenamento USB", 120, 54);
        delay(250);
        ESP.restart();
    }

private:
    static constexpr int SD_CS_PIN = 12;
    static constexpr int SD_MOSI_PIN = 14;
    static constexpr int SD_SCK_PIN = 40;
    static constexpr int SD_MISO_PIN = 39;
    static constexpr uint32_t SD_SPI_FREQUENCY = 10000000;
    static constexpr uint32_t SECTOR_SIZE = 512;

    static USBMSC msc_;
    static bool active_;
    static uint32_t sectorCount_;
    static uint8_t sectorBuffer_[SECTOR_SIZE];
    static volatile bool ejected_;

    static int32_t readSector(uint32_t lba, uint32_t offset,
                              void* buffer, uint32_t length) {
        uint8_t* output = static_cast<uint8_t*>(buffer);
        uint32_t copied = 0;
        while (copied < length) {
            if (lba >= sectorCount_ || offset >= SECTOR_SIZE ||
                !SD.readRAW(sectorBuffer_, lba)) {
                Serial.println("[USB MSC] Erro ao ler setor do microSD");
                return -1;
            }
            const uint32_t chunk = min(length - copied, SECTOR_SIZE - offset);
            memcpy(output + copied, sectorBuffer_ + offset, chunk);
            copied += chunk;
            ++lba;
            offset = 0;
        }
        return static_cast<int32_t>(copied);
    }

    static int32_t writeSector(uint32_t lba, uint32_t offset,
                               uint8_t* buffer, uint32_t length) {
        uint32_t copied = 0;
        while (copied < length) {
            if (lba >= sectorCount_ || offset >= SECTOR_SIZE) {
                Serial.println("[USB MSC] Offset de escrita invalido");
                return -1;
            }
            const uint32_t chunk = min(length - copied, SECTOR_SIZE - offset);
            if (offset != 0 || chunk != SECTOR_SIZE) {
                if (!SD.readRAW(sectorBuffer_, lba)) {
                    Serial.println("[USB MSC] Erro ao preparar setor do microSD");
                    return -1;
                }
            }
            memcpy(sectorBuffer_ + offset, buffer + copied, chunk);
            if (!SD.writeRAW(sectorBuffer_, lba)) {
                Serial.println("[USB MSC] Erro ao gravar setor no microSD");
                return -1;
            }
            copied += chunk;
            ++lba;
            offset = 0;
        }
        return static_cast<int32_t>(copied);
    }

    static bool startStop(uint8_t, bool start, bool loadEject) {
        if (loadEject) ejected_ = !start;
        return true;
    }
};

USBMSC UsbMassStorage::msc_;
bool UsbMassStorage::active_ = false;
uint32_t UsbMassStorage::sectorCount_ = 0;
uint8_t UsbMassStorage::sectorBuffer_[UsbMassStorage::SECTOR_SIZE] = {};
volatile bool UsbMassStorage::ejected_ = false;

#endif
