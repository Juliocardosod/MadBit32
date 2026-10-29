#include <cassert>
#include "StateMachine.h"

int main() {
    StateMachine nav;
    assert(nav.getEstado() == TELA_PRINCIPAL);
    assert(nav.getOpcaoSelecionada() == 0);
    assert(nav.estaNoPainelHorizontal());
    assert(nav.navegarPainelHorizontal(1));
    assert(nav.getEstado() == TELA_PREVISAO);
    assert(nav.navegarPainelHorizontal(1));
    assert(nav.getEstado() == TELA_PRINCIPAL);
    assert(nav.navegarPainelHorizontal(-1));
    assert(nav.getEstado() == TELA_PREVISAO);
    assert(nav.voltar());
    assert(nav.getEstado() == TELA_PRINCIPAL);

    assert(!nav.entrarNaOpcaoMenu());
    nav.abrirMenu();
    assert(nav.getEstado() == TELA_MENU);
    assert(!nav.navegarPainelHorizontal(1));
    assert(!nav.estaNoPainelHorizontal());

    nav.opcaoAnteriorMenu();
    assert(nav.getOpcaoSelecionada() == StateMachine::NUM_OPCOES_MENU - 1);
    nav.proximaOpcaoMenu();
    assert(nav.getOpcaoSelecionada() == 0);

    assert(nav.entrarNaOpcaoMenu());
    assert(nav.getEstado() == TELA_STATUS);
    assert(nav.voltar());
    assert(nav.getEstado() == TELA_MENU);

    nav.proximaOpcaoMenu();
    assert(nav.entrarNaOpcaoMenu());
    assert(nav.getEstado() == TELA_CONFIGURACOES);
    assert(nav.voltar());
    assert(nav.getEstado() == TELA_MENU);

    nav.proximaOpcaoMenu();
    assert(nav.entrarNaOpcaoMenu());
    assert(nav.getEstado() == TELA_EVENTOS);
    assert(nav.voltar());
    assert(nav.getEstado() == TELA_MENU);

    nav.opcaoAnteriorMenu();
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

    nav.proximaOpcaoMenu();
    assert(nav.entrarNaOpcaoMenu());
    assert(nav.getEstado() == TELA_EVENTOS);
    assert(nav.voltar());
    assert(nav.getEstado() == TELA_MENU);

    nav.proximaOpcaoMenu();
    assert(nav.entrarNaOpcaoMenu());
    assert(nav.getEstado() == TELA_POMODORO);
    assert(nav.voltar());
    assert(nav.getEstado() == TELA_MENU);

    nav.proximaOpcaoMenu();
    assert(nav.entrarNaOpcaoMenu());
    assert(nav.getEstado() == TELA_ORACULO);
    assert(nav.voltar());
    assert(nav.getEstado() == TELA_MENU);

    nav.proximaOpcaoMenu();
    assert(nav.entrarNaOpcaoMenu());
    assert(nav.getEstado() == TELA_AFINADOR);
    assert(nav.voltar());
    assert(nav.getEstado() == TELA_MENU);

    for (int i = 0; i < 4; ++i) nav.proximaOpcaoMenu();
    assert(nav.getOpcaoSelecionada() == 9);
    assert(nav.entrarNaOpcaoMenu());
    assert(nav.getEstado() == TELA_BLE);
    assert(nav.voltar());
    assert(nav.getEstado() == TELA_MENU);

    nav.proximaOpcaoMenu();
    assert(nav.getOpcaoSelecionada() == 10);
    assert(nav.entrarNaOpcaoMenu());
    assert(nav.getEstado() == TELA_BLE_KEYBOARD);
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
