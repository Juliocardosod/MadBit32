#include <cassert>
#include "StateMachine.h"

int main() {
    StateMachine nav;
    assert(nav.getEstado() == TELA_PRINCIPAL);
    assert(nav.getOpcaoSelecionada() == 0);
    assert(nav.estaNoPainelHorizontal());

    const EstadoTela carousel[] = {
        TELA_PREVISAO,
        TELA_EVENTOS,
        TELA_SPOTIFY,
        TELA_TAREFAS,
        TELA_PRINCIPAL
    };
    for (EstadoTela page : carousel) {
        assert(nav.navegarPainelHorizontal(1));
        assert(nav.getEstado() == page);
        assert(nav.estaNoPainelHorizontal());
    }

    const EstadoTela reverseCarousel[] = {
        TELA_TAREFAS,
        TELA_SPOTIFY,
        TELA_EVENTOS,
        TELA_PREVISAO,
        TELA_PRINCIPAL
    };
    for (EstadoTela page : reverseCarousel) {
        assert(nav.navegarPainelHorizontal(-1));
        assert(nav.getEstado() == page);
    }
    assert(nav.getEstado() == TELA_PRINCIPAL);
    assert(nav.navegarPainelHorizontal(1));
    assert(nav.voltar());
    assert(nav.getEstado() == TELA_PRINCIPAL);

    assert(!nav.entrarNaOpcaoMenu());
    nav.abrirMenu();
    assert(nav.getEstado() == TELA_MENU);
    assert(!nav.navegarPainelHorizontal(1));
    assert(!nav.estaNoPainelHorizontal());
    assert(StateMachine::NUM_OPCOES_MENU == 10);

    const EstadoTela menuDestinations[] = {
        TELA_STATUS,
        TELA_CONFIGURACOES,
        TELA_POMODORO,
        TELA_CALENDARIO,
        TELA_ORACULO,
        TELA_AFINADOR,
        TELA_RUIDO,
        TELA_REDE,
        TELA_QR_REPOSITORIO,
        TELA_TV
    };
    for (int i = 0; i < StateMachine::NUM_OPCOES_MENU; ++i) {
        assert(nav.getOpcaoSelecionada() == i);
        assert(nav.entrarNaOpcaoMenu());
        assert(nav.getEstado() == menuDestinations[i]);
        assert(nav.voltar());
        assert(nav.getEstado() == TELA_MENU);
        if (i + 1 < StateMachine::NUM_OPCOES_MENU) {
            nav.proximaOpcaoMenu();
        }
    }

    nav.proximaOpcaoMenu();
    assert(nav.getOpcaoSelecionada() == 0);
    nav.opcaoAnteriorMenu();
    assert(nav.getOpcaoSelecionada() == StateMachine::NUM_OPCOES_MENU - 1);
    nav.proximaOpcaoMenu();
    assert(nav.getOpcaoSelecionada() == 0);

    nav.proximaOpcaoMenu();
    assert(nav.entrarNaOpcaoMenu());
    assert(nav.getEstado() == TELA_CONFIGURACOES);
    nav.abrirSubtela(TELA_CONFIG_APPS);
    assert(nav.getEstado() == TELA_CONFIG_APPS);
    nav.abrirSubtela(TELA_AGENDA);
    assert(nav.getEstado() == TELA_AGENDA);
    assert(nav.voltar());
    assert(nav.getEstado() == TELA_CONFIG_APPS);
    assert(nav.voltar());
    assert(nav.getEstado() == TELA_CONFIGURACOES);
    assert(nav.voltar());
    assert(nav.getEstado() == TELA_MENU);
    assert(nav.voltar());
    assert(nav.getEstado() == TELA_PRINCIPAL);
    assert(!nav.voltar());

    nav.abrirStatus();
    assert(nav.getEstado() == TELA_STATUS);
    assert(nav.voltar());
    assert(nav.getEstado() == TELA_PRINCIPAL);
}
