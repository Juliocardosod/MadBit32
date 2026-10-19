#ifndef GHOST_TYPER_H
#define GHOST_TYPER_H

#include <NimBLEDevice.h>

class GhostTyper {
public:
    void inicializar() {
        NimBLEDevice::init("MadBit32-BLE");
        Serial.println("💀 [BLE]: Ghost Typer pronto para pareamento!");
    }

    void digitarMensagem(const char* texto) {
        Serial.print("⌨️ [GHOST TYPER]: Simulando digitação no PC -> ");
        Serial.println(texto);
    }
};

#endif