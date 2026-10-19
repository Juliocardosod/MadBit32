#include <Arduino.h>
#include <TFT_eSPI.h>
#include "personality/PersonalityConfig.h"
#include "personality/Bitmaps.h"
#include "AudioRiffs.h"
#include "GhostTyper.h"
#include "StateMachine.h"

TFT_eSPI tft = TFT_eSPI();
GhostTyper ghostTyper;
StateMachine stateMachine;

unsigned long ultimoCiclo = 0;
const unsigned long INTERVALO_SHOWCASE_MS = 6000; 

void renderizarMadBit(const uint8_t* bitmap, const char* titulo, const char* mensagem) {
    if (stateMachine.getEstado() != TELA_PRINCIPAL) return; // Se estiver no menu, não sobrescreve

    tft.fillScreen(TFT_BLACK);
    
    tft.drawRect(2, 2, 236, 131, TFT_WHITE);
    tft.drawRect(4, 4, 232, 127, TFT_WHITE);

    tft.drawXBitmap(12, 35, bitmap, 64, 32, TFT_GREEN);

    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.setTextSize(1);
    tft.drawString(titulo, 85, 12);

    tft.drawRoundRect(82, 30, 148, 85, 4, TFT_WHITE);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setCursor(88, 38);
    tft.print(mensagem);
}

void executarCicloShowcase() {
    int sorteio = random(0, 3);

    switch(sorteio) {
        case 0:
            renderizarMadBit(epd_bitmap_madbit_debochado, "MADBIT :: RIFF", MENSAGENS_SOM_RUIM[0]);
            tocarRiffRock();
            break;
        case 1:
            renderizarMadBit(epd_bitmap_madbit_sorriso, "MADBIT :: GHOST", MENSAGENS_TRAVESSURA[0]);
            ghostTyper.digitarMensagem("\\m/ ROCK ON! \\m/");
            break;
        case 2:
            renderizarMadBit(epd_bitmap_madbit_debochado, "MADBIT :: STATUS", MENSAGENS_PRESENCA[0]);
            tocarSomOssinhos();
            break;
    }
}

void setup() {
    Serial.begin(115200);
    pinMode(BUZZER_PIN, OUTPUT);
    
    tft.init();
    tft.setRotation(1);
    tft.fillScreen(TFT_BLACK);

    ghostTyper.inicializar();

    Serial.println("========================================");
    Serial.println("   MADBIT32 - FULL FIRMWARE LOADED");
    Serial.println("========================================");
}

void loop() {
    unsigned long agora = millis();

    // Exemplo de alternância de tela para teste (a cada 12 segundos vai para o Status e volta)
    if ((agora / 12000) % 2 == 0) {
        if (stateMachine.getEstado() != TELA_STATUS) {
            stateMachine.setEstado(TELA_STATUS);
            stateMachine.desenharStatus(tft, 85, 12); // Bateria 85%, Idade 12 dias
        }
    } else {
        if (stateMachine.getEstado() != TELA_PRINCIPAL) {
            stateMachine.setEstado(TELA_PRINCIPAL);
        }
    }

    // Executa a rotina do Showcase se estiver na tela principal
    if (stateMachine.getEstado() == TELA_PRINCIPAL) {
        if (agora - ultimoCiclo >= INTERVALO_SHOWCASE_MS) {
            ultimoCiclo = agora;
            executarCicloShowcase();
        }
    }
    
    delay(50);
}