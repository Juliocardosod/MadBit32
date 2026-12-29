#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <stdint.h>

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
    TELA_QR_REPOSITORIO,
    TELA_CALENDARIO,
    TELA_CONFIG_ROTINAS,
    TELA_TV
};

class StateMachine {
private:
    EstadoTela estadoAtual;
    EstadoTela historico[6];
    int historicoCount;
    int opcaoMenuSelecionada;
    uint8_t nivelMenu;
    uint8_t categoriaMenu;

    struct MenuItem {
        const char* label;
        EstadoTela destination;
        char icon;
    };

    static const MenuItem* menuItems(uint8_t level, uint8_t category,
                                     int& count) {
        static const MenuItem root[] = {
            {"Apps", TELA_MENU, 'A'},
            {"Sistema", TELA_MENU, 'S'},
            {"Paineis", TELA_MENU, 'P'}
        };
        static const MenuItem apps[] = {
            {"Pomodoro Brutal", TELA_POMODORO, 'O'},
            {"Calendario", TELA_CALENDARIO, 'C'},
            {"Lista de tarefas", TELA_TAREFAS, 'T'},
            {"Spotify", TELA_SPOTIFY, 'M'},
            {"Oraculo do Rock", TELA_ORACULO, 'R'},
            {"Afinador cromatico", TELA_AFINADOR, 'G'},
            {"Monitor de ruido", TELA_RUIDO, 'N'},
            {"Controle remoto TV", TELA_TV, 'V'}
        };
        static const MenuItem system[] = {
            {"Status e diagnostico", TELA_STATUS, 'D'},
            {"Configuracoes", TELA_CONFIGURACOES, 'S'},
            {"Diagnostico de rede", TELA_REDE, 'W'},
            {"QR do repositorio GitHub", TELA_QR_REPOSITORIO, 'Q'}
        };
        static const MenuItem panels[] = {
            {"Previsao do tempo", TELA_PREVISAO, 'W'},
            {"Eventos", TELA_EVENTOS, 'C'},
            {"Spotify", TELA_SPOTIFY, 'M'},
            {"Lista de tarefas", TELA_TAREFAS, 'T'}
        };
        if (level == 0) { count = 3; return root; }
        if (category == 0) { count = 8; return apps; }
        if (category == 1) { count = 4; return system; }
        count = 4; return panels;
    }

    void empilharTelaAtual() {
        if (historicoCount < 6) historico[historicoCount++] = estadoAtual;
    }

public:
    enum { NUM_OPCOES_MENU = 3 };

    StateMachine()
        : estadoAtual(TELA_PRINCIPAL),
                    historicoCount(0),
          opcaoMenuSelecionada(0), nivelMenu(0), categoriaMenu(0) {}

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
        nivelMenu = 0;
        opcaoMenuSelecionada = 0;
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

    int quantidadeOpcoesMenu() const {
        int count = 0;
        menuItems(nivelMenu, categoriaMenu, count);
        return count;
    }

    const char* nomeOpcaoMenu(int index) const {
        int count = 0;
        const MenuItem* items = menuItems(nivelMenu, categoriaMenu, count);
        return index >= 0 && index < count ? items[index].label : "";
    }

    char iconeOpcaoMenu(int index) const {
        int count = 0;
        const MenuItem* items = menuItems(nivelMenu, categoriaMenu, count);
        return index >= 0 && index < count ? items[index].icon : '?';
    }

    const char* tituloMenu() const {
        if (nivelMenu == 0) return "LAUNCHER";
        if (categoriaMenu == 0) return "APPS";
        return categoriaMenu == 1 ? "SISTEMA" : "PAINEIS";
    }

    uint8_t nivelAtualMenu() const { return nivelMenu; }

    void proximaOpcaoMenu(int maxOpcoes = 0) {
        if (maxOpcoes <= 0) maxOpcoes = quantidadeOpcoesMenu();
        if (maxOpcoes > 0) {
            opcaoMenuSelecionada = (opcaoMenuSelecionada + 1) % maxOpcoes;
        }
    }

    void opcaoAnteriorMenu(int maxOpcoes = 0) {
        if (maxOpcoes <= 0) maxOpcoes = quantidadeOpcoesMenu();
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

        int count = 0;
        const MenuItem* items = menuItems(nivelMenu, categoriaMenu, count);
        if (opcaoMenuSelecionada < 0 || opcaoMenuSelecionada >= count)
            return false;
        const MenuItem selected = items[opcaoMenuSelecionada];
        if (nivelMenu == 0) {
            categoriaMenu = static_cast<uint8_t>(opcaoMenuSelecionada);
            nivelMenu = 1;
            opcaoMenuSelecionada = 0;
            return true;
        }
        empilharTelaAtual();
        estadoAtual = selected.destination;
        return true;
    }

    bool voltar() {
        if (estadoAtual == TELA_MENU && nivelMenu > 0) {
            --nivelMenu;
            opcaoMenuSelecionada = 0;
            return true;
        }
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
