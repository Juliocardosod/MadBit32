#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <Arduino.h>
#include <M5Cardputer.h>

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
    StateMachine() : estadoAtual(TELA_PRINCIPAL), opcaoMenuSelecionada(0) {}

    EstadoTela getEstado() const {
        return estadoAtual;
    }

    void setEstado(EstadoTela novoEstado) {
        estadoAtual = novoEstado;
    }

    void proximaOpcaoMenu(int maxOpcoes) {
        if (maxOpcoes > 0) {
            opcaoMenuSelecionada = (opcaoMenuSelecionada + 1) % maxOpcoes;
        }
    }

    int getOpcaoSelecionada() const {
        return opcaoMenuSelecionada;
    }

    void desenharStatus(int bateria, unsigned long idadeDias) {
        M5Cardputer.Display.fillScreen(BLACK);
        M5Cardputer.Display.drawRect(2, 2, 236, 131, WHITE);

        M5Cardputer.Display.setTextColor(YELLOW, BLACK);
        M5Cardputer.Display.setTextSize(1);
        M5Cardputer.Display.drawString("=== [ STATUS DO MADBIT32 ] ===", 25, 12);

        M5Cardputer.Display.setTextColor(WHITE, BLACK);
        M5Cardputer.Display.setCursor(20, 35);
        M5Cardputer.Display.printf("Bateria: %d%% (Jovem)\n", bateria);
        
        M5Cardputer.Display.setCursor(20, 55);
        M5Cardputer.Display.printf("Idade:   %lu Dias\n", idadeDias);
        
        M5Cardputer.Display.setCursor(20, 75);
        M5Cardputer.Display.drawString("Modo:    Showcase (Ativo)", 20, 75);

        M5Cardputer.Display.setCursor(20, 105);
        M5Cardputer.Display.setTextColor(GREEN, BLACK);
        M5Cardputer.Display.drawString("[ Pressione botao para voltar ]", 20, 105);
    }
};

#endif