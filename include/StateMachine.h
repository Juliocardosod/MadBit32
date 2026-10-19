#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <Arduino.h>
#include <TFT_eSPI.h>

enum EstadoTela {
    TELA_PRINCIPAL,
    TELA_STATUS,
    TELA_MENU_CONFIG
};

class StateMachine {
private:
    EstadoTela estadoAtual;
    int opcaoMenuSelecionada;

public:
    StateMachine() {
        estadoAtual = TELA_PRINCIPAL;
        opcaoMenuSelecionada = 0;
    }

    EstadoTela getEstado() {
        return estadoAtual;
    }

    void setEstado(EstadoTela novoEstado) {
        estadoAtual = novoEstado;
    }

    void proximaOpcaoMenu(int maxOpcoes) {
        opcaoMenuSelecionada = (opcaoMenuSelecionada + 1) % maxOpcoes;
    }

    int getOpcaoSelecionada() {
        return opcaoMenuSelecionada;
    }

    void desenharStatus(TFT_eSPI &tft, int bateria, unsigned long idadeDias) {
        tft.fillScreen(TFT_BLACK);
        tft.drawRect(2, 2, 236, 131, TFT_WHITE);

        tft.setTextColor(TFT_YELLOW, TFT_BLACK);
        tft.setTextSize(1);
        tft.drawString("=== [ STATUS DO MADBIT32 ] ===", 25, 12);

        tft.setTextColor(TFT_WHITE, TFT_BLACK);
        tft.setCursor(20, 35);
        tft.printf("Bateria: %d%% (Jovem)\n", bateria);
        
        tft.setCursor(20, 55);
        tft.printf("Idade:   %lu Dias\n", idadeDias);
        
        tft.setCursor(20, 75);
        tft.drawString("Modo:    Showcase (Ativo)", 20, 75);

        tft.setCursor(20, 105);
        tft.setTextColor(TFT_GREEN, TFT_BLACK);
        tft.drawString("[ Pressione botao para voltar ]", 20, 105);
    }
};

#endif