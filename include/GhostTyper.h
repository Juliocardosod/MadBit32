#ifndef GHOST_TYPER_H
#define GHOST_TYPER_H

#include <NimBLEDevice.h>

class GhostTyper {
public:
    void inicializar() {
        NimBLEDevice::init("MadBit32-BLE");
    }

    void digitarMensagem(const char*) {
    }
};

#endif
