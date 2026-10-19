#include <Arduino.h>
#include <M5Cardputer.h>
#include "personality/PersonalityConfig.h"
#include "personality/Bitmaps.h"
#include "AudioRiffs.h"
#include "GhostTyper.h"
#include "StateMachine.h"

GhostTyper ghostTyper;
StateMachine stateMachine;

void renderizarMadBit(const uint8_t* bitmap, const char* titulo, const char* mensagem) {
    M5Cardputer.Display.fillScreen(BLACK);
    
    // Moldura principal da tela
    M5Cardputer.Display.drawRect(0, 0, 240, 135, WHITE);
    M5Cardputer.Display.drawRect(2, 2, 236, 131, WHITE);

    // Título Superior
    M5Cardputer.Display.setTextColor(YELLOW, BLACK);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.drawString(titulo, 15, 10);

    // Avatar 64x64 Centralizado no topo
    M5Cardputer.Display.drawXBitmap(88, 22, bitmap, 64, 64, GREEN);

    // Caixa de Mensagem inferior em linha única
    M5Cardputer.Display.drawRoundRect(10, 90, 220, 35, 4, WHITE);
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    M5Cardputer.Display.setCursor(16, 101);
    M5Cardputer.Display.print(mensagem);
}

void setup() {
    Serial.begin(115200);

    auto cfg = M5.config();
    M5Cardputer.begin(cfg, true);

    M5Cardputer.Display.setRotation(1);
    M5Cardputer.Display.setBrightness(128);
    M5Cardputer.Display.fillScreen(BLACK);

    // SplashScreen / Boot Inicial
    M5Cardputer.Display.drawRect(0, 0, 240, 135, WHITE);
    M5Cardputer.Display.setTextColor(GREEN, BLACK);
    M5Cardputer.Display.setTextSize(2);
    M5Cardputer.Display.drawString("MADBIT32", 60, 30);
    
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    M5Cardputer.Display.drawString("Iniciando sistema...", 55, 75);
    
    delay(1000);

    // Estado inicial fixo na Tela Principal
    stateMachine.setEstado(TELA_PRINCIPAL);
    renderizarMadBit(epd_bitmap_madbit_sorriso, "MADBIT :: ONLINE", "Pronto. Use o teclado para comandos.");
}

void loop() {
    M5Cardputer.update(); 

    // Leitura do teclado por eventos de clique (isChange + isPressed)
    if (M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()) {
        Keyboard_Class::KeysState status = M5Cardputer.Keyboard.keysState();

        // Pressionar ENTER: Dispara ação interativa rápida (ex: Toca um Riff)
        if (status.enter) {
            renderizarMadBit(epd_bitmap_madbit_debochado, "MADBIT :: RIFF", "Tocando som pesado... \\m/");
            tocarRiffRock();
            delay(800);
            // Retorna para a tela principal automaticamente após o efeito
            renderizarMadBit(epd_bitmap_madbit_sorriso, "MADBIT :: ONLINE", "Pronto. Use o teclado para comandos.");
        }

        // Pressionar TAB ou Espaço: Alterna para a Tela de Status
        for (auto c : status.word) {
            if (c == '\t' || c == ' ') {
                if (stateMachine.getEstado() == TELA_PRINCIPAL) {
                    stateMachine.setEstado(TELA_STATUS);
                    stateMachine.desenharStatus(85, (millis() / 1000) / 86400); 
                } else {
                    stateMachine.setEstado(TELA_PRINCIPAL);
                    renderizarMadBit(epd_bitmap_madbit_sorriso, "MADBIT :: ONLINE", "Voltei pra base.");
                }
            }
        }
    }

    delay(30);
}