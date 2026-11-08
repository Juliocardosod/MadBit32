#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

enum EstadoTela {
    TELA_PRINCIPAL,
    TELA_PREVISAO,
    TELA_MENU,
    TELA_STATUS,
    TELA_CONFIGURACOES,
    TELA_CONFIG_REDE,
    TELA_CONFIG_SISTEMA,
    TELA_CONFIG_APPS,
    TELA_CONFIG_CLIMA,
    TELA_AGENDA,
    TELA_EVENTOS,
    TELA_POMODORO,
    TELA_ORACULO,
    TELA_AFINADOR,
    TELA_RUIDO,
    TELA_REDE,
    TELA_TAREFAS,
    TELA_SPOTIFY,
    TELA_BLE,
    TELA_BLE_KEYBOARD,
    TELA_CALENDARIO,
    TELA_CONFIG_ROTINAS
};

class StateMachine {
private:
    EstadoTela estadoAtual;
    EstadoTela historico[6];
    int historicoCount;
    int opcaoMenuSelecionada;

    void empilharTelaAtual() {
        if (historicoCount < 6) historico[historicoCount++] = estadoAtual;
    }

public:
    enum { NUM_OPCOES_MENU = 10 };

    StateMachine()
        : estadoAtual(TELA_PRINCIPAL),
                    historicoCount(0),
          opcaoMenuSelecionada(0) {}

    EstadoTela getEstado() const {
        return estadoAtual;
    }

    void setEstado(EstadoTela novoEstado) {
        estadoAtual = novoEstado;
        historicoCount = 0;
    }

    void abrirMenu() {
        empilharTelaAtual();
        estadoAtual = TELA_MENU;
    }

    void abrirStatus() {
        empilharTelaAtual();
        estadoAtual = TELA_STATUS;
    }

    void abrirSubtela(EstadoTela novaTela) {
        empilharTelaAtual();
        estadoAtual = novaTela;
    }

    bool navegarPainelHorizontal(int direcao) {
        static const EstadoTela paginas[] = {
            TELA_PRINCIPAL,
            TELA_PREVISAO,
            TELA_EVENTOS,
            TELA_SPOTIFY,
            TELA_TAREFAS
        };
        const int totalPaginas = sizeof(paginas) / sizeof(paginas[0]);
        if (direcao == 0) return false;

        int paginaAtual = -1;
        for (int i = 0; i < totalPaginas; ++i) {
            if (paginas[i] == estadoAtual) {
                paginaAtual = i;
                break;
            }
        }
        if (paginaAtual < 0) return false;

        const int passo = direcao < 0 ? -1 : 1;
        estadoAtual = paginas[(paginaAtual + passo + totalPaginas) % totalPaginas];
        historicoCount = 0;
        return true;
    }

    bool estaNoPainelHorizontal() const {
        return estadoAtual == TELA_PRINCIPAL || estadoAtual == TELA_PREVISAO ||
             estadoAtual == TELA_TAREFAS || estadoAtual == TELA_EVENTOS ||
             estadoAtual == TELA_SPOTIFY;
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

        empilharTelaAtual();
        switch (opcaoMenuSelecionada) {
            case 0: estadoAtual = TELA_STATUS; break;
            case 1: estadoAtual = TELA_CONFIGURACOES; break;
            case 2: estadoAtual = TELA_POMODORO; break;
            case 3: estadoAtual = TELA_CALENDARIO; break;
            case 4: estadoAtual = TELA_ORACULO; break;
            case 5: estadoAtual = TELA_AFINADOR; break;
            case 6: estadoAtual = TELA_RUIDO; break;
            case 7: estadoAtual = TELA_REDE; break;
            case 8: estadoAtual = TELA_BLE; break;
            case 9: estadoAtual = TELA_BLE_KEYBOARD; break;
            default: return false;
        }
        return true;
    }

    bool voltar() {
        if (estadoAtual == TELA_PRINCIPAL) {
            return false;
        }
        if (historicoCount > 0) {
            estadoAtual = historico[--historicoCount];
        } else {
            estadoAtual = TELA_PRINCIPAL;
        }
        return true;
    }
};

#endif
