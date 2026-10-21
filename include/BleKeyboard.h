#ifndef MADBIT_BLE_KEYBOARD_H
#define MADBIT_BLE_KEYBOARD_H

#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>
#include <cstring>
#include <vector>
#include <M5Cardputer.h>

class BleKeyboard {
public:
    BleKeyboard()
        : server_(nullptr), hid_(nullptr), inputReport_(nullptr),
          advertising_(nullptr), initialized_(false), active_(false),
                    connected_(false), hasLastReport_(false) {
        memset(lastReport_, 0, sizeof(lastReport_));
    }

    bool start() {
        if (!initialize()) return false;
        if (!advertising_->start()) return false;
        active_ = true;
        connected_ = false;
        hasLastReport_ = false;
        return true;
    }

    void stop() {
        if (!active_) return;
        sendReleaseReport();
        advertising_->stop();
        const std::vector<uint16_t> peers = server_->getPeerDevices();
        for (uint16_t peer : peers) server_->disconnect(peer);
        active_ = false;
        connected_ = false;
        hasLastReport_ = false;
    }

    void update(const Keyboard_Class::KeysState& keys) {
        if (!active_) return;
        if (!server_->getConnectedCount()) {
            if (connected_) advertising_->start();
            connected_ = false;
            hasLastReport_ = false;
            return;
        }
        connected_ = true;

        uint8_t report[REPORT_SIZE] = {};
        report[0] = keys.modifiers;
        const size_t keyCount = keys.hid_keys.size();
        if (keyCount > KEY_SLOTS) {
            memset(&report[2], ROLLOVER_ERROR, KEY_SLOTS);
        } else {
            for (size_t i = 0; i < keyCount; ++i) {
                report[i + 2] = keys.hid_keys[i];
            }
        }

        const bool changed = !hasLastReport_ ||
                             memcmp(report, lastReport_, REPORT_SIZE) != 0;
        if (changed) sendReport(report);
    }

    bool active() const { return active_; }
    bool connected() const { return connected_; }

private:
    static const size_t REPORT_SIZE = 8;
    static const size_t KEY_SLOTS = 6;
    static const uint8_t ROLLOVER_ERROR = 1;
    NimBLEServer* server_;
    NimBLEHIDDevice* hid_;
    NimBLECharacteristic* inputReport_;
    NimBLEAdvertising* advertising_;
    bool initialized_;
    bool active_;
    bool connected_;
    bool hasLastReport_;
    uint8_t lastReport_[REPORT_SIZE];

    static uint8_t* reportMap(uint16_t& size) {
        static uint8_t map[] = {
            0x05, 0x01, 0x09, 0x06, 0xA1, 0x01,
            0x85, 0x01,
            0x05, 0x07, 0x19, 0xE0, 0x29, 0xE7,
            0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x08, 0x81, 0x02,
            0x95, 0x01, 0x75, 0x08, 0x81, 0x01,
            0x95, 0x06, 0x75, 0x08, 0x15, 0x00, 0x25, 0x65,
            0x05, 0x07, 0x19, 0x00, 0x29, 0x65, 0x81, 0x00,
            0xC0
        };
        size = sizeof(map);
        return map;
    }

    bool initialize() {
        if (initialized_) return true;
        if (!NimBLEDevice::getInitialized()) {
            NimBLEDevice::init("MadBit32 Teclado");
        } else {
            NimBLEDevice::setDeviceName("MadBit32 Teclado");
        }
        NimBLEDevice::setSecurityAuth(true, false, true);

        server_ = NimBLEDevice::createServer();
        if (!server_) return false;
        hid_ = new NimBLEHIDDevice(server_);
        if (!hid_) return false;

        hid_->manufacturer("MadBit32");
        hid_->pnp(0x02, 0x303A, 0x1001, 0x0100);
        hid_->hidInfo(0, 1);
        uint16_t reportMapSize = 0;
        hid_->reportMap(reportMap(reportMapSize), reportMapSize);
        inputReport_ = hid_->inputReport(1);
        if (!inputReport_) return false;
        hid_->setBatteryLevel(100);
        hid_->startServices();

        advertising_ = server_->getAdvertising();
        if (!advertising_) return false;
        advertising_->setAppearance(HID_KEYBOARD);
        advertising_->addServiceUUID(hid_->hidService()->getUUID());
        advertising_->setScanResponse(true);
        initialized_ = true;
        return true;
    }

    static bool hasPressedKey(const uint8_t* report) {
        for (size_t i = 2; i < REPORT_SIZE; ++i) {
            if (report[i]) return true;
        }
        return false;
    }

    void sendReport(const uint8_t* report) {
        inputReport_->setValue(report, REPORT_SIZE);
        inputReport_->notify();
        memcpy(lastReport_, report, REPORT_SIZE);
        hasLastReport_ = true;
    }

    void sendReleaseReport() {
        if (!inputReport_ || !server_ || !server_->getConnectedCount()) return;
        static const uint8_t released[REPORT_SIZE] = {};
        inputReport_->setValue(released, REPORT_SIZE);
        inputReport_->notify();
    }
};

#endif