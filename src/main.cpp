#include <Arduino.h>
#include <M5Cardputer.h>
#include "KeyboardControls.h"
#include "personality/Bitmaps.h"
#include "personality/BatteryAge.h"
#include "personality/FaceSelector.h"
#include "personality/PhraseSelector.h"
#include "routines/AmbientNoiseRoutine.h"
#include "routines/RoutineManager.h"
#include "StateMachine.h"
#include "apps/NativeApps.h"
#include "WifiSettings.h"
#include "CalendarConfig.h"
#include "CalendarSettings.h"
#include "WeatherDisplay.h"
#include "GoogleCalendar.h"

static_assert(sizeof(epd_bitmap_madbit_ironia_1) ==
                  MADBIT_FACE_WIDTH * MADBIT_FACE_HEIGHT / 8,
              "Cada face deve ser um bitmap XBM de 96x64 pixels");
static_assert(sizeof(epd_bitmap_madbit_skeleton_shape) ==
                  MADBIT_FACE_WIDTH * MADBIT_FACE_HEIGHT / 8,
              "O preenchimento do esqueletinho deve ter 96x64 pixels");
static_assert(sizeof(epd_bitmap_madbit_skeleton_ink) ==
                  MADBIT_FACE_WIDTH * MADBIT_FACE_HEIGHT / 8,
              "O contorno do esqueletinho deve ter 96x64 pixels");

StateMachine stateMachine;
FaceSelector seletorFaces;
PhraseSelector seletorFrases;
RoutineManager gerenciadorRotinas;
WifiSettings wifiSettings;
CalendarSettings calendarSettings;
WeatherDisplay weatherDisplay;
GoogleCalendar googleCalendar;
String avisoAgendaAtual;
String tituloEventoAgendaAtual;
bool eventoAgendaEmCurso = false;
bool tituloAgendaVisivel = false;
uint32_t proximaAlternanciaAgenda = 0;
uint8_t indiceEventoVisivel = 0;
AmbientNoiseRoutine rotinaBarulhoAmbiente;
BatteryAgeStage idadeBateriaAtual = BATTERY_AGE_UNKNOWN;
FaceReaction reacaoAtual = FACE_IRONIA;
uint8_t variacaoAtual = 0;
uint8_t brilhoTela = 128;
const char* mensagemAtual = "Motor ligado. Juizo opcional.";
bool bateriaInicializada = false;
uint32_t ultimaLeituraBateria = 0;
uint32_t ultimaReacaoIdle = 0;
bool reacaoCuriosaAtiva = false;
PhraseGroup grupoFrasesAtual = PHRASES_IRONY;
FaceReaction reacaoAmbienteAtual = FACE_IRONIA;
uint32_t proximaFalaEm = 0;
uint32_t sumirFalaEm = 0;
bool falaVisivel = false;

const uint32_t INTERVALO_REACAO_IDLE_MS = 12000UL;
const uint32_t DURACAO_REACAO_CURIOSA_MS = 3000UL;
const uint32_t DURACAO_FALA_MS = 5000UL;
const int HOME_BUDDY_X = 48;
const int HOME_BUDDY_Y = 4;

const char* const opcoesMenu[] = {
    "Status e diagnostico",
    "Wi-Fi e rede",
    "Google Agenda",
    "Eventos de hoje",
    "Pomodoro Brutal",
    "Oraculo do Rock",
    "Afinador FFT"
};

void desenharMoldura(const char* titulo) {
    M5Cardputer.Display.fillScreen(BLACK);
    M5Cardputer.Display.drawRect(2, 2, 236, 131, WHITE);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(YELLOW, BLACK);
    M5Cardputer.Display.drawString(titulo, 12, 9);
    M5Cardputer.Display.drawFastHLine(10, 21, 220, DARKGREY);
}

void desenharRodape(const char* texto) {
    M5Cardputer.Display.setTextColor(GREEN, BLACK);
    M5Cardputer.Display.drawString(texto, 12, 117);
}

const uint8_t* bitmapDaReacao(FaceReaction reacao, uint8_t variacao) {
    if (reacao < FACE_IRONIA || reacao >= FACE_REACTION_COUNT) {
        reacao = FACE_IRONIA;
    }
    if (variacao >= MADBIT_FACE_VARIANTS) {
        variacao = 0;
    }
    return epd_bitmap_madbit_faces[reacao][variacao];
}

void escolherFace(FaceReaction reacao) {
    reacaoAtual = reacao;
    const int anterior = seletorFaces.ultimo(reacao);
    const long limite = anterior < 0 ? MADBIT_FACE_VARIANTS
                                     : MADBIT_FACE_VARIANTS - 1;
    variacaoAtual = seletorFaces.sortear(
        reacao, static_cast<uint32_t>(random(limite)), MADBIT_FACE_VARIANTS);
}

void mostrarFala(PhraseGroup grupoFrases) {
    grupoFrasesAtual = grupoFrases;
    mensagemAtual = seletorFrases.choose(
        grupoFrases, static_cast<uint32_t>(random(0, 1000000)));
    const uint32_t agora = millis();
    falaVisivel = true;
    sumirFalaEm = agora + DURACAO_FALA_MS;
    proximaFalaEm = agora + static_cast<uint32_t>(random(45000, 120001));
}

bool alternarTituloEventoAgenda(uint32_t agora) {
    const String titulo = googleCalendar.activeEventTitle();
    if (!titulo.length()) {
        if (!eventoAgendaEmCurso) return false;
        eventoAgendaEmCurso = false;
        tituloAgendaVisivel = false;
        tituloEventoAgendaAtual = "";
        falaVisivel = false;
        proximaFalaEm = agora + static_cast<uint32_t>(random(45000, 120001));
        return true;
    }

    eventoAgendaEmCurso = true;
    if (titulo != tituloEventoAgendaAtual) {
        tituloEventoAgendaAtual = titulo;
        avisoAgendaAtual = String("Agenda: ") + titulo;
        tituloAgendaVisivel = true;
        mensagemAtual = avisoAgendaAtual.c_str();
        falaVisivel = true;
        proximaAlternanciaAgenda = agora + 7000UL;
        return true;
    }
    if (static_cast<int32_t>(agora - proximaAlternanciaAgenda) < 0) return false;

    if (tituloAgendaVisivel) {
        tituloAgendaVisivel = false;
        mensagemAtual = seletorFrases.choose(
            grupoFrasesAtual, static_cast<uint32_t>(random(0, 1000000)));
    } else {
        tituloAgendaVisivel = true;
        avisoAgendaAtual = String("Agenda: ") + titulo;
        mensagemAtual = avisoAgendaAtual.c_str();
    }
    falaVisivel = true;
    proximaAlternanciaAgenda = agora + 7000UL;
    return true;
}

void escolherReacao(FaceReaction reacao, PhraseGroup grupoFrases) {
    escolherFace(reacao);
    reacaoAmbienteAtual = reacao;
    mostrarFala(grupoFrases);
}

void desenharMarcasDeIdade() {
    if (idadeBateriaAtual >= BATTERY_AGE_AGING) {
        M5Cardputer.Display.drawFastHLine(76, 43, 11, WHITE);
        M5Cardputer.Display.drawFastHLine(165, 43, 11, WHITE);
    }
    if (idadeBateriaAtual >= BATTERY_AGE_OLD) {
        M5Cardputer.Display.drawFastHLine(72, 48, 8, WHITE);
        M5Cardputer.Display.drawFastHLine(172, 48, 8, WHITE);
        M5Cardputer.Display.drawPixel(84, 40, WHITE);
        M5Cardputer.Display.drawPixel(166, 40, WHITE);
    }
}

void desenharBitmapAmpliado(int x, int y, const uint8_t* bitmap, uint16_t color) {
    const int largura = MADBIT_FACE_WIDTH * 3 / 2;
    const int altura = MADBIT_FACE_HEIGHT * 3 / 2;
    for (int dy = 0; dy < altura; ++dy) {
        const int sy = dy * 2 / 3;
        int runStart = -1;
        for (int dx = 0; dx <= largura; ++dx) {
            bool ativo = false;
            if (dx < largura) {
                const int sx = dx * 2 / 3;
                const int bit = sy * MADBIT_FACE_WIDTH + sx;
                ativo = (bitmap[bit / 8] & (1U << (bit % 8))) != 0;
            }
            if (ativo && runStart < 0) {
                runStart = dx;
            } else if (!ativo && runStart >= 0) {
                M5Cardputer.Display.drawFastHLine(
                    x + runStart, y + dy, dx - runStart, color);
                runStart = -1;
            }
        }
    }
}

void desenharFraseInicio() {
    if (!falaVisivel || !mensagemAtual || !mensagemAtual[0]) return;
    const String frase(mensagemAtual);
    const int maxChars = 38;
    int inicio = 0;
    int linha = 0;
    while (inicio < frase.length() && linha < 2) {
        int fim = inicio + maxChars;
        if (fim >= frase.length()) fim = frase.length();
        else {
            int quebra = frase.lastIndexOf(' ', fim);
            if (quebra <= inicio) quebra = fim;
            fim = quebra;
        }
        String trecho = frase.substring(inicio, fim);
        trecho.trim();
        M5Cardputer.Display.setTextColor(WHITE, BLACK);
        M5Cardputer.Display.setTextSize(1);
        M5Cardputer.Display.drawCenterString(trecho, 120, linha == 0 ? 108 : 120);
        inicio = fim + 1;
        ++linha;
    }
}

void desenharNuvemClima(int x, int y, uint16_t color) {
    M5Cardputer.Display.fillCircle(x + 5, y + 8, 3, color);
    M5Cardputer.Display.fillCircle(x + 9, y + 6, 4, color);
    M5Cardputer.Display.fillCircle(x + 13, y + 8, 3, color);
    M5Cardputer.Display.fillRect(x + 4, y + 8, 10, 4, color);
}

void desenharIconeClima(int x, int y, WeatherIcon icon) {
    switch (icon) {
        case WEATHER_ICON_SUN:
            M5Cardputer.Display.drawCircle(x + 8, y + 7, 3, YELLOW);
            M5Cardputer.Display.drawFastHLine(x + 2, y + 7, 3, YELLOW);
            M5Cardputer.Display.drawFastHLine(x + 11, y + 7, 3, YELLOW);
            M5Cardputer.Display.drawFastVLine(x + 8, y + 1, 3, YELLOW);
            M5Cardputer.Display.drawFastVLine(x + 8, y + 10, 3, YELLOW);
            M5Cardputer.Display.drawLine(x + 3, y + 2, x + 5, y + 4, YELLOW);
            M5Cardputer.Display.drawLine(x + 11, y + 10, x + 13, y + 12, YELLOW);
            M5Cardputer.Display.drawLine(x + 11, y + 4, x + 13, y + 2, YELLOW);
            M5Cardputer.Display.drawLine(x + 3, y + 12, x + 5, y + 10, YELLOW);
            break;
        case WEATHER_ICON_MOON:
            M5Cardputer.Display.fillCircle(x + 8, y + 7, 5, YELLOW);
            M5Cardputer.Display.fillCircle(x + 11, y + 4, 5, BLACK);
            break;
        case WEATHER_ICON_PARTLY_CLOUDY:
            M5Cardputer.Display.fillCircle(x + 5, y + 5, 3, YELLOW);
            M5Cardputer.Display.drawLine(x + 5, y, x + 5, y + 1, YELLOW);
            M5Cardputer.Display.drawLine(x + 1, y + 4, x + 2, y + 4, YELLOW);
            desenharNuvemClima(x, y + 2, LIGHTGREY);
            break;
        case WEATHER_ICON_CLOUD:
            desenharNuvemClima(x, y + 1, LIGHTGREY);
            break;
        case WEATHER_ICON_FOG:
            M5Cardputer.Display.drawFastHLine(x + 2, y + 4, 12, LIGHTGREY);
            M5Cardputer.Display.drawFastHLine(x, y + 7, 13, LIGHTGREY);
            M5Cardputer.Display.drawFastHLine(x + 3, y + 10, 11, LIGHTGREY);
            break;
        case WEATHER_ICON_RAIN:
            desenharNuvemClima(x, y, LIGHTGREY);
            M5Cardputer.Display.drawLine(x + 5, y + 12, x + 4, y + 14, CYAN);
            M5Cardputer.Display.drawLine(x + 10, y + 12, x + 9, y + 14, CYAN);
            M5Cardputer.Display.drawLine(x + 14, y + 12, x + 13, y + 14, CYAN);
            break;
        case WEATHER_ICON_SNOW:
            desenharNuvemClima(x, y, LIGHTGREY);
            M5Cardputer.Display.drawPixel(x + 5, y + 13, CYAN);
            M5Cardputer.Display.drawPixel(x + 10, y + 14, CYAN);
            M5Cardputer.Display.drawPixel(x + 14, y + 13, CYAN);
            break;
        case WEATHER_ICON_THUNDER:
            desenharNuvemClima(x, y, LIGHTGREY);
            M5Cardputer.Display.drawLine(x + 9, y + 10, x + 6, y + 14, YELLOW);
            M5Cardputer.Display.drawLine(x + 6, y + 14, x + 9, y + 14, YELLOW);
            M5Cardputer.Display.drawLine(x + 9, y + 14, x + 7, y + 16, YELLOW);
            break;
        default:
            break;
    }
}

void desenharSino(int x, int y) {
    M5Cardputer.Display.drawRoundRect(x + 3, y + 2, 9, 10, 4, YELLOW);
    M5Cardputer.Display.drawFastHLine(x + 2, y + 11, 11, YELLOW);
    M5Cardputer.Display.fillCircle(x + 7, y + 14, 1, YELLOW);
    M5Cardputer.Display.drawPixel(x + 7, y, YELLOW);
}

void renderizarInicio() {
    M5Cardputer.Display.fillScreen(BLACK);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(CYAN, BLACK);
    if (weatherDisplay.hasTemperature()) {
        char temperatura[8];
        snprintf(temperatura, sizeof(temperatura), "%dC", weatherDisplay.temperature());
        M5Cardputer.Display.drawString(temperatura, 2, 2);
        desenharIconeClima(1, 14, weatherDisplay.icon());
    } else if (wifiSettings.status() == WL_CONNECTED) {
        M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
        M5Cardputer.Display.drawString("--C", 2, 2);
    }
    if (wifiSettings.status() == WL_CONNECTED) {
        M5Cardputer.Display.setTextColor(GREEN, BLACK);
        M5Cardputer.Display.drawRightString("WiFi", 238, 2);
    }
    if (calendarSettings.enabled() && googleCalendar.hasEventsToday()) {
        desenharSino(220, 15);
    }
    if (idadeBateriaAtual == BATTERY_AGE_SKELETON) {
        desenharBitmapAmpliado(HOME_BUDDY_X, HOME_BUDDY_Y,
                               epd_bitmap_madbit_skeleton_shape, WHITE);
        desenharBitmapAmpliado(HOME_BUDDY_X, HOME_BUDDY_Y,
                               epd_bitmap_madbit_skeleton_ink, BLACK);
    } else {
        desenharBitmapAmpliado(
            HOME_BUDDY_X, HOME_BUDDY_Y,
            bitmapDaReacao(reacaoAtual, variacaoAtual), GREEN);
        desenharMarcasDeIdade();
    }
    desenharFraseInicio();
}

void renderizarMenu() {
    desenharMoldura("MENU PRINCIPAL");
    for (int i = 0; i < StateMachine::NUM_OPCOES_MENU; ++i) {
        const int y = 26 + i * 12;
        const bool selecionada = i == stateMachine.getOpcaoSelecionada();
        if (selecionada) {
            M5Cardputer.Display.drawRoundRect(10, y - 2, 220, 12, 3, YELLOW);
        }
        M5Cardputer.Display.setTextColor(selecionada ? YELLOW : WHITE, BLACK);
        M5Cardputer.Display.drawString(selecionada ? ">" : " ", 17, y);
        M5Cardputer.Display.drawString(opcoesMenu[i], 31, y);
    }
    desenharRodape(";/.: mover  ENTER: abrir");
}

void renderizarStatus() {
    desenharMoldura("STATUS E DIAGNOSTICO");
    M5Cardputer.Display.setTextColor(WHITE, BLACK);

    const int bateria = M5Cardputer.Power.getBatteryLevel();
    char linha[48];
    if (bateria >= 0) {
        snprintf(linha, sizeof(linha), "Bateria: %d%%", bateria);
    } else {
        snprintf(linha, sizeof(linha), "Bateria: indisponivel");
    }
    M5Cardputer.Display.drawString(linha, 16, 29);

    const uint32_t uptimeSegundos = millis() / 1000UL;
    const uint32_t dias = uptimeSegundos / 86400UL;
    const uint32_t horas = (uptimeSegundos / 3600UL) % 24UL;
    const uint32_t minutos = (uptimeSegundos / 60UL) % 60UL;
    snprintf(linha, sizeof(linha), "Uptime: %lu d %02lu:%02lu",
             static_cast<unsigned long>(dias),
             static_cast<unsigned long>(horas),
             static_cast<unsigned long>(minutos));
    M5Cardputer.Display.drawString(linha, 16, 46);

    snprintf(linha, sizeof(linha), "Heap livre: %lu KB",
             static_cast<unsigned long>(ESP.getFreeHeap() / 1024UL));
    M5Cardputer.Display.drawString(linha, 16, 63);

    snprintf(linha, sizeof(linha), "CPU: %u MHz",
             static_cast<unsigned int>(ESP.getCpuFreqMHz()));
    M5Cardputer.Display.drawString(linha, 16, 80);
    snprintf(linha, sizeof(linha), "Wi-Fi: %s",
             WiFi.status() == WL_CONNECTED ? "conectado" : "desconectado");
    M5Cardputer.Display.drawString(linha, 16, 97);
    String climaStatus = "Clima: " + weatherDisplay.statusText(
        wifiSettings.status() == WL_CONNECTED);
    if (climaStatus.length() > 29) climaStatus = climaStatus.substring(0, 26) + "...";
    M5Cardputer.Display.drawString(climaStatus, 16, 108);
    desenharRodape("`: voltar");
}

void renderizarConfiguracoes() {
    wifiSettings.draw(brilhoTela);
}

void renderizarAgenda() {
    const bool configurada = String(GOOGLE_CALENDAR_ENDPOINT).length() &&
                             String(GOOGLE_CALENDAR_KEY).length();
    calendarSettings.draw(googleCalendar.statusMessage(
        calendarSettings.enabled(), wifiSettings.status() == WL_CONNECTED,
        configurada));
}

void renderizarEventosHoje() {
    desenharMoldura("EVENTOS DE HOJE");
    if (!calendarSettings.enabled()) {
        M5Cardputer.Display.setTextColor(WHITE, BLACK);
        M5Cardputer.Display.drawString("Agenda desativada", 16, 48);
    } else if (!googleCalendar.fetched()) {
        M5Cardputer.Display.setTextColor(WHITE, BLACK);
        String status = googleCalendar.statusMessage(
            calendarSettings.enabled(), wifiSettings.status() == WL_CONNECTED,
            String(GOOGLE_CALENDAR_ENDPOINT).length() &&
                String(GOOGLE_CALENDAR_KEY).length());
        if (status.length() > 30) status = status.substring(0, 27) + "...";
        M5Cardputer.Display.drawString(status, 16, 48);
    } else if (!googleCalendar.eventCount()) {
        M5Cardputer.Display.setTextColor(WHITE, BLACK);
        M5Cardputer.Display.drawString("Nenhum evento hoje", 16, 48);
    } else {
        const uint8_t count = googleCalendar.eventCount();
        if (indiceEventoVisivel >= count) indiceEventoVisivel = count - 1;
        for (uint8_t row = 0; row < 5 && indiceEventoVisivel + row < count; ++row) {
            const GoogleCalendar::Event& event =
                googleCalendar.eventAt(indiceEventoVisivel + row);
            const String hora = event.time;
            String titulo = event.title;
            if (titulo.length() > 22) titulo = titulo.substring(0, 20) + "..";
            M5Cardputer.Display.setTextColor(CYAN, BLACK);
            M5Cardputer.Display.drawString(hora, 12, 29 + row * 16);
            M5Cardputer.Display.setTextColor(WHITE, BLACK);
            M5Cardputer.Display.drawString(titulo, 55, 29 + row * 16);
        }
        M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
        M5Cardputer.Display.drawString(
            String(indiceEventoVisivel + 1) + "/" + String(count) +
                " ;/. rolar  R atualizar",
            12, 108);
    }
    desenharRodape("`: voltar");
}

void renderizarAplicativo(const char* titulo, const char* linha1,
                          const char* linha2) {
    desenharMoldura(titulo);
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    M5Cardputer.Display.drawString(linha1, 16, 49);
    M5Cardputer.Display.drawString(linha2, 16, 68);
    desenharRodape("`: voltar ao menu");
}

void renderizarTela() {
    switch (stateMachine.getEstado()) {
        case TELA_PRINCIPAL:
            renderizarInicio();
            break;
        case TELA_MENU:
            renderizarMenu();
            break;
        case TELA_STATUS:
            renderizarStatus();
            break;
        case TELA_CONFIGURACOES:
            renderizarConfiguracoes();
            break;
        case TELA_AGENDA:
            renderizarAgenda();
            break;
        case TELA_EVENTOS:
            renderizarEventosHoje();
            break;
        case TELA_POMODORO:
            NativeApps::drawPomodoro(millis());
            break;
        case TELA_ORACULO:
            NativeApps::drawOracle();
            break;
        case TELA_AFINADOR:
            NativeApps::drawTuner();
            break;
    }
}

void processarRotinas() {
    // O afinador precisa do microfone sem concorrencia da rotina ambiente.
    if (stateMachine.getEstado() == TELA_AFINADOR) {
        return;
    }
    RoutineEvent eventos[RoutineManager::MAX_ROUTINES];
    const size_t quantidade = gerenciadorRotinas.update(
        millis(), eventos, RoutineManager::MAX_ROUTINES);
    bool mudou = false;
    const uint32_t agora = millis();

    if (!eventoAgendaEmCurso && falaVisivel &&
        static_cast<int32_t>(agora - sumirFalaEm) >= 0) {
        falaVisivel = false;
        mudou = true;
    }

    for (size_t i = 0; i < quantidade; ++i) {
        if (eventos[i] == ROUTINE_EVENT_AMBIENT_NOISE) {
            escolherFace(FACE_RUIDO);
            reacaoAmbienteAtual = FACE_RUIDO;
            grupoFrasesAtual = PHRASES_NOISE;
            mudou = true;
        } else if (eventos[i] == ROUTINE_EVENT_AMBIENT_SILENCE) {
            escolherFace(FACE_IRONIA);
            reacaoAmbienteAtual = FACE_IRONIA;
            grupoFrasesAtual = PHRASES_SILENCE;
            mudou = true;
        }
    }

    // A tela principal também ganha vida sem depender do microfone.
    if (stateMachine.getEstado() == TELA_PRINCIPAL) {
        if (reacaoCuriosaAtiva &&
            agora - ultimaReacaoIdle >= DURACAO_REACAO_CURIOSA_MS) {
            escolherFace(reacaoAmbienteAtual);
            reacaoCuriosaAtiva = false;
            ultimaReacaoIdle = agora;
            mudou = true;
        } else if (!reacaoCuriosaAtiva &&
                   agora - ultimaReacaoIdle >= INTERVALO_REACAO_IDLE_MS) {
            escolherFace(FACE_CURIOSO);
            reacaoCuriosaAtiva = true;
            ultimaReacaoIdle = agora;
            mudou = true;
        }

        if (!eventoAgendaEmCurso &&
            static_cast<int32_t>(agora - proximaFalaEm) >= 0) {
            mostrarFala(grupoFrasesAtual);
            mudou = true;
        }
    }

    if (mudou && stateMachine.getEstado() == TELA_PRINCIPAL) {
        renderizarTela();
    }
}

void atualizarIdadePelaBateria() {
    const uint32_t agora = millis();
    if (agora - ultimaLeituraBateria < 15000UL) {
        return;
    }
    ultimaLeituraBateria = agora;

    const int nivelBateria = M5Cardputer.Power.getBatteryLevel();
    const BatteryAgeStage novaIdade = BatteryAge::fromPercent(nivelBateria);
    if (novaIdade == BATTERY_AGE_UNKNOWN) {
        return;
    }
    if (!bateriaInicializada) {
        idadeBateriaAtual = novaIdade;
        bateriaInicializada = true;
        if (novaIdade == BATTERY_AGE_SKELETON) {
            mostrarFala(PHRASES_SKELETON);
        }
        if (stateMachine.getEstado() == TELA_PRINCIPAL) {
            renderizarTela();
        }
        return;
    }
    if (novaIdade == idadeBateriaAtual) {
        return;
    }

    const BatteryAgeStage idadeAnterior = idadeBateriaAtual;
    idadeBateriaAtual = novaIdade;
    if (novaIdade == BATTERY_AGE_SKELETON) {
        mostrarFala(PHRASES_SKELETON);
    } else if (idadeAnterior == BATTERY_AGE_SKELETON) {
        mostrarFala(PHRASES_IRONY);
    }
    if (stateMachine.getEstado() == TELA_PRINCIPAL) {
        renderizarTela();
    }
}

void setup() {
    Serial.begin(115200);
    auto cfg = M5.config();
    M5Cardputer.begin(cfg, true);
    wifiSettings.begin();
    calendarSettings.begin(GOOGLE_CALENDAR_ENABLED,
                           GOOGLE_CALENDAR_INTERVAL_MINUTES);
    gerenciadorRotinas.add(rotinaBarulhoAmbiente);
    gerenciadorRotinas.begin();
    idadeBateriaAtual = BatteryAge::fromPercent(
        M5Cardputer.Power.getBatteryLevel());
    bateriaInicializada = idadeBateriaAtual != BATTERY_AGE_UNKNOWN;
    ultimaLeituraBateria = millis();

    M5Cardputer.Display.setRotation(1);
    M5Cardputer.Display.setBrightness(brilhoTela);
    M5Cardputer.Display.fillScreen(BLACK);

    M5Cardputer.Display.drawRect(2, 2, 236, 131, WHITE);
    M5Cardputer.Display.setTextColor(GREEN, BLACK);
    M5Cardputer.Display.setTextSize(2);
    M5Cardputer.Display.drawString("MADBIT32", 60, 34);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    M5Cardputer.Display.drawString("Iniciando sistema...", 58, 75);
    delay(700);

    randomSeed(micros());
    ultimaReacaoIdle = millis();
    escolherReacao(FACE_IRONIA,
                    idadeBateriaAtual == BATTERY_AGE_SKELETON
                        ? PHRASES_SKELETON
                        : PHRASES_IRONY);
    stateMachine.setEstado(TELA_PRINCIPAL);
    renderizarTela();
}

void loop() {
    M5Cardputer.update();
    processarRotinas();
    atualizarIdadePelaBateria();

    const bool wifiConectado = wifiSettings.status() == WL_CONNECTED;
    const bool climaAtualizado = weatherDisplay.update(
        wifiSettings.city(), wifiConectado, millis());
    const String avisoAgenda = googleCalendar.update(
        GOOGLE_CALENDAR_ENDPOINT, GOOGLE_CALENDAR_KEY,
        calendarSettings.enabled(), wifiConectado,
        calendarSettings.intervalMinutes(), millis());
    const bool agendaMudou = alternarTituloEventoAgenda(millis());
    static uint32_t ultimaRevisaoAgenda = 0;
    const bool listaAgendaMudou = googleCalendar.revision() != ultimaRevisaoAgenda;
    ultimaRevisaoAgenda = googleCalendar.revision();
    if (avisoAgenda.length() && !eventoAgendaEmCurso) {
        avisoAgendaAtual = avisoAgenda;
        mensagemAtual = avisoAgendaAtual.c_str();
        falaVisivel = true;
        sumirFalaEm = millis() + 10000UL;
        proximaFalaEm = sumirFalaEm + 1000UL;
    }
    static bool wifiConectadoAnterior = false;
    const bool wifiMudou = wifiConectado != wifiConectadoAnterior;
    wifiConectadoAnterior = wifiConectado;
    if ((climaAtualizado || wifiMudou || avisoAgenda.length() || agendaMudou ||
         listaAgendaMudou) &&
        stateMachine.getEstado() == TELA_PRINCIPAL) {
        renderizarTela();
    }

    if (M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()) {
        const Keyboard_Class::KeysState teclas = M5Cardputer.Keyboard.keysState();
        const EstadoTela tela = stateMachine.getEstado();
        // Use as teclas que carregam os simbolos da camada Fn como atalhos
        // diretos na camada normal do teclado Cardputer.
        const bool keyEscape = M5Cardputer.Keyboard.isKeyPressed('`');
        const bool keyUp = M5Cardputer.Keyboard.isKeyPressed(';');
        const bool keyLeft = M5Cardputer.Keyboard.isKeyPressed(',');
        const bool keyDown = M5Cardputer.Keyboard.isKeyPressed('.');
        const bool keyRight = M5Cardputer.Keyboard.isKeyPressed('/');
        const bool keyP = M5Cardputer.Keyboard.isKeyPressed('p') ||
                          M5Cardputer.Keyboard.isKeyPressed('P');
        const bool keyR = M5Cardputer.Keyboard.isKeyPressed('r') ||
                          M5Cardputer.Keyboard.isKeyPressed('R');
        bool redesenhar = false;

        if (tela == TELA_POMODORO &&
            !(KeyboardControls::escape(teclas, 0) || keyEscape)) {
            if (teclas.enter || keyP || keyR ||
                KeyboardControls::character(teclas, 'p') ||
                KeyboardControls::character(teclas, 'r')) {
                NativeApps::pomodoroKey(
                    teclas.enter ? "ENTER" :
                    (keyP || KeyboardControls::character(teclas, 'p'))
                        ? "CHAR:p" : "CHAR:r",
                    millis());
            }
        } else if (tela == TELA_ORACULO && teclas.enter) {
            NativeApps::nextOracle();
        } else if (tela == TELA_CONFIGURACOES && wifiSettings.editing()) {
            wifiSettings.handle(teclas, brilhoTela, keyUp, keyDown, keyLeft, keyRight);
            redesenhar = true;
        } else if (KeyboardControls::escape(teclas, 0) || keyEscape) {
            if (tela != TELA_PRINCIPAL) {
                stateMachine.voltar();
                redesenhar = true;
            }
        } else if (tela == TELA_EVENTOS) {
            const uint8_t count = googleCalendar.eventCount();
            if (keyR || KeyboardControls::character(teclas, 'r')) {
                googleCalendar.requestRefresh();
                redesenhar = true;
            } else if ((KeyboardControls::up(teclas, 0) || keyUp) && indiceEventoVisivel > 0) {
                --indiceEventoVisivel;
                redesenhar = true;
            } else if ((KeyboardControls::down(teclas, 0) || keyDown) &&
                       indiceEventoVisivel + 5 < count) {
                ++indiceEventoVisivel;
                redesenhar = true;
            }
        } else if (tela != TELA_STATUS && tela != TELA_CONFIGURACOES &&
            tela != TELA_AGENDA &&
            (teclas.tab || (tela != TELA_MENU &&
                            KeyboardControls::character(teclas, 's')))) {
            stateMachine.abrirStatus();
            redesenhar = true;
        } else if (tela == TELA_PRINCIPAL && teclas.enter) {
            stateMachine.abrirMenu();
            redesenhar = true;
        } else if (tela == TELA_MENU) {
            if (KeyboardControls::up(teclas, 0) || keyUp) {
                stateMachine.opcaoAnteriorMenu();
                redesenhar = true;
            } else if (KeyboardControls::down(teclas, 0) || keyDown) {
                stateMachine.proximaOpcaoMenu();
                redesenhar = true;
            }
            if ((teclas.enter || KeyboardControls::right(teclas, 0)) &&
                stateMachine.entrarNaOpcaoMenu()) {
                switch (stateMachine.getEstado()) {
                    case TELA_POMODORO:
                        NativeApps::beginPomodoro(millis());
                        break;
                    case TELA_ORACULO:
                        NativeApps::beginOracle();
                        break;
                    case TELA_AFINADOR:
                        NativeApps::tunerBegin();
                        break;
                    default:
                        break;
                }
                redesenhar = true;
            }
        } else if (tela == TELA_STATUS) {
            // ESC é tratado no início do bloco para voltar ao contexto anterior.
        } else if (tela == TELA_CONFIGURACOES) {
            redesenhar = wifiSettings.handle(
                teclas, brilhoTela, keyUp, keyDown, keyLeft, keyRight);
        } else if (tela == TELA_AGENDA) {
            redesenhar = calendarSettings.handle(
                teclas, keyUp, keyDown, keyLeft, keyRight);
        }

        if (redesenhar) {
            renderizarTela();
        }
    }

    const uint32_t agora = millis();
    if (wifiSettings.update() &&
        stateMachine.getEstado() == TELA_CONFIGURACOES) {
        renderizarConfiguracoes();
    }
    static uint32_t ultimaAtualizacaoPomodoro = 0;
    static uint32_t ultimaAtualizacaoWifiTela = 0;
    static uint32_t ultimaAtualizacaoAgendaTela = 0;
    static uint32_t ultimaAtualizacaoEventosTela = 0;
    if (stateMachine.getEstado() == TELA_POMODORO &&
        agora - ultimaAtualizacaoPomodoro >= 1000UL) {
        ultimaAtualizacaoPomodoro = agora;
        NativeApps::drawPomodoro(agora);
    } else if (stateMachine.getEstado() == TELA_AFINADOR) {
        NativeApps::tunerUpdate(agora);
    } else if (stateMachine.getEstado() == TELA_AGENDA &&
               agora - ultimaAtualizacaoAgendaTela >= 1000UL) {
        ultimaAtualizacaoAgendaTela = agora;
        renderizarAgenda();
    } else if (stateMachine.getEstado() == TELA_EVENTOS &&
               agora - ultimaAtualizacaoEventosTela >= 1000UL) {
        ultimaAtualizacaoEventosTela = agora;
        renderizarEventosHoje();
    } else if (stateMachine.getEstado() == TELA_CONFIGURACOES &&
               !wifiSettings.editing() && agora - ultimaAtualizacaoWifiTela >= 1000UL) {
        ultimaAtualizacaoWifiTela = agora;
        renderizarConfiguracoes();
    }

    delay(5);
}
