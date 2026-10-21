#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

enum EstadoTela {
    TELA_PRINCIPAL,
    TELA_MENU,
    TELA_STATUS,
    TELA_CONFIGURACOES,
    TELA_AGENDA,
    TELA_EVENTOS,
    TELA_POMODORO,
    TELA_ORACULO,
    TELA_AFINADOR,
    TELA_RUIDO,
    TELA_REDE,
    TELA_TAREFAS,
    TELA_BLE
};

class StateMachine {
private:
    EstadoTela estadoAtual;
    EstadoTela telaAnterior;
    EstadoTela telaPaiMenu;
    int opcaoMenuSelecionada;

public:
    enum { NUM_OPCOES_MENU = 11 };

    StateMachine()
        : estadoAtual(TELA_PRINCIPAL),
          telaAnterior(TELA_PRINCIPAL),
          telaPaiMenu(TELA_PRINCIPAL),
          opcaoMenuSelecionada(0) {}

    EstadoTela getEstado() const {
        return estadoAtual;
    }

    void setEstado(EstadoTela novoEstado) {
        estadoAtual = novoEstado;
    }

    void abrirMenu() {
        telaPaiMenu = estadoAtual;
        estadoAtual = TELA_MENU;
    }

    void abrirStatus() {
        telaAnterior = estadoAtual;
        estadoAtual = TELA_STATUS;
    }

    void proximaOpcaoMenu(int maxOpcoes = NUM_OPCOES_MENU) {
        if (maxOpcoes > 0) {
            opcaoMenuSelecionada = (opcaoMenuSelecionada + 1) % maxOpcoes;
        }
    }

    void opcaoAnteriorMenu(int maxOpcoes = NUM_OPCOES_MENU) {
        if (maxOpcoes > 0) {
            opcaoMenuSelecionada =
                (opcaoMenuSelecionada + maxOpcoes - 1) % maxOpcoes;
        }
    }

    int getOpcaoSelecionada() const {
        return opcaoMenuSelecionada;
    }

    bool entrarNaOpcaoMenu() {
        if (estadoAtual != TELA_MENU) {
            return false;
        }

        telaAnterior = TELA_MENU;
        switch (opcaoMenuSelecionada) {
            case 0: estadoAtual = TELA_STATUS; break;
            case 1: estadoAtual = TELA_CONFIGURACOES; break;
            case 2: estadoAtual = TELA_AGENDA; break;
            case 3: estadoAtual = TELA_EVENTOS; break;
            case 4: estadoAtual = TELA_POMODORO; break;
            case 5: estadoAtual = TELA_ORACULO; break;
            case 6: estadoAtual = TELA_AFINADOR; break;
            case 7: estadoAtual = TELA_RUIDO; break;
            case 8: estadoAtual = TELA_REDE; break;
            case 9: estadoAtual = TELA_TAREFAS; break;
            case 10: estadoAtual = TELA_BLE; break;
            default: return false;
        }
        return true;
    }

    bool voltar() {
        if (estadoAtual == TELA_PRINCIPAL) {
            return false;
        }
        estadoAtual = estadoAtual == TELA_MENU ? telaPaiMenu : telaAnterior;
        return true;
    }
};

#endif
