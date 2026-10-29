#include <Arduino.h>
#include <M5Cardputer.h>
#include <Preferences.h>
#include <esp_attr.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <time.h>
#include "KeyboardControls.h"
#include "personality/Bitmaps.h"
#include "personality/BatteryAge.h"
#include "personality/BuddyProgress.h"
#include "personality/FaceIdlePolicy.h"
#include "personality/ArpeggioPlayer.h"
#include "BleKeyboard.h"
#include "BleKeyboard.h"
#include "personality/FaceSelector.h"
#include "personality/PhraseSelector.h"
#include "routines/AmbientNoiseRoutine.h"
#include "routines/RoutineManager.h"
#include "StateMachine.h"
#include "apps/NativeApps.h"
#include "WifiSettings.h"
#include "SystemSettings.h"
#include "WeatherSettings.h"
#include "BootTrace.h"
#include "CalendarConfig.h"
#include "DeviceCredentials.h"
#include "CalendarSettings.h"
#include "GitHubSettings.h"
#include "GitHubActivity.h"
#include "UsbMassStorage.h"
#include "WeatherDisplay.h"
#include "GoogleCalendar.h"

static_assert(sizeof(epd_bitmap_madbit_ironia_1) ==
                  MADBIT_FACE_WIDTH * MADBIT_FACE_HEIGHT / 8,
              "Cada face deve ser um bitmap XBM de 96x64 pixels");
StateMachine stateMachine;
FaceSelector seletorFaces;
PhraseSelector seletorFrases;
RoutineManager gerenciadorRotinas;
WifiSettings wifiSettings;
SystemSettings systemSettings;
WeatherSettings weatherSettings;
CalendarSettings calendarSettings;
DeviceCredentials deviceCredentials;
GitHubSettings githubSettings;
GitHubActivity githubActivity;
WeatherDisplay weatherDisplay;
GoogleCalendar googleCalendar;
String mensagemEventoAgenda;
String tituloEventoAgendaAtual;
String eventoGitHubRecente;
bool eventoAgendaEmCurso = false;
bool tituloAgendaVisivel = false;
uint32_t proximaAlternanciaAgenda = 0;
uint8_t indiceEventoVisivel = 0;
AmbientNoiseRoutine rotinaBarulhoAmbiente;
ArpeggioPlayer arpejador;
BleKeyboard bleKeyboard;
bool bleKeyboardStartFailed = false;
bool microfoneAtivoAntesDoArpejo = false;
bool audioBloqueadoAposReset = false;
bool somInicialTocado = false;
const uint32_t AUDIO_TRACE_MAGIC = 0x41554432UL;
RTC_NOINIT_ATTR uint32_t audioTraceMagic;
RTC_NOINIT_ATTR bool audioInterrompidoPorReset;
const uint32_t BOOT_TRACE_MAGIC = 0x4D423333UL;
RTC_NOINIT_ATTR uint32_t bootTraceMagic;
RTC_NOINIT_ATTR uint32_t bootTraceCount;
RTC_NOINIT_ATTR BootTraceStage bootTraceStage;
RTC_NOINIT_ATTR uint8_t bootTraceWifiStatus;
RTC_NOINIT_ATTR uint32_t bootTraceFreeHeapBytes;
RTC_NOINIT_ATTR uint32_t bootTraceLargestHeapBlockBytes;
RTC_NOINIT_ATTR uint32_t githubOwnCursorRtcMagic;
RTC_NOINIT_ATTR uint8_t githubOwnBaselineRtc;
RTC_NOINIT_ATTR char githubOwnEventCursorRtc[64];
uint32_t bootCountThisRun = 0;
BootTraceStage previousBootStage = BOOT_TRACE_NONE;
uint8_t previousBootWifiStatus = 0xFF;
uint32_t previousBootFreeHeapBytes = 0;
uint32_t previousBootLargestHeapBlockBytes = 0;
esp_reset_reason_t currentResetReason = ESP_RST_UNKNOWN;
bool bateriaBaixaNotificada = false;
uint32_t audioCooldownAte = 0;
uint32_t somInicialAgendadoPara = 0;
uint32_t ultimoArpejoDeRuido = 0;
BatteryAgeStage idadeBateriaAtual = BATTERY_AGE_UNKNOWN;
FaceReaction reacaoAtual = FACE_IRONIA;
uint8_t variacaoAtual = 0;
uint8_t categoriaConfiguracoesSelecionada = 0;
UsbMassStorage usbMassStorage;
bool usbStorageReady = false;
uint8_t categoriaAppsSelecionada = 0;
uint32_t revisaoTokenGitHubVista = 0;
String avisoBuddyTitulo;
String avisoBuddyDetalhe;
uint16_t avisoBuddyCor = CYAN;
uint32_t avisoBuddyAte = 0;
uint32_t duracaoAvisoBuddy = 3500UL;
bool avisoBuddyPendente = false;
bool progressoBuddySujo = false;
uint32_t ultimaGravacaoProgressoBuddy = 0;
bool somProgressoPendente = false;
BuddyArpeggio somProgressoEmFila = ARPEGGIO_XP;
bool somAgendaPendente = false;
bool somClimaPendente = false;
bool somWifiPendente = false;
BuddyArpeggio somWifiEmFila = ARPEGGIO_WIFI_UP;
uint32_t ultimoAvisoClimaEm[PHRASE_GROUP_COUNT] = {};
bool avisoClimaJaMostrado[PHRASE_GROUP_COUNT] = {};
const char* mensagemAtual = "Motor ligado. Juizo opcional.";
bool bateriaInicializada = false;
uint32_t ultimaLeituraBateria = 0;
uint32_t ultimaReacaoIdle = 0;
uint32_t ultimaInteracaoUsuario = 0;
uint32_t reacaoVoltaParaPadraoEm = 0;
uint32_t ultimaFalaAmbiente = 0;
PhraseGroup grupoFrasesAtual = PHRASES_IRONY;
uint32_t proximaFalaEm = 0;
uint32_t sumirFalaEm = 0;
bool falaVisivel = false;
bool carinhoAtivo = false;
bool carinhoForte = false;
uint32_t carinhoPressionadoEm = 0;
uint32_t carinhoAte = 0;
PhraseGroup grupoAntesCarinho = PHRASES_IRONY;
Preferences memoriaBuddy;
BuddyProgress progressoBuddy;
uint8_t paginaStatusSelecionada = 0;
uint8_t indiceConquistaVisivel = 0;
const uint8_t STATUS_CONQUISTAS_VISIVEIS = 5;
const char* const CHAVES_ACOES_XP[BUDDY_ACTION_COUNT] = {
    "xp_affection", "xp_pomodoro", "xp_task", "xp_tuner", "xp_github"
};
uint32_t pomodorosSalvos = 0;
uint32_t afinacoesConfirmadasVistas = 0;
uint16_t diasAgendaSalvos = 0;
int32_t ultimoDiaAgendaSalvo = -1;
int32_t ultimoDiaParte = -1;
int8_t ultimoPeriodoDoDia = -1;
uint32_t ultimaTentativaNtp = 0;
String mensagemLembreteAgenda;
String ultimoEventoLembrado;
bool internetDisponibilidadeConhecida = false;
bool internetEstaDisponivel = false;
uint8_t falhasInternetConsecutivas = 0;
bool wifiEstadoMonitorInicializado = false;
bool wifiConectadoCandidato = false;
bool wifiConectadoEstavel = false;
bool wifiPrimeiraConexaoObservada = false;
uint32_t wifiCandidatoDesde = 0;
uint32_t ultimoCheckClimaProcessado = 0;
uint32_t ultimoCheckAgendaProcessado = 0;
bool reacaoAppPendente = false;
PhraseGroup grupoReacaoAppPendente = PHRASES_INTERACTION;
bool carinhoEmCurso = false;
uint8_t indiceComboRiff = 0;
uint32_t ultimaTeclaComboRiff = 0;

const uint32_t DURACAO_REACAO_EVENTO_MS = 5000UL;
const uint32_t DURACAO_FALA_MS = 5000UL;
const int HOME_BUDDY_X = 48;
const int HOME_BUDDY_Y = 4;
int64_t minutoRelogioInicioExibido = -2;
bool relogioInicioSincronizado = false;

const char* nomeEtapaBoot(BootTraceStage stage) {
    switch (stage) {
        case BOOT_TRACE_SERIAL: return "Serial";
        case BOOT_TRACE_M5: return "M5.begin";
        case BOOT_TRACE_WIFI_INIT: return "WiFi.begin";
        case BOOT_TRACE_SETTINGS: return "configuracoes";
        case BOOT_TRACE_MIC: return "microfone";
        case BOOT_TRACE_DISPLAY: return "tela inicial";
        case BOOT_TRACE_READY: return "setup concluido";
        case BOOT_TRACE_LOOP: return "loop";
        case BOOT_TRACE_WIFI_WAIT: return "Wi-Fi aguardando";
        case BOOT_TRACE_WIFI_CONNECTED: return "Wi-Fi conectado";
        case BOOT_TRACE_WEATHER: return "consulta clima";
        case BOOT_TRACE_CALENDAR: return "consulta agenda";
        case BOOT_TRACE_GITHUB: return "consulta GitHub";
        case BOOT_TRACE_AUDIO: return "som/notificacao";
        case BOOT_TRACE_GITHUB_OWN_EVENTS: return "GitHub: eventos proprios";
        case BOOT_TRACE_GITHUB_RECEIVED_EVENTS: return "GitHub: eventos recebidos";
        case BOOT_TRACE_GITHUB_REPOSITORIES: return "GitHub: lista repositorios";
        case BOOT_TRACE_GITHUB_WORKFLOWS: return "GitHub: Actions";
        case BOOT_TRACE_GITHUB_PULL_REQUESTS: return "GitHub: pull requests";
        case BOOT_TRACE_GITHUB_FINISH: return "GitHub: finalizar sync";
        case BOOT_TRACE_GITHUB_RESULT: return "GitHub: processar resultado";
        case BOOT_TRACE_GITHUB_OWN_EVENTS_HTTP:
            return "GH proprios: HTTPS";
        case BOOT_TRACE_GITHUB_OWN_EVENTS_JSON:
            return "GH proprios: analisar JSON";
        case BOOT_TRACE_GITHUB_OWN_EVENTS_PROCESS:
            return "GH proprios: processar eventos";
        case BOOT_TRACE_GITHUB_OWN_EVENTS_ALLOC:
            return "GH proprios: memoria JSON";
        case BOOT_TRACE_GITHUB_OWN_EVENTS_FILTER:
            return "GH proprios: filtro JSON";
        case BOOT_TRACE_GITHUB_OWN_EVENTS_CURSOR:
            return "GH proprios: ler cursor";
        case BOOT_TRACE_GITHUB_OWN_EVENTS_SCAN:
            return "GH proprios: varrer eventos";
        case BOOT_TRACE_GITHUB_OWN_EVENTS_STORE_ID:
            return "GH proprios: salvar cursor RTC";
        case BOOT_TRACE_GITHUB_OWN_EVENTS_STORE_BASELINE:
            return "GH proprios: salvar inicio";
        case BOOT_TRACE_GITHUB_OWN_EVENTS_TLS:
            return "GH proprios: preparar TLS";
        case BOOT_TRACE_GITHUB_OWN_EVENTS_HTTP_BEGIN:
            return "GH proprios: iniciar HTTP";
        case BOOT_TRACE_GITHUB_OWN_EVENTS_TLS_GET:
            return "GH proprios: GET HTTPS";
        case BOOT_TRACE_GITHUB_OWN_EVENTS_HTTP_END:
            return "GH proprios: encerrar HTTP";
        default: return "desconhecida";
    }
}

const char* nomeMotivoReset(esp_reset_reason_t reason) {
    switch (reason) {
        case ESP_RST_POWERON: return "energia ligada";
        case ESP_RST_EXT: return "pino externo";
        case ESP_RST_SW: return "software";
        case ESP_RST_PANIC: return "PANIC";
        case ESP_RST_INT_WDT: return "watchdog interrupcao";
        case ESP_RST_TASK_WDT: return "watchdog tarefa";
        case ESP_RST_WDT: return "watchdog";
        case ESP_RST_DEEPSLEEP: return "deep sleep";
        case ESP_RST_BROWNOUT: return "BROWNOUT";
        case ESP_RST_SDIO: return "SDIO";
        default: return "desconhecido";
    }
}

const char* nomeStatusWifi(uint8_t status) {
    switch (status) {
        case WL_CONNECTED: return "conectado";
        case WL_IDLE_STATUS: return "conectando";
        case WL_NO_SSID_AVAIL: return "SSID ausente";
        case WL_CONNECT_FAILED: return "falha de conexao";
        case WL_CONNECTION_LOST: return "conexao perdida";
        case WL_DISCONNECTED: return "desconectado";
        default: return "indisponivel";
    }
}

void registrarEtapaBoot(BootTraceStage stage) {
    bootTraceStage = stage;
    Serial.printf("[BOOT] etapa=%s (%u) t=%lu ms\n",
                  nomeEtapaBoot(stage), static_cast<unsigned int>(stage),
                  static_cast<unsigned long>(millis()));
}

void renderizarTela();

void mostrarAvisoBuddy(const String& titulo, const String& detalhe,
                       uint16_t cor, uint32_t duracao = 3500UL) {
    avisoBuddyTitulo = titulo;
    avisoBuddyDetalhe = detalhe;
    avisoBuddyCor = cor;
    duracaoAvisoBuddy = duracao;
    if (stateMachine.getEstado() == TELA_PRINCIPAL) {
        avisoBuddyPendente = false;
        avisoBuddyAte = millis() + duracaoAvisoBuddy;
        renderizarTela();
    } else {
        avisoBuddyPendente = true;
        avisoBuddyAte = 0;
    }
}

bool solicitarArpejo(BuddyArpeggio som, uint32_t agora) {
    (void)agora;
    if (stateMachine.getEstado() == TELA_AFINADOR ||
        audioBloqueadoAposReset) {
        return false;
    }
    bootTraceStage = BOOT_TRACE_AUDIO;
    // RTC RAM sobrevive a reset por software sem gravar flash a cada aviso.
    // Se a execução reiniciar no meio do I2S, o próximo boot omite o riff.
    audioInterrompidoPorReset = true;
    microfoneAtivoAntesDoArpejo = rotinaBarulhoAmbiente.pauseForPlayback();
    const bool tocou = arpejador.play(
        som, systemSettings.notificationVolume());
    audioInterrompidoPorReset = false;
    delay(40);
    rotinaBarulhoAmbiente.resumeAfterPlayback(microfoneAtivoAntesDoArpejo);
    microfoneAtivoAntesDoArpejo = false;
    return tocou;
}

void solicitarSomNotificacao(BuddyArpeggio som, bool& pendente,
                             uint32_t agora) {
    if (!solicitarArpejo(som, agora)) pendente = true;
}

void persistirProgressoBuddy() {
    memoriaBuddy.putUChar("buddy_level", progressoBuddy.level());
    memoriaBuddy.putUShort("buddy_xp", progressoBuddy.xp());
    memoriaBuddy.putUInt("buddy_xp_all", progressoBuddy.totalXp());
    for (uint8_t i = 0; i < BUDDY_ACTION_COUNT; ++i) {
        memoriaBuddy.putUInt(CHAVES_ACOES_XP[i],
            progressoBuddy.actionCount(static_cast<BuddyAction>(i)));
    }
    memoriaBuddy.putUInt("buddy_ach_mask", progressoBuddy.achievementMask());
    memoriaBuddy.putBool("buddy_stats_v1", true);
    memoriaBuddy.putBool("buddy_stats_v2", true);
}

void concederXp(BuddyAction acao, uint32_t agora) {
    BuddyReward recompensa;
    if (!progressoBuddy.award(acao, agora, recompensa)) return;

    progressoBuddySujo = true;
    if (recompensa.achievementsUnlocked) {
        mostrarAvisoBuddy("MARCO!",
                          String("+") + recompensa.bonusXp + " XP", YELLOW);
    } else {
        mostrarAvisoBuddy(recompensa.leveledUp ? "+LV" : "+XP",
                          recompensa.leveledUp
                              ? String("LV ") + recompensa.level
                              : String("+") + recompensa.xpGained + " XP",
                          recompensa.leveledUp ? YELLOW : CYAN);
    }
    const BuddyArpeggio som = recompensa.leveledUp
        ? ARPEGGIO_LEVEL_UP : ARPEGGIO_XP;
    if (!solicitarArpejo(som, agora) &&
        stateMachine.getEstado() == TELA_AFINADOR) {
        somProgressoEmFila = som;
        somProgressoPendente = true;
    }
    if (recompensa.leveledUp) {
        persistirProgressoBuddy();
        progressoBuddySujo = false;
        ultimaGravacaoProgressoBuddy = agora;
    }
}

void concederXpEmLote(BuddyAction acao, uint8_t quantidade, uint32_t agora) {
    BuddyReward total = {};
    bool concedeu = false;
    for (uint8_t i = 0; i < quantidade; ++i) {
        BuddyReward recompensa;
        if (!progressoBuddy.award(acao, agora + i, recompensa)) continue;
        concedeu = true;
        total.xpGained += recompensa.xpGained;
        total.bonusXp += recompensa.bonusXp;
        total.level = recompensa.level;
        total.achievementsUnlocked += recompensa.achievementsUnlocked;
        total.unlockedAchievementMask |= recompensa.unlockedAchievementMask;
        total.leveledUp = total.leveledUp || recompensa.leveledUp;
    }
    if (!concedeu) return;

    progressoBuddySujo = true;
    mostrarAvisoBuddy(total.achievementsUnlocked ? "MARCO!" : "GITHUB",
                      String("+") + total.xpGained + " XP",
                      total.achievementsUnlocked ? YELLOW : CYAN);
    const BuddyArpeggio som = total.leveledUp
        ? ARPEGGIO_LEVEL_UP : ARPEGGIO_XP;
    if (!solicitarArpejo(som, agora) &&
        stateMachine.getEstado() == TELA_AFINADOR) {
        somProgressoEmFila = som;
        somProgressoPendente = true;
    }
    if (total.leveledUp) {
        persistirProgressoBuddy();
        progressoBuddySujo = false;
        ultimaGravacaoProgressoBuddy = agora;
    }
}

void atualizarAvisoEProgressoBuddy(uint32_t agora) {
    if (stateMachine.getEstado() == TELA_PRINCIPAL && avisoBuddyPendente) {
        avisoBuddyPendente = false;
        avisoBuddyAte = agora + duracaoAvisoBuddy;
        renderizarTela();
    } else if (avisoBuddyAte &&
               static_cast<int32_t>(agora - avisoBuddyAte) >= 0) {
        avisoBuddyAte = 0;
        avisoBuddyTitulo = "";
        avisoBuddyDetalhe = "";
        if (stateMachine.getEstado() == TELA_PRINCIPAL) renderizarTela();
    }

    if (progressoBuddySujo &&
        agora - ultimaGravacaoProgressoBuddy >= 30000UL) {
        persistirProgressoBuddy();
        progressoBuddySujo = false;
        ultimaGravacaoProgressoBuddy = agora;
    }

    if (stateMachine.getEstado() != TELA_AFINADOR && !audioBloqueadoAposReset) {
        if (somAgendaPendente) {
            somAgendaPendente = false;
            solicitarArpejo(ARPEGGIO_AGENDA, agora);
        } else if (somClimaPendente) {
            somClimaPendente = false;
            solicitarArpejo(ARPEGGIO_WEATHER_ALERT, agora);
        } else if (somWifiPendente) {
            somWifiPendente = false;
            solicitarArpejo(somWifiEmFila, agora);
        }
    }

    if (somProgressoPendente &&
        stateMachine.getEstado() != TELA_AFINADOR && !audioBloqueadoAposReset) {
        somProgressoPendente = false;
        solicitarArpejo(somProgressoEmFila, agora);
    }
}

bool avisarClima(PhraseGroup grupo, int temperatura) {
    const uint8_t indice = static_cast<uint8_t>(grupo);
    if (indice >= PHRASE_GROUP_COUNT) return false;
    const uint32_t agora = millis();
    if (avisoClimaJaMostrado[indice] &&
        agora - ultimoAvisoClimaEm[indice] < 45UL * 60UL * 1000UL) {
        return false;
    }
    avisoClimaJaMostrado[indice] = true;
    ultimoAvisoClimaEm[indice] = agora;

    const char* titulo = "CLIMA";
    uint16_t cor = CYAN;
    switch (grupo) {
        case PHRASES_WEATHER_COLD: titulo = "FRIO"; cor = CYAN; break;
        case PHRASES_WEATHER_HOT: titulo = "CALOR"; cor = RED; break;
        case PHRASES_WEATHER_SUN: titulo = "SOL"; cor = YELLOW; break;
        case PHRASES_WEATHER_CLOUD: titulo = "NUVEM"; cor = LIGHTGREY; break;
        case PHRASES_WEATHER_RAIN: titulo = "CHUVA"; cor = CYAN; break;
        case PHRASES_WEATHER_STORM: titulo = "RAIOS"; cor = YELLOW; break;
        default: break;
    }
    mostrarAvisoBuddy(titulo, String(temperatura) + "C", cor, 5000UL);
    if (grupo == PHRASES_WEATHER_STORM)
        solicitarSomNotificacao(ARPEGGIO_WEATHER_ALERT,
                                somClimaPendente, agora);
    return true;
}

void cancelarArpejoParaAfinador() {
    // A reprodução é síncrona e termina antes que o teclado seja processado.
}

const char* const opcoesMenu[] = {
    "Status e diagnostico",
    "Configuracoes",
    "Eventos de hoje",
    "Pomodoro Brutal",
    "Oraculo do Rock",
    "Afinador cromatico",
    "Monitor de ruido",
    "Diagnostico de rede",
    "Lista de tarefas",
    "Scanner BLE",
    "Teclado BLE"
};
static_assert(sizeof(opcoesMenu) / sizeof(opcoesMenu[0]) ==
                  StateMachine::NUM_OPCOES_MENU,
              "A lista do menu deve corresponder aos destinos do StateMachine");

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
    const FaceReaction faceOriginal = faceOriginalCorrespondente(reacao);
    return epd_bitmap_madbit_faces[faceOriginal][variacao];
}

void escolherFace(FaceReaction reacao) {
    reacaoAtual = reacao;
    reacaoVoltaParaPadraoEm = reacao == FACE_IRONIA
        ? 0 : millis() + DURACAO_REACAO_EVENTO_MS;
    const int anterior = seletorFaces.ultimo(reacao);
    const long limite = anterior < 0 ? MADBIT_FACE_VARIANTS
                                     : MADBIT_FACE_VARIANTS - 1;
    variacaoAtual = seletorFaces.sortear(
        reacao, static_cast<uint32_t>(random(limite)), MADBIT_FACE_VARIANTS);
}

void mostrarFalaTexto(const char* texto) {
    mensagemAtual = texto;
    const uint32_t agora = millis();
    falaVisivel = true;
    sumirFalaEm = agora + DURACAO_FALA_MS;
    proximaFalaEm = agora + static_cast<uint32_t>(random(45000, 120001));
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
    const String titulo = googleCalendar.activeEventMessage();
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
        escolherFace(FACE_CURIOSO);
        grupoFrasesAtual = PHRASES_AGENDA;
        if (stateMachine.getEstado() != TELA_PRINCIPAL) {
            reacaoAppPendente = true;
            grupoReacaoAppPendente = PHRASES_AGENDA;
        }
        mensagemEventoAgenda = titulo;
        tituloAgendaVisivel = true;
        mensagemAtual = mensagemEventoAgenda.c_str();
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
        mensagemEventoAgenda = titulo;
        mensagemAtual = mensagemEventoAgenda.c_str();
    }
    falaVisivel = true;
    proximaAlternanciaAgenda = agora + 7000UL;
    return true;
}

void escolherReacao(FaceReaction reacao, PhraseGroup grupoFrases) {
    escolherFace(reacao);
    if (grupoFrases == PHRASES_TIME) {
        const time_t agora = time(nullptr);
        struct tm local;
        if (agora >= 1700000000 && localtime_r(&agora, &local)) {
            const uint8_t periodo = local.tm_hour >= 5 && local.tm_hour < 12 ? 0 :
                                    local.tm_hour < 18 && local.tm_hour >= 12 ? 1 : 2;
            mensagemAtual = seletorFrases.chooseTime(
                periodo, static_cast<uint32_t>(random(0, 1000000)));
            grupoFrasesAtual = PHRASES_TIME;
            falaVisivel = true;
            sumirFalaEm = millis() + DURACAO_FALA_MS;
            proximaFalaEm = millis() + static_cast<uint32_t>(random(45000, 120001));
            return;
        }
    }
    mostrarFala(grupoFrases);
}

void registrarReacaoApp(FaceReaction reacao, PhraseGroup grupoFrases) {
    escolherFace(reacao);
    grupoFrasesAtual = grupoFrases;
    grupoReacaoAppPendente = grupoFrases;
    reacaoAppPendente = true;
}

void atualizarProgressoPomodoro() {
    NativeApps::updatePomodoro(millis());
    const uint32_t concluidos =
        NativeApps::pomodoro.completedFocusSessions;
    if (concluidos == pomodorosSalvos) return;

    pomodorosSalvos = concluidos;
    memoriaBuddy.putUInt("pomodoros", pomodorosSalvos);
    concederXp(BUDDY_ACTION_POMODORO, millis());
    if (stateMachine.getEstado() == TELA_PRINCIPAL) {
        escolherReacao(FACE_MUSICA, PHRASES_POMODORO);
        renderizarTela();
    } else {
        registrarReacaoApp(FACE_MUSICA, PHRASES_POMODORO);
    }
}

void atualizarProgressoAfinador() {
    if (NativeApps::tunerSuccessCount == afinacoesConfirmadasVistas) return;
    afinacoesConfirmadasVistas = NativeApps::tunerSuccessCount;
    concederXp(BUDDY_ACTION_TUNER, millis());
    if (stateMachine.getEstado() == TELA_PRINCIPAL) {
        escolherReacao(FACE_MUSICA, PHRASES_MUSIC);
        renderizarTela();
    } else {
        registrarReacaoApp(FACE_MUSICA, PHRASES_MUSIC);
    }
}

bool detectarComboRiff(const Keyboard_Class::KeysState& teclas,
                       uint32_t agora) {
    static const char combo[] = "riff";
    if (agora - ultimaTeclaComboRiff > 1800UL) indiceComboRiff = 0;
    ultimaTeclaComboRiff = agora;

    for (char tecla : teclas.word) {
        if (tecla >= 'A' && tecla <= 'Z') tecla += 'a' - 'A';
        if (tecla == combo[indiceComboRiff]) {
            ++indiceComboRiff;
            if (indiceComboRiff == sizeof(combo) - 1) {
                indiceComboRiff = 0;
                return true;
            }
        } else {
            indiceComboRiff = tecla == combo[0] ? 1 : 0;
        }
    }
    return false;
}

void processarCarinho(uint32_t agora) {
    if (stateMachine.getEstado() != TELA_PRINCIPAL) {
        if (carinhoEmCurso && M5Cardputer.BtnA.isReleased()) {
            carinhoEmCurso = false;
            carinhoAte = agora + 2500UL;
        }
        if (carinhoAtivo && !carinhoEmCurso &&
            static_cast<int32_t>(agora - carinhoAte) >= 0) {
            carinhoAtivo = false;
            carinhoForte = false;
            grupoFrasesAtual = grupoAntesCarinho;
        }
        return;
    }

    if (M5Cardputer.BtnA.wasPressed()) {
        carinhoAtivo = true;
        carinhoForte = false;
        carinhoEmCurso = true;
        carinhoPressionadoEm = agora;
        ultimaInteracaoUsuario = agora;
        concederXp(BUDDY_ACTION_AFFECTION, agora);
        carinhoAte = agora + 4000UL;
        grupoAntesCarinho = grupoFrasesAtual;
        mostrarFala(PHRASES_AFFECTION);
        renderizarTela();
    }

    if (M5Cardputer.BtnA.wasDoubleClicked()) {
        if (!carinhoAtivo) grupoAntesCarinho = grupoFrasesAtual;
        carinhoAtivo = true;
        carinhoForte = true;
        carinhoEmCurso = false;
        carinhoAte = agora + 4000UL;
        ultimaInteracaoUsuario = agora;
        concederXp(BUDDY_ACTION_AFFECTION, agora);
        mostrarFala(PHRASES_AFFECTION);
        renderizarTela();
    }

    if (carinhoEmCurso && carinhoAtivo && !carinhoForte &&
        M5Cardputer.BtnA.isHolding() &&
        agora - carinhoPressionadoEm >= 700UL) {
        carinhoForte = true;
        carinhoAte = agora + 4000UL;
        mostrarFala(PHRASES_AFFECTION);
        renderizarTela();
    }

    if (M5Cardputer.BtnA.wasReleased() && carinhoEmCurso) {
        carinhoEmCurso = false;
        carinhoAte = agora + 2500UL;
    }

    if (carinhoAtivo && !carinhoEmCurso &&
        static_cast<int32_t>(agora - carinhoAte) >= 0) {
        carinhoAtivo = false;
        carinhoForte = false;
        grupoFrasesAtual = grupoAntesCarinho;
        renderizarTela();
    }
}

void atualizarRotinaHorario(bool conectado, uint32_t agoraMs) {
    const time_t agora = time(nullptr);
    if (agora < 1700000000) {
        if (conectado && agoraMs - ultimaTentativaNtp >= 30000UL) {
            configTzTime("BRT3", "pool.ntp.org", "time.google.com");
            ultimaTentativaNtp = agoraMs;
        }
        return;
    }

    struct tm local;
    if (!localtime_r(&agora, &local)) return;
    const int32_t dia = (local.tm_year + 1900) * 366 + local.tm_yday;
    const int8_t periodo = local.tm_hour >= 5 && local.tm_hour < 12 ? 0 :
                           local.tm_hour < 18 && local.tm_hour >= 12 ? 1 : 2;
    if (dia == ultimoDiaParte && periodo == ultimoPeriodoDoDia) return;

    ultimoDiaParte = dia;
    ultimoPeriodoDoDia = periodo;
    memoriaBuddy.putInt("time_day", dia);
    memoriaBuddy.putInt("time_part", periodo);
    escolherFace(FACE_CURIOSO);
    grupoFrasesAtual = PHRASES_TIME;
    if (stateMachine.getEstado() == TELA_PRINCIPAL) {
        mensagemAtual = seletorFrases.chooseTime(
            static_cast<uint8_t>(periodo),
            static_cast<uint32_t>(random(0, 1000000)));
        falaVisivel = true;
        sumirFalaEm = agoraMs + DURACAO_FALA_MS;
        proximaFalaEm = agoraMs + static_cast<uint32_t>(random(45000, 120001));
        renderizarTela();
    } else {
        reacaoAppPendente = true;
        grupoReacaoAppPendente = PHRASES_TIME;
    }
}

void avisarProximoEvento(uint32_t agoraMs) {
    if (!calendarSettings.enabled()) return;
    const GoogleCalendar::Event* evento = googleCalendar.nextEventWithin(30);
    if (!evento) return;
    const int64_t agoraEpochMs = static_cast<int64_t>(time(nullptr)) * 1000LL;
    const int64_t faltamMs = evento->start - agoraEpochMs;
    const uint8_t marcoMinutos = faltamMs <= 10LL * 60000LL ? 10 : 30;
    const String marcoTexto = String(static_cast<unsigned int>(marcoMinutos));
    const String chave = String(static_cast<uint32_t>(evento->start / 1000LL)) +
                         ":" + evento->title + ":" + marcoTexto;
    if (chave == ultimoEventoLembrado) return;

    ultimoEventoLembrado = chave;
    solicitarSomNotificacao(ARPEGGIO_AGENDA, somAgendaPendente, agoraMs);
    mensagemLembreteAgenda = String("Em ate ") + marcoTexto + " min: " +
                             evento->title;
    mostrarAvisoBuddy("AGENDA", marcoTexto + " MIN", YELLOW, 5000UL);
    mensagemAtual = mensagemLembreteAgenda.c_str();
    falaVisivel = true;
    sumirFalaEm = agoraMs + 8000UL;
    proximaFalaEm = sumirFalaEm + 1000UL;
    escolherFace(FACE_CURIOSO);
    grupoFrasesAtual = PHRASES_AGENDA;
    if (stateMachine.getEstado() == TELA_PRINCIPAL) {
        renderizarTela();
    } else {
        reacaoAppPendente = true;
        grupoReacaoAppPendente = PHRASES_AGENDA;
    }
}

void processarResultadoInternet(bool disponivel, uint32_t verificadoEm) {
    const uint32_t agora = millis();
    if (!verificadoEm || agora - verificadoEm > 10UL * 60UL * 1000UL) return;

    if (disponivel) {
        falhasInternetConsecutivas = 0;
        if (internetDisponibilidadeConhecida && !internetEstaDisponivel) {
            internetEstaDisponivel = true;
            mostrarAvisoBuddy("REDE", "ONLINE", GREEN);
            if (stateMachine.getEstado() == TELA_PRINCIPAL) {
                escolherReacao(FACE_CURIOSO, PHRASES_INTERNET_UP);
                renderizarTela();
            } else {
                registrarReacaoApp(FACE_CURIOSO, PHRASES_INTERNET_UP);
            }
        } else {
            internetEstaDisponivel = true;
            internetDisponibilidadeConhecida = true;
        }
        return;
    }

    if (falhasInternetConsecutivas < 2) ++falhasInternetConsecutivas;
    if (falhasInternetConsecutivas < 2 ||
        (internetDisponibilidadeConhecida && !internetEstaDisponivel)) {
        return;
    }

    internetEstaDisponivel = false;
    internetDisponibilidadeConhecida = true;
    mostrarAvisoBuddy("REDE", "OFFLINE", RED);
    if (stateMachine.getEstado() == TELA_PRINCIPAL) {
        escolherReacao(FACE_CONFUSO, PHRASES_INTERNET_DOWN);
        renderizarTela();
    } else {
        registrarReacaoApp(FACE_CURIOSO, PHRASES_INTERNET_DOWN);
    }
}

void atualizarEstadoInternet(bool wifiConectado) {
    if (!wifiConectado) {
        // A perda do Wi-Fi já tem reação própria; não a confunde com falha
        // da internet enquanto ainda não existe uma conexão local.
        internetDisponibilidadeConhecida = false;
        internetEstaDisponivel = false;
        falhasInternetConsecutivas = 0;
        return;
    }

    if (weatherDisplay.internetStatusKnown() &&
        weatherDisplay.internetCheckAt() != ultimoCheckClimaProcessado) {
        ultimoCheckClimaProcessado = weatherDisplay.internetCheckAt();
        processarResultadoInternet(weatherDisplay.internetReachable(),
                                   ultimoCheckClimaProcessado);
    }
    if (googleCalendar.internetStatusKnown() &&
        googleCalendar.internetCheckAt() != ultimoCheckAgendaProcessado) {
        ultimoCheckAgendaProcessado = googleCalendar.internetCheckAt();
        processarResultadoInternet(googleCalendar.internetReachable(),
                                   ultimoCheckAgendaProcessado);
    }
}

bool atualizarTransicaoWifi(bool conectado, uint32_t agora) {
    if (!wifiEstadoMonitorInicializado) {
        wifiEstadoMonitorInicializado = true;
        wifiConectadoCandidato = conectado;
        wifiCandidatoDesde = agora;
        return false;
    }
    if (conectado != wifiConectadoCandidato) {
        wifiConectadoCandidato = conectado;
        wifiCandidatoDesde = agora;
        return false;
    }
    if (conectado == wifiConectadoEstavel ||
        agora - wifiCandidatoDesde < 5000UL) {
        return false;
    }
    wifiConectadoEstavel = conectado;
    return true;
}

PhraseGroup selecionarGrupoClimatico() {
    const int temperatura = weatherDisplay.temperature();
    if (temperatura <= 12) return PHRASES_WEATHER_COLD;
    if (temperatura >= 30) return PHRASES_WEATHER_HOT;

    switch (weatherDisplay.icon()) {
        case WEATHER_ICON_SUN:
        case WEATHER_ICON_MOON:
            return PHRASES_WEATHER_SUN;
        case WEATHER_ICON_PARTLY_CLOUDY:
        case WEATHER_ICON_CLOUD:
        case WEATHER_ICON_FOG:
            return PHRASES_WEATHER_CLOUD;
        case WEATHER_ICON_RAIN:
        case WEATHER_ICON_SNOW:
            return PHRASES_WEATHER_RAIN;
        case WEATHER_ICON_THUNDER:
            return PHRASES_WEATHER_STORM;
        default:
            return PHRASES_WEATHER;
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

void desenharCoracao(int x, int y, uint16_t color) {
    M5Cardputer.Display.fillCircle(x + 4, y + 4, 4, color);
    M5Cardputer.Display.fillCircle(x + 10, y + 4, 4, color);
    M5Cardputer.Display.fillTriangle(x, y + 5, x + 14, y + 5,
                                     x + 7, y + 14, color);
}

void desenharRostoCarinho() {
    desenharCoracao(HOME_BUDDY_X + 35, HOME_BUDDY_Y + 44, RED);
    desenharCoracao(HOME_BUDDY_X + 94, HOME_BUDDY_Y + 44, RED);
    if (carinhoForte) {
        M5Cardputer.Display.drawFastVLine(HOME_BUDDY_X + 26,
                                          HOME_BUDDY_Y + 45, 8, YELLOW);
        M5Cardputer.Display.drawFastVLine(HOME_BUDDY_X + 122,
                                          HOME_BUDDY_Y + 45, 8, YELLOW);
    }
}

void desenharAvisoBuddy() {
    if (!avisoBuddyAte ||
        static_cast<int32_t>(millis() - avisoBuddyAte) >= 0 ||
        !avisoBuddyTitulo.length()) {
        return;
    }
    M5Cardputer.Display.drawRoundRect(192, 68, 46, 31, 3, avisoBuddyCor);
    M5Cardputer.Display.setTextColor(avisoBuddyCor, BLACK);
    M5Cardputer.Display.drawCenterString(avisoBuddyTitulo, 215, 72);
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    M5Cardputer.Display.drawCenterString(avisoBuddyDetalhe, 215, 85);
}

void desenharProgressoBuddy() {
    char nivel[8];
    snprintf(nivel, sizeof(nivel), "LV %u", progressoBuddy.level());
    M5Cardputer.Display.setTextColor(YELLOW, BLACK);
    M5Cardputer.Display.drawCenterString(nivel, 216, 46);
    M5Cardputer.Display.drawRect(198, 60, 36, 5, DARKGREY);
    const uint16_t total = progressoBuddy.xpRequiredForNextLevel();
    if (total) {
        const int preenchido =
            static_cast<int>(progressoBuddy.xp()) * 34 / total;
        M5Cardputer.Display.fillRect(199, 61, preenchido, 3, CYAN);
    }
}

void desenharRelogioInicio() {
    M5Cardputer.Display.fillRect(0, 31, 47, 37, BLACK);

    const time_t agora = time(nullptr);
    struct tm local;
    if (agora >= 1700000000 && localtime_r(&agora, &local)) {
        relogioInicioSincronizado = true;
    }
    if (!relogioInicioSincronizado || agora < 1700000000 ||
        !localtime_r(&agora, &local)) {
        minutoRelogioInicioExibido = -1;
        return;
    }

    static const char* const dias[] = {
        "DOM", "SEG", "TER", "QUA", "QUI", "SEX", "SAB"
    };
    char hora[6];
    char dia[8];
    snprintf(hora, sizeof(hora), "%02d:%02d", local.tm_hour, local.tm_min);
    snprintf(dia, sizeof(dia), "%s %02d", dias[local.tm_wday], local.tm_mday);
    minutoRelogioInicioExibido = static_cast<int64_t>(agora) / 60;

    M5Cardputer.Display.setTextSize(1.2f);
    M5Cardputer.Display.setTextColor(YELLOW, BLACK);
    M5Cardputer.Display.drawCenterString(hora, 23, 40);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    M5Cardputer.Display.drawCenterString(dia, 23, 53);
}

void atualizarRelogioInicio() {
    if (stateMachine.getEstado() != TELA_PRINCIPAL) return;
    const time_t agora = time(nullptr);
    const int64_t minuto = agora >= 1700000000
                               ? static_cast<int64_t>(agora) / 60
                               : -1;
    if (minuto != minutoRelogioInicioExibido) desenharRelogioInicio();
}

void desenharIndicadorFoco() {
    const uint16_t cor = systemSettings.buddyColor();
    const int x = 228;
    const int y = 13;
    M5Cardputer.Display.fillCircle(x, y, 9, cor);
    M5Cardputer.Display.drawCircle(x, y, 9, BLACK);
    M5Cardputer.Display.fillRect(x - 5, y - 1, 4, 2, BLACK);
    M5Cardputer.Display.fillRect(x + 1, y - 1, 4, 2, BLACK);
    M5Cardputer.Display.drawFastHLine(x - 2, y + 4, 5, BLACK);
}

void desenharIndicadorOrgulhoso() {
    const uint16_t cor = systemSettings.buddyColor();
    const int x = 228;
    const int y = 13;
    M5Cardputer.Display.fillCircle(x, y, 9, cor);
    M5Cardputer.Display.drawCircle(x, y, 9, BLACK);
    M5Cardputer.Display.drawLine(x - 6, y + 1, x - 3, y - 2, BLACK);
    M5Cardputer.Display.drawLine(x - 3, y - 2, x, y + 1, BLACK);
    M5Cardputer.Display.drawLine(x + 1, y + 1, x + 4, y - 2, BLACK);
    M5Cardputer.Display.drawLine(x + 4, y - 2, x + 7, y + 1, BLACK);
    M5Cardputer.Display.drawLine(x - 5, y + 4, x - 2, y + 6, BLACK);
    M5Cardputer.Display.drawLine(x - 2, y + 6, x + 3, y + 6, BLACK);
    M5Cardputer.Display.drawLine(x + 3, y + 6, x + 6, y + 4, BLACK);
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
    if (calendarSettings.enabled() && googleCalendar.hasRelevantEvents()) {
        desenharSino(220, 15);
    }
    desenharRelogioInicio();
    const FaceReaction reacaoVisual = carinhoAtivo
                                          ? FACE_MUSICA
                                          : reacaoAtual;
    const uint8_t variacaoVisual = carinhoAtivo
                                       ? (carinhoForte ? 1 : 0)
                                       : variacaoAtual;
    const uint8_t* rosto = bitmapDaReacao(reacaoVisual, variacaoVisual);
    desenharBitmapAmpliado(HOME_BUDDY_X, HOME_BUDDY_Y, rosto, systemSettings.buddyColor());
    if (carinhoAtivo) desenharRostoCarinho();
    desenharProgressoBuddy();
    desenharAvisoBuddy();
    desenharFraseInicio();
}

void renderizarMenu() {
    desenharMoldura("MENU PRINCIPAL");
    const int selecionadaAgora = stateMachine.getOpcaoSelecionada();
    const int inicio = selecionadaAgora >= 7 ? selecionadaAgora - 6 : 0;
    const int fim = min(inicio + 7,
                        static_cast<int>(StateMachine::NUM_OPCOES_MENU));
    for (int i = inicio; i < fim; ++i) {
        const int y = 26 + (i - inicio) * 12;
        const bool selecionada = i == selecionadaAgora;
        if (selecionada) {
            M5Cardputer.Display.drawRoundRect(10, y - 2, 220, 12, 3, YELLOW);
        }
        M5Cardputer.Display.setTextColor(selecionada ? YELLOW : WHITE, BLACK);
        M5Cardputer.Display.drawString(selecionada ? ">" : " ", 17, y);
        M5Cardputer.Display.drawString(opcoesMenu[i], 31, y);
    }
    M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
    M5Cardputer.Display.drawRightString(
        String(selecionadaAgora + 1) + "/" + String(StateMachine::NUM_OPCOES_MENU),
        226, 107);
    desenharRodape(";/.: mover  ENTER: abrir");
}

void desenharNavegacaoStatus() {
    M5Cardputer.Display.setTextColor(GREEN, BLACK);
    M5Cardputer.Display.drawCenterString(paginaStatusSelecionada == 2
        ? ";/. lista   ,/ telas   ESC voltar"
        : ", /: trocar tela   ESC: voltar", 120, 117);
    M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
    M5Cardputer.Display.drawRightString(
        String(paginaStatusSelecionada + 1) + "/4", 228, 9);
}

void renderizarStatusDiagnostico() {
    desenharMoldura("STATUS / DIAGNOSTICO");
    M5Cardputer.Display.setTextColor(WHITE, BLACK);

    const int bateria = M5Cardputer.Power.getBatteryLevel();
    char linha[48];
    if (bateria >= 0) {
        snprintf(linha, sizeof(linha), "Bateria: %d%%", bateria);
    } else {
        snprintf(linha, sizeof(linha), "Bateria: indisponivel");
    }
    M5Cardputer.Display.drawString(linha, 16, 28);

    const uint32_t uptimeSegundos = millis() / 1000UL;
    const uint32_t dias = uptimeSegundos / 86400UL;
    const uint32_t horas = (uptimeSegundos / 3600UL) % 24UL;
    const uint32_t minutos = (uptimeSegundos / 60UL) % 60UL;
    snprintf(linha, sizeof(linha), "Uptime: %lu d %02lu:%02lu",
             static_cast<unsigned long>(dias),
             static_cast<unsigned long>(horas),
             static_cast<unsigned long>(minutos));
    M5Cardputer.Display.drawString(linha, 16, 40);

    snprintf(linha, sizeof(linha), "Heap livre: %lu KB",
             static_cast<unsigned long>(ESP.getFreeHeap() / 1024UL));
    M5Cardputer.Display.drawString(linha, 16, 52);

    snprintf(linha, sizeof(linha), "CPU: %u MHz",
             static_cast<unsigned int>(ESP.getCpuFreqMHz()));
    M5Cardputer.Display.drawString(linha, 16, 64);
    if (WiFi.status() == WL_CONNECTED) {
        snprintf(linha, sizeof(linha), "Wi-Fi: %d dBm  %s",
                 WiFi.RSSI(), WiFi.localIP().toString().c_str());
    } else {
        snprintf(linha, sizeof(linha), "Wi-Fi: desconectado");
    }
    M5Cardputer.Display.drawString(linha, 16, 76);
    String internetStatus = !internetDisponibilidadeConhecida
        ? "Internet: aguardando" : internetEstaDisponivel
            ? "Internet: disponivel" : "Internet: sem resposta";
    M5Cardputer.Display.drawString(internetStatus, 16, 88);
    snprintf(linha, sizeof(linha), "Mic RMS: %u  Foco: %lu  Agenda: %u d",
             static_cast<unsigned int>(rotinaBarulhoAmbiente.rms()),
             static_cast<unsigned long>(pomodorosSalvos),
             static_cast<unsigned int>(diasAgendaSalvos));
    M5Cardputer.Display.drawString(linha, 16, 100);
    desenharNavegacaoStatus();
}

void renderizarStatusXp() {
    desenharMoldura("STATUS / XP");
    M5Cardputer.Display.setTextColor(YELLOW, BLACK);

    char linha[48];
    const uint16_t xpNecessario = progressoBuddy.xpRequiredForNextLevel();
    if (xpNecessario) {
        snprintf(linha, sizeof(linha), "Nivel %u   XP %u/%u",
                 static_cast<unsigned int>(progressoBuddy.level()),
                 static_cast<unsigned int>(progressoBuddy.xp()),
                 static_cast<unsigned int>(xpNecessario));
    } else {
        snprintf(linha, sizeof(linha), "Nivel %u   NIVEL MAXIMO",
                 static_cast<unsigned int>(progressoBuddy.level()));
    }
    M5Cardputer.Display.drawString(linha, 16, 29);

    M5Cardputer.Display.drawRect(16, 43, 208, 8, DARKGREY);
    if (xpNecessario) {
        const int preenchido = static_cast<int>(progressoBuddy.xp()) * 204 /
                               xpNecessario;
        M5Cardputer.Display.fillRect(18, 45, preenchido, 4, CYAN);
    }

    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    snprintf(linha, sizeof(linha), "XP acumulado: %lu",
             static_cast<unsigned long>(progressoBuddy.totalXp()));
    M5Cardputer.Display.drawString(linha, 16, 56);

    char carinho[32];
    char foco[32];
    char tarefas[32];
    char afinador[32];
    snprintf(carinho, sizeof(carinho), "Carinho +5: %lu",
             static_cast<unsigned long>(
                 progressoBuddy.actionCount(BUDDY_ACTION_AFFECTION)));
    snprintf(foco, sizeof(foco), "Foco +25: %lu",
             static_cast<unsigned long>(
                 progressoBuddy.actionCount(BUDDY_ACTION_POMODORO)));
    snprintf(tarefas, sizeof(tarefas), "Tarefas +10: %lu",
             static_cast<unsigned long>(
                 progressoBuddy.actionCount(BUDDY_ACTION_TASK)));
    snprintf(afinador, sizeof(afinador), "Afinador +15: %lu",
             static_cast<unsigned long>(
                 progressoBuddy.actionCount(BUDDY_ACTION_TUNER)));
    M5Cardputer.Display.drawString(carinho, 16, 73);
    M5Cardputer.Display.drawString(foco, 126, 73);
    M5Cardputer.Display.drawString(tarefas, 16, 89);
    M5Cardputer.Display.drawString(afinador, 126, 89);
    M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
    snprintf(linha, sizeof(linha), "Projetos +20: %lu",
             static_cast<unsigned long>(
                 progressoBuddy.actionCount(BUDDY_ACTION_GITHUB)));
    M5Cardputer.Display.drawString(linha, 16, 104);
    desenharNavegacaoStatus();
}

void renderizarStatusConquistas() {
    desenharMoldura("STATUS / CONQUISTAS");
    M5Cardputer.Display.setTextColor(YELLOW, BLACK);
    char titulo[40];
    snprintf(titulo, sizeof(titulo), "Desbloqueadas: %u/%u",
             static_cast<unsigned int>(
                 progressoBuddy.unlockedAchievementCount()),
             static_cast<unsigned int>(BUDDY_ACHIEVEMENT_COUNT));
    M5Cardputer.Display.drawString(titulo, 16, 28);

    uint8_t indiceFinal = indiceConquistaVisivel +
                          STATUS_CONQUISTAS_VISIVEIS;
    if (indiceFinal > BUDDY_ACHIEVEMENT_COUNT) {
        indiceFinal = BUDDY_ACHIEVEMENT_COUNT;
    }
    char intervalo[12];
    snprintf(intervalo, sizeof(intervalo), "%u-%u/%u",
             static_cast<unsigned int>(indiceConquistaVisivel + 1),
             static_cast<unsigned int>(indiceFinal),
             static_cast<unsigned int>(BUDDY_ACHIEVEMENT_COUNT));
    M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
    M5Cardputer.Display.drawRightString(intervalo, 226, 28);

    for (uint8_t i = indiceConquistaVisivel; i < indiceFinal; ++i) {
        const BuddyAchievement conquista = static_cast<BuddyAchievement>(i);
        const bool desbloqueada = progressoBuddy.achievementUnlocked(
            conquista);
        const int y = 43 + (i - indiceConquistaVisivel) * 14;
        M5Cardputer.Display.setTextColor(
            desbloqueada ? GREEN : DARKGREY, BLACK);
        M5Cardputer.Display.drawString(desbloqueada ? "[OK]" : "[ ]", 16, y);
        M5Cardputer.Display.setTextColor(
            desbloqueada ? WHITE : LIGHTGREY, BLACK);
        M5Cardputer.Display.drawString(
            BuddyProgress::achievementName(conquista), 46, y);

        const uint32_t progresso = progressoBuddy.achievementProgress(conquista);
        const uint16_t limite = BuddyProgress::achievementThreshold(conquista);
        const uint32_t exibido = progresso < limite ? progresso : limite;
        char recompensa[20];
        snprintf(recompensa, sizeof(recompensa), "%lu/%u +%uXP",
                 static_cast<unsigned long>(exibido),
                 static_cast<unsigned int>(limite),
                 static_cast<unsigned int>(
                     BuddyProgress::achievementBonusXp(conquista)));
        M5Cardputer.Display.setTextColor(
            desbloqueada ? GREEN : DARKGREY, BLACK);
        M5Cardputer.Display.drawRightString(recompensa, 226, y);
    }
    desenharNavegacaoStatus();
}

void renderizarStatusGitHub() {
    desenharMoldura("STATUS / GITHUB");
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    M5Cardputer.Display.drawString(
        String("Token: ") + (githubSettings.configured() ? "salvo" : "ausente"),
        16, 31);
    M5Cardputer.Display.drawString(
        String("Monitor: ") + (githubSettings.enabled() ? "ligado" : "desligado"),
        16, 46);
    M5Cardputer.Display.drawString(
        "Intervalo: " + String(githubSettings.intervalMinutes()) + " min",
        16, 61);
    String status = githubActivity.status();
    if (status.length() > 31) status = status.substring(0, 28) + "...";
    M5Cardputer.Display.setTextColor(CYAN, BLACK);
    M5Cardputer.Display.drawString(status, 16, 77);
    M5Cardputer.Display.setTextColor(YELLOW, BLACK);
    String ultimoEvento = eventoGitHubRecente.length() ? eventoGitHubRecente
        : String("Sem marcos novos nesta sessao");
    if (ultimoEvento.length() > 31) ultimoEvento = ultimoEvento.substring(0, 28) + "...";
    M5Cardputer.Display.drawString(ultimoEvento, 16, 94);
    M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
    M5Cardputer.Display.drawString("A API pode atrasar ate 6 horas", 16, 107);
    desenharNavegacaoStatus();
}

void renderizarStatus() {
    switch (paginaStatusSelecionada) {
        case 1: renderizarStatusXp(); break;
        case 2: renderizarStatusConquistas(); break;
        case 3: renderizarStatusGitHub(); break;
        default:
            paginaStatusSelecionada = 0;
            renderizarStatusDiagnostico();
            break;
    }
}

void renderizarConfiguracoes() {
    M5Cardputer.Display.fillScreen(BLACK);
    M5Cardputer.Display.drawRect(2, 2, 236, 131, WHITE);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(YELLOW, BLACK);
    M5Cardputer.Display.drawString("CONFIGURACOES", 12, 9);
    M5Cardputer.Display.drawFastHLine(10, 21, 220, DARKGREY);
    const char* const categories[] = {
        "Rede", "Sistema", "Aplicativos", "Armazenamento USB"
    };
    for (uint8_t row = 0; row < 4; ++row) {
        const int y = 37 + row * 19;
        const bool selected = row == categoriaConfiguracoesSelecionada;
        if (selected) {
            M5Cardputer.Display.drawRoundRect(10, y - 3, 220, 19, 3, YELLOW);
        }
        M5Cardputer.Display.setTextColor(selected ? YELLOW : WHITE, BLACK);
        M5Cardputer.Display.drawString(selected ? ">" : " ", 16, y);
        M5Cardputer.Display.drawString(categories[row], 32, y);
    }
    M5Cardputer.Display.setTextColor(GREEN, BLACK);
    M5Cardputer.Display.drawString(";/.: mover  ENTER abrir  `: voltar", 12, 117);
}

void renderizarConfiguracoesApps() {
    M5Cardputer.Display.fillScreen(BLACK);
    M5Cardputer.Display.drawRect(2, 2, 236, 131, WHITE);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(YELLOW, BLACK);
    M5Cardputer.Display.drawString("APLICATIVOS", 12, 9);
    M5Cardputer.Display.drawFastHLine(10, 21, 220, DARKGREY);
    const char* const apps[] = {"Clima", "Google Agenda", "GitHub projetos"};
    for (uint8_t row = 0; row < 3; ++row) {
        const int y = 48 + row * 26;
        const bool selected = row == categoriaAppsSelecionada;
        if (selected) {
            M5Cardputer.Display.drawRoundRect(10, y - 3, 220, 20, 3, YELLOW);
        }
        M5Cardputer.Display.setTextColor(selected ? YELLOW : WHITE, BLACK);
        M5Cardputer.Display.drawString(selected ? ">" : " ", 16, y);
        M5Cardputer.Display.drawString(apps[row], 32, y);
    }
    M5Cardputer.Display.setTextColor(GREEN, BLACK);
    M5Cardputer.Display.drawString(";/.: mover  ENTER abrir  `: voltar", 12, 117);
}

bool telaDeConfiguracoes(EstadoTela tela) {
    return tela == TELA_CONFIGURACOES || tela == TELA_CONFIG_REDE ||
           tela == TELA_CONFIG_SISTEMA || tela == TELA_CONFIG_APPS ||
           tela == TELA_CONFIG_CLIMA || tela == TELA_AGENDA ||
           tela == TELA_CONFIG_GITHUB ||
           tela == TELA_USB_STORAGE;
}

void renderizarArmazenamentoUsb() {
    desenharMoldura("ARMAZENAMENTO USB");
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    if (!usbStorageReady) {
        M5Cardputer.Display.drawCenterString("Falha ao iniciar microSD", 120, 48);
        M5Cardputer.Display.drawCenterString("Insira/verifique o cartao", 120, 65);
        desenharRodape("`: voltar");
        return;
    }
    M5Cardputer.Display.drawCenterString("microSD compartilhado via USB", 120, 43);
    if (usbMassStorage.ejected()) {
        M5Cardputer.Display.setTextColor(GREEN, BLACK);
        M5Cardputer.Display.drawCenterString("Cartao ejetado com seguranca", 120, 62);
        desenharRodape("`: sair e reiniciar");
    } else {
        M5Cardputer.Display.drawCenterString("Transferencia ativa", 120, 62);
        M5Cardputer.Display.setTextColor(YELLOW, BLACK);
        M5Cardputer.Display.drawCenterString("Ejete no computador antes de sair", 120, 83);
        desenharRodape("`: aguardar ejetar");
    }
}

void renderizarAgenda() {
    calendarSettings.draw(googleCalendar.statusMessage(
        calendarSettings.enabled(), wifiSettings.status() == WL_CONNECTED,
        deviceCredentials.googleCalendarConfigured()));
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
            deviceCredentials.googleCalendarConfigured());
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
        case TELA_CONFIG_REDE:
            wifiSettings.draw();
            break;
        case TELA_CONFIG_SISTEMA:
            systemSettings.draw();
            break;
        case TELA_CONFIG_APPS:
            renderizarConfiguracoesApps();
            break;
        case TELA_CONFIG_CLIMA:
            weatherSettings.draw();
            break;
        case TELA_AGENDA:
            renderizarAgenda();
            break;
        case TELA_CONFIG_GITHUB:
            githubSettings.draw(githubActivity.status());
            break;
        case TELA_USB_STORAGE:
            renderizarArmazenamentoUsb();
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
        case TELA_RUIDO:
            NativeApps::drawNoiseMonitor(rotinaBarulhoAmbiente.rms(),
                rotinaBarulhoAmbiente.ready(),
                rotinaBarulhoAmbiente.failedSamples(),
                rotinaBarulhoAmbiente.restartCount());
            break;
        case TELA_REDE: {
            const bool connected = WiFi.status() == WL_CONNECTED;
            const String agenda = googleCalendar.statusMessage(
                calendarSettings.enabled(), connected,
                deviceCredentials.googleCalendarConfigured());
            NativeApps::drawNetworkDiagnostic(
                connected, connected ? WiFi.SSID() : String(),
                connected ? WiFi.RSSI() : 0,
                connected ? WiFi.localIP().toString() : String("--"),
                connected ? WiFi.gatewayIP().toString() : String("--"),
                internetDisponibilidadeConhecida, internetEstaDisponivel,
                weatherDisplay.statusText(connected), agenda);
            break;
        }
        case TELA_TAREFAS:
            NativeApps::drawTasks(M5Cardputer.Keyboard.keysState());
            break;
        case TELA_BLE:
            NativeApps::drawBleScanner();
            break;
        case TELA_BLE_KEYBOARD:
            NativeApps::drawBleKeyboard(bleKeyboard.active(),
                                        bleKeyboard.connected(),
                                        bleKeyboardStartFailed);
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
    const bool semInternet = internetDisponibilidadeConhecida &&
                             !internetEstaDisponivel;
    const uint32_t inatividadeMs = agora - ultimaInteracaoUsuario;

    if (!eventoAgendaEmCurso && falaVisivel &&
        static_cast<int32_t>(agora - sumirFalaEm) >= 0) {
        falaVisivel = false;
        mudou = true;
    }

    for (size_t i = 0; i < quantidade; ++i) {
        if (eventos[i] == ROUTINE_EVENT_AMBIENT_NOISE) {
            escolherFace(FACE_IRRITADO);
            grupoFrasesAtual = PHRASES_NOISE;
            if ((!ultimoArpejoDeRuido ||
                 agora - ultimoArpejoDeRuido >= 90000UL) &&
                solicitarArpejo(ARPEGGIO_NOISE, agora)) {
                ultimoArpejoDeRuido = agora;
                mostrarAvisoBuddy("RUIDO", "ALTO", YELLOW);
            }
            if (!ultimaFalaAmbiente || agora - ultimaFalaAmbiente >= 30000UL) {
                mostrarFalaTexto("O ganho subiu. Minha paciencia, nao.");
                ultimaFalaAmbiente = agora;
            }
            if (stateMachine.getEstado() != TELA_PRINCIPAL) {
                reacaoAppPendente = true;
                grupoReacaoAppPendente = PHRASES_NOISE;
            }
            mudou = true;
        } else if (eventos[i] == ROUTINE_EVENT_AMBIENT_SILENCE) {
            escolherFace(FACE_ALIVIADO);
            grupoFrasesAtual = PHRASES_SILENCE;
            if (!ultimaFalaAmbiente || agora - ultimaFalaAmbiente >= 30000UL) {
                mostrarFalaTexto("O silencio voltou. Meus circuitos agradecem.");
                ultimaFalaAmbiente = agora;
            }
            if (stateMachine.getEstado() != TELA_PRINCIPAL) {
                reacaoAppPendente = true;
                grupoReacaoAppPendente = PHRASES_SILENCE;
            }
            mudou = true;
        }
    }

    // A tela principal também ganha vida sem depender do microfone.
    if (stateMachine.getEstado() == TELA_PRINCIPAL) {
        if (reacaoAtual != FACE_IRONIA && reacaoVoltaParaPadraoEm &&
            static_cast<int32_t>(agora - reacaoVoltaParaPadraoEm) >= 0) {
            escolherFace(FACE_IRONIA);
            ultimaReacaoIdle = agora;
            mudou = true;
        } else if (FaceIdlePolicy::shouldAlternate(
                       reacaoAtual, semInternet, inatividadeMs,
                       agora - ultimaReacaoIdle)) {
            escolherFace(FaceIdlePolicy::alternateFace(semInternet, inatividadeMs));
            reacaoVoltaParaPadraoEm =
                agora + FaceIdlePolicy::alternateDurationMs();
            ultimaReacaoIdle = agora;
            mudou = true;
        }

        if (!eventoAgendaEmCurso && !carinhoAtivo &&
            static_cast<int32_t>(agora - proximaFalaEm) >= 0) {
            if (grupoFrasesAtual == PHRASES_TIME) {
                const time_t agoraLocal = time(nullptr);
                struct tm local;
                if (agoraLocal >= 1700000000 &&
                    localtime_r(&agoraLocal, &local)) {
                    const uint8_t periodo = local.tm_hour >= 5 && local.tm_hour < 12 ? 0 :
                                            local.tm_hour < 18 && local.tm_hour >= 12 ? 1 : 2;
                    mensagemAtual = seletorFrases.chooseTime(
                        periodo, static_cast<uint32_t>(random(0, 1000000)));
                    falaVisivel = true;
                    sumirFalaEm = agora + DURACAO_FALA_MS;
                    proximaFalaEm = agora + static_cast<uint32_t>(random(45000, 120001));
                } else {
                    mostrarFala(PHRASES_TIME);
                }
            } else {
                mostrarFala(grupoFrasesAtual);
            }
            mudou = true;
        }
    }

    if (mudou && stateMachine.getEstado() == TELA_PRINCIPAL) {
        renderizarTela();
    }
}

void memorizarDiaComAgenda() {
    if (!googleCalendar.fetched() || !googleCalendar.hasEventsToday()) return;
    const time_t agora = time(nullptr);
    if (agora < 1700000000) return;
    struct tm local;
    if (!localtime_r(&agora, &local)) return;
    const int32_t dia = (local.tm_year + 1900) * 366 + local.tm_yday;
    if (dia == ultimoDiaAgendaSalvo) return;

    ultimoDiaAgendaSalvo = dia;
    ++diasAgendaSalvos;
    memoriaBuddy.putInt("agenda_day", dia);
    memoriaBuddy.putUInt("agenda_days", diasAgendaSalvos);
}

void atualizarIdadePelaBateria() {
    const uint32_t agora = millis();
    if (agora - ultimaLeituraBateria < 15000UL) {
        return;
    }
    ultimaLeituraBateria = agora;

    const int nivelBateria = M5Cardputer.Power.getBatteryLevel();
    if (nivelBateria > 17) {
        bateriaBaixaNotificada = false;
    } else if (nivelBateria >= 0 && nivelBateria <= 15 &&
               !bateriaBaixaNotificada) {
        // Tenta novamente se o áudio estiver temporariamente indisponível;
        // rearma depois que a bateria passar de 17%.
        bateriaBaixaNotificada =
            solicitarArpejo(ARPEGGIO_LOW_BATTERY, agora);
        mostrarAvisoBuddy("BATERIA", String(nivelBateria) + "%", RED, 5000UL);
    }
    const BatteryAgeStage novaIdade = BatteryAge::fromPercent(nivelBateria);
    if (novaIdade == BATTERY_AGE_UNKNOWN) {
        return;
    }
    if (!bateriaInicializada) {
        idadeBateriaAtual = novaIdade;
        bateriaInicializada = true;
        if (novaIdade >= BATTERY_AGE_AGING) {
            mostrarAvisoBuddy("BATERIA", novaIdade == BATTERY_AGE_SKELETON
                ? "CRITICA" : "MADURA", YELLOW, 5000UL);
            mostrarFala(novaIdade == BATTERY_AGE_SKELETON
                            ? PHRASES_SKELETON
                            : PHRASES_BATTERY);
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
        mostrarAvisoBuddy("BATERIA", "CRITICA", RED, 5000UL);
        mostrarFala(PHRASES_SKELETON);
        if (stateMachine.getEstado() != TELA_PRINCIPAL) {
            reacaoAppPendente = true;
            grupoReacaoAppPendente = PHRASES_SKELETON;
        }
    } else if (idadeAnterior == BATTERY_AGE_SKELETON) {
        mostrarAvisoBuddy("BATERIA", "JOVEM", GREEN, 5000UL);
        mostrarFala(PHRASES_IRONY);
    } else {
        escolherFace(FACE_CURIOSO);
        mostrarAvisoBuddy("BATERIA", novaIdade == BATTERY_AGE_YOUNG
            ? "JOVEM" : "MADURA", YELLOW, 5000UL);
        mostrarFala(PHRASES_BATTERY);
    }
    if (stateMachine.getEstado() != TELA_PRINCIPAL &&
        novaIdade != BATTERY_AGE_SKELETON) {
        reacaoAppPendente = true;
        grupoReacaoAppPendente = idadeAnterior == BATTERY_AGE_SKELETON
                                     ? PHRASES_IRONY
                                     : PHRASES_BATTERY;
    }
    if (stateMachine.getEstado() == TELA_PRINCIPAL) {
        renderizarTela();
    }
}

void setup() {
    if (audioTraceMagic != AUDIO_TRACE_MAGIC) {
        audioTraceMagic = AUDIO_TRACE_MAGIC;
        audioInterrompidoPorReset = false;
    }
    const bool haviaBootAnterior = bootTraceMagic == BOOT_TRACE_MAGIC;
    previousBootStage = haviaBootAnterior
        ? bootTraceStage : BOOT_TRACE_NONE;
    previousBootWifiStatus = haviaBootAnterior
        ? bootTraceWifiStatus : 0xFF;
    previousBootFreeHeapBytes = haviaBootAnterior
        ? bootTraceFreeHeapBytes : 0;
    previousBootLargestHeapBlockBytes = haviaBootAnterior
        ? bootTraceLargestHeapBlockBytes : 0;
    bootCountThisRun = haviaBootAnterior ? bootTraceCount + 1 : 1;
    currentResetReason = esp_reset_reason();
    bootTraceMagic = BOOT_TRACE_MAGIC;
    bootTraceCount = bootCountThisRun;
    bootTraceStage = BOOT_TRACE_SERIAL;
    bootTraceWifiStatus = 0xFF;
    bootTraceFreeHeapBytes = 0;
    bootTraceLargestHeapBlockBytes = 0;

    Serial.begin(115200);
    Serial.printf("[BOOT] boot=%lu reset=%s (%d) etapa_anterior=%s wifi_anterior=%s\n",
                  static_cast<unsigned long>(bootCountThisRun),
                  nomeMotivoReset(currentResetReason),
                  static_cast<int>(currentResetReason),
                  nomeEtapaBoot(previousBootStage),
                  nomeStatusWifi(previousBootWifiStatus));
    registrarEtapaBoot(BOOT_TRACE_M5);
    auto cfg = M5.config();
    // O fallback padrão do M5Unified para ESP32-S3 é AtomS3Lite; isso
    // configura pinos de áudio errados se a detecção automática falhar.
    cfg.fallback_board = m5::board_t::board_M5Cardputer;
    cfg.internal_mic = true;
    cfg.internal_spk = true;
    M5Cardputer.begin(cfg, true);
    deviceCredentials.loadFromBuildConfig();
    registrarEtapaBoot(BOOT_TRACE_WIFI_INIT);
    wifiSettings.begin();
    registrarEtapaBoot(BOOT_TRACE_SETTINGS);
    systemSettings.begin();
    weatherSettings.begin();
    calendarSettings.begin(GOOGLE_CALENDAR_ENABLED,
                           GOOGLE_CALENDAR_INTERVAL_MINUTES);
    githubSettings.begin();
    githubSettings.setTokenFromBuildConfig(deviceCredentials.githubToken());
    githubActivity.begin();
    if (githubSettings.tokenRevision()) {
        githubActivity.resetForNewToken();
    }
    revisaoTokenGitHubVista = githubSettings.tokenRevision();
    memoriaBuddy.begin("buddy_mem", false);
    const uint8_t nivelBuddySalvo = memoriaBuddy.getUChar("buddy_level", 1);
    const uint16_t xpBuddySalvo = memoriaBuddy.getUShort("buddy_xp", 0);
    const bool metricasV1Salvas = memoriaBuddy.getBool("buddy_stats_v1", false);
    const bool metricasV2Salvas = memoriaBuddy.getBool("buddy_stats_v2", false);
    if (metricasV1Salvas) {
        uint32_t contagensAcoes[BUDDY_ACTION_COUNT];
        for (uint8_t i = 0; i < BUDDY_ACTION_COUNT; ++i) {
            contagensAcoes[i] = memoriaBuddy.getUInt(CHAVES_ACOES_XP[i], 0);
        }
        const uint32_t xpTotalSalvo = memoriaBuddy.getUInt("buddy_xp_all", 0);
        if (metricasV2Salvas) {
            progressoBuddy.restoreWithGitHub(
                nivelBuddySalvo, xpBuddySalvo, xpTotalSalvo, contagensAcoes,
                memoriaBuddy.getUInt("buddy_ach_mask", 0));
        } else {
            progressoBuddy.restore(
                nivelBuddySalvo, xpBuddySalvo, xpTotalSalvo, contagensAcoes);
        }
    } else {
        progressoBuddy.restore(nivelBuddySalvo, xpBuddySalvo);
    }
    if (!metricasV2Salvas) {
        persistirProgressoBuddy();
    }
    ultimaGravacaoProgressoBuddy = millis();
    audioBloqueadoAposReset = audioInterrompidoPorReset;
    audioInterrompidoPorReset = false;
    somInicialTocado = audioBloqueadoAposReset;
    audioCooldownAte = millis() + (audioBloqueadoAposReset ? 5000UL : 0UL);
    somInicialAgendadoPara = millis() + 5000UL;
    pomodorosSalvos = memoriaBuddy.getUInt("pomodoros", 0);
    NativeApps::pomodoro.completedFocusSessions = pomodorosSalvos;
    diasAgendaSalvos = static_cast<uint16_t>(
        memoriaBuddy.getUInt("agenda_days", 0));
    ultimoDiaAgendaSalvo = memoriaBuddy.getInt("agenda_day", -1);
    ultimoDiaParte = memoriaBuddy.getInt("time_day", -1);
    ultimoPeriodoDoDia = static_cast<int8_t>(
        memoriaBuddy.getInt("time_part", -1));
    gerenciadorRotinas.add(rotinaBarulhoAmbiente);
    registrarEtapaBoot(BOOT_TRACE_MIC);
    gerenciadorRotinas.begin();
    idadeBateriaAtual = BatteryAge::fromPercent(
        M5Cardputer.Power.getBatteryLevel());
    bateriaInicializada = idadeBateriaAtual != BATTERY_AGE_UNKNOWN;
    ultimaLeituraBateria = millis();

    registrarEtapaBoot(BOOT_TRACE_DISPLAY);
    M5Cardputer.Display.setRotation(1);
    M5Cardputer.Display.setBrightness(systemSettings.brightness());
    atualizarAvisoEProgressoBuddy(millis());
    M5Cardputer.Display.fillScreen(BLACK);

    M5Cardputer.Display.drawRect(2, 2, 236, 131, WHITE);
    M5Cardputer.Display.setTextColor(GREEN, BLACK);
    M5Cardputer.Display.setTextSize(2);
    M5Cardputer.Display.drawString("MADBIT32", 60, 34);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    M5Cardputer.Display.drawString("Iniciando sistema...", 58, 75);
    M5Cardputer.Display.drawString(
        String("Reset: ") + nomeMotivoReset(currentResetReason) +
            " (" + String(static_cast<int>(currentResetReason)) + ")",
        12, 91);
    M5Cardputer.Display.drawString(
        String("Etapa ant.: ") + nomeEtapaBoot(previousBootStage), 12, 101);
    M5Cardputer.Display.drawString(
        String("Wi-Fi ant.: ") + nomeStatusWifi(previousBootWifiStatus),
        12, 111);
    M5Cardputer.Display.drawString(
        String("RAM ant.: ") +
            String(previousBootFreeHeapBytes / 1024) + "/" +
            String(previousBootLargestHeapBlockBytes / 1024) + " KB",
        12, 121);
    delay(1500);

    randomSeed(micros());
    ultimaReacaoIdle = millis();
    ultimaInteracaoUsuario = millis();
    escolherReacao(FACE_IRONIA,
                    idadeBateriaAtual == BATTERY_AGE_SKELETON
                        ? PHRASES_SKELETON
                        : PHRASES_IRONY);
    stateMachine.setEstado(TELA_PRINCIPAL);
    renderizarTela();
    registrarEtapaBoot(BOOT_TRACE_READY);
}

void loop() {
    static bool primeiraVolta = true;
    if (primeiraVolta) {
        primeiraVolta = false;
        registrarEtapaBoot(BOOT_TRACE_LOOP);
    }
    M5Cardputer.update();
    if (stateMachine.getEstado() == TELA_USB_STORAGE) {
        const Keyboard_Class::KeysState keys = M5Cardputer.Keyboard.keysState();
        static bool ejectStatusInicializado = false;
        static bool ejectStatusAnterior = false;
        const bool ejetado = usbMassStorage.ejected();
        if (usbStorageReady &&
            (!ejectStatusInicializado || ejetado != ejectStatusAnterior)) {
            ejectStatusInicializado = true;
            ejectStatusAnterior = ejetado;
            renderizarArmazenamentoUsb();
        }
        if (KeyboardControls::escape(keys, 0) ||
            M5Cardputer.Keyboard.isKeyPressed('`')) {
            if (usbMassStorage.active()) {
                if (ejetado) {
                    usbMassStorage.stopAndRestart();
                } else {
                    M5Cardputer.Display.setTextColor(RED, BLACK);
                    M5Cardputer.Display.drawCenterString(
                        "Ejete no computador primeiro", 120, 101);
                }
            } else {
                rotinaBarulhoAmbiente.setCaptureAllowed(true);
                usbStorageReady = false;
                ejectStatusInicializado = false;
                stateMachine.voltar();
                renderizarTela();
            }
        }
        return;
    }
    const Keyboard_Class::KeysState& teclasBle =
        M5Cardputer.Keyboard.keysState();
    if (stateMachine.getEstado() == TELA_BLE_KEYBOARD &&
        bleKeyboard.active()) {
        const bool toggleKeyboard = teclasBle.fn &&
            KeyboardControls::character(teclasBle, 'r');
        const bool leaveKeyboard = KeyboardControls::escape(teclasBle, 0);
        const bool conectadoAntes = bleKeyboard.connected();
        if (!toggleKeyboard && !leaveKeyboard) {
            bleKeyboard.update(teclasBle);
        }
        if (conectadoAntes != bleKeyboard.connected()) {
            NativeApps::drawBleKeyboard(bleKeyboard.active(),
                                        bleKeyboard.connected(),
                                        bleKeyboardStartFailed);
        }
    } else if (bleKeyboard.active()) {
        bleKeyboard.stop();
    }
    if (NativeApps::updateBleScan() &&
        stateMachine.getEstado() == TELA_BLE) {
        NativeApps::drawBleScanner();
    }
    const uint32_t agoraAudio = millis();
    if (audioBloqueadoAposReset &&
        static_cast<int32_t>(agoraAudio - audioCooldownAte) >= 0) {
        audioBloqueadoAposReset = false;
    }
    if (!somInicialTocado &&
        static_cast<int32_t>(agoraAudio - somInicialAgendadoPara) >= 0 &&
        stateMachine.getEstado() == TELA_PRINCIPAL) {
        somInicialTocado = true;
        // Evita ligar o alto-falante enquanto o Wi-Fi ainda negocia a conexao.
        if (wifiSettings.status() == WL_DISCONNECTED) {
            solicitarArpejo(ARPEGGIO_BOOT, agoraAudio);
        }
    }
    atualizarProgressoPomodoro();
    atualizarProgressoAfinador();
    atualizarAvisoEProgressoBuddy(millis());
    const EstadoTela telaAtualAudio = stateMachine.getEstado();
    rotinaBarulhoAmbiente.setCaptureAllowed(
        telaAtualAudio == TELA_PRINCIPAL || telaAtualAudio == TELA_RUIDO);
    bootTraceStage = BOOT_TRACE_MIC;
    processarRotinas();
    bootTraceStage = BOOT_TRACE_LOOP;
    processarCarinho(millis());
    atualizarIdadePelaBateria();

    const wl_status_t statusWifi = wifiSettings.status();
    bootTraceWifiStatus = static_cast<uint8_t>(statusWifi);
    bootTraceStage = statusWifi == WL_CONNECTED
        ? BOOT_TRACE_WIFI_CONNECTED : BOOT_TRACE_WIFI_WAIT;
    static uint8_t ultimoStatusWifiRegistrado = 0xFF;
    if (ultimoStatusWifiRegistrado != bootTraceWifiStatus) {
        ultimoStatusWifiRegistrado = bootTraceWifiStatus;
        Serial.printf("[WIFI] status=%s (%u) t=%lu ms\n",
                      nomeStatusWifi(bootTraceWifiStatus),
                      static_cast<unsigned int>(bootTraceWifiStatus),
                      static_cast<unsigned long>(millis()));
    }
    const bool wifiConectado = statusWifi == WL_CONNECTED;
    atualizarRotinaHorario(wifiConectado, millis());
    atualizarRelogioInicio();
    // Mantem cada volta do loop responsavel por, no maximo, um servico remoto.
    // Assim uma sincronizacao lenta nao soma seus timeouts com os outros GETs.
    static uint8_t proximoServicoRemoto = 0;
    const uint8_t servicoRemotoDestaVolta = proximoServicoRemoto;
    proximoServicoRemoto = (proximoServicoRemoto + 1) % 3;
    if (wifiConectado && servicoRemotoDestaVolta == 0) {
        bootTraceStage = BOOT_TRACE_WEATHER;
    }
    const bool climaAtualizado = weatherDisplay.update(
        weatherSettings.city(),
        wifiConectado && servicoRemotoDestaVolta == 0, millis());
    static int assinaturaClimaAnterior = -1;
    bool climaMudouDeVerdade = false;
    if (climaAtualizado && weatherDisplay.hasTemperature()) {
        const int assinaturaClima =
            static_cast<int>(weatherDisplay.icon()) * 32 +
            (weatherDisplay.temperature() + 50) / 5;
        if (assinaturaClimaAnterior < 0 ||
            assinaturaClima != assinaturaClimaAnterior) {
            const PhraseGroup grupoClima = selecionarGrupoClimatico();
            if (avisarClima(grupoClima, weatherDisplay.temperature())) {
                escolherFace(FACE_CURIOSO);
                grupoFrasesAtual = grupoClima;
                if (stateMachine.getEstado() == TELA_PRINCIPAL) {
                    mostrarFala(grupoClima);
                } else {
                    reacaoAppPendente = true;
                    grupoReacaoAppPendente = grupoClima;
                }
            }
            climaMudouDeVerdade = true;
        }
        assinaturaClimaAnterior = assinaturaClima;
    }
    if (wifiConectado && servicoRemotoDestaVolta == 1) {
        bootTraceStage = BOOT_TRACE_CALENDAR;
    }
    googleCalendar.update(
        deviceCredentials.googleEndpoint(), deviceCredentials.googleKey(),
        calendarSettings.enabled(),
        wifiConectado && servicoRemotoDestaVolta == 1,
        calendarSettings.intervalMinutes(), millis());
    if (githubSettings.tokenRevision() != revisaoTokenGitHubVista) {
        revisaoTokenGitHubVista = githubSettings.tokenRevision();
        githubActivity.resetForNewToken();
    }
    if (stateMachine.getEstado() == TELA_PRINCIPAL && wifiConectado &&
        servicoRemotoDestaVolta == 2 &&
        githubSettings.enabled() && githubSettings.configured() &&
        githubActivity.pollDue(millis(), githubSettings.intervalMinutes())) {
        bootTraceStage = BOOT_TRACE_GITHUB;
        GitHubUpdate atualizacaoGitHub;
        githubActivity.update(
            githubSettings.token(), githubSettings.enabled(),
            githubSettings.notificationsEnabled(), githubSettings.xpEnabled(),
            wifiConectado, githubSettings.intervalMinutes(), millis(),
            atualizacaoGitHub);
        bootTraceStage = BOOT_TRACE_GITHUB_RESULT;

        if (atualizacaoGitHub.hasNotice) {
            eventoGitHubRecente = atualizacaoGitHub.noticeTitle + " " +
                                   atualizacaoGitHub.noticeDetail;
        } else if (atualizacaoGitHub.completedMilestones) {
            eventoGitHubRecente = "Marco de projeto contabilizado";
        }

        if (atualizacaoGitHub.completedMilestones) {
            concederXpEmLote(BUDDY_ACTION_GITHUB,
                             atualizacaoGitHub.completedMilestones, millis());
            const bool buildFalhou = atualizacaoGitHub.hasNotice &&
                                     atualizacaoGitHub.noticeTitle == "BUILD FALHOU";
            escolherFace(buildFalhou ? FACE_CONFUSO : FACE_ORGULHOSO);
            grupoFrasesAtual = PHRASES_DEV;
            mostrarFalaTexto(buildFalhou
                ? "Build falhou. Vamos domar esse bug."
                : "Projeto avancando. Mais um riff de codigo.");
            if (atualizacaoGitHub.hasNotice) {
                mostrarAvisoBuddy(atualizacaoGitHub.noticeTitle,
                    atualizacaoGitHub.noticeDetail,
                    buildFalhou ? RED : CYAN, 5000UL);
            }
            renderizarTela();
        } else if (atualizacaoGitHub.hasNotice &&
                   githubSettings.notificationsEnabled()) {
            const bool buildFalhou = atualizacaoGitHub.noticeTitle == "BUILD FALHOU";
            mostrarAvisoBuddy(atualizacaoGitHub.noticeTitle,
                              atualizacaoGitHub.noticeDetail,
                              buildFalhou ? RED : CYAN, 5000UL);
            escolherFace(buildFalhou ? FACE_CONFUSO : FACE_CURIOSO);
            grupoFrasesAtual = PHRASES_DEV;
            mostrarFalaTexto(buildFalhou
                ? "Build falhou. Vamos domar esse bug."
                : "O GitHub deixou um recado no projeto.");
            renderizarTela();
        }
    }
    atualizarEstadoInternet(wifiConectado);
    memorizarDiaComAgenda();
    avisarProximoEvento(millis());
    const bool agendaMudou = alternarTituloEventoAgenda(millis());
    static uint32_t ultimaRevisaoAgenda = 0;
    const bool listaAgendaMudou = googleCalendar.revision() != ultimaRevisaoAgenda;
    ultimaRevisaoAgenda = googleCalendar.revision();
    static bool haviaEventoRelevante = false;
    const bool haEventoRelevante = calendarSettings.enabled() &&
                                   googleCalendar.hasRelevantEvents();
    const bool iconeAgendaMudou = haEventoRelevante != haviaEventoRelevante;
    haviaEventoRelevante = haEventoRelevante;
    const bool wifiMudou = atualizarTransicaoWifi(wifiConectado, millis());
    if (wifiMudou) {
        bool tocarSomTransicaoWifi = false;
        if (wifiConectadoEstavel) {
            tocarSomTransicaoWifi = wifiPrimeiraConexaoObservada;
            wifiPrimeiraConexaoObservada = true;
            weatherDisplay.refreshAfterReconnect();
            googleCalendar.refreshAfterReconnect();
            githubActivity.refreshAfterReconnect();
            mostrarAvisoBuddy("WI-FI", "CONECTADO", GREEN, 5000UL);
            somWifiEmFila = ARPEGGIO_WIFI_UP;
        } else {
            tocarSomTransicaoWifi = wifiPrimeiraConexaoObservada;
            mostrarAvisoBuddy("WI-FI", "SEM REDE", RED, 5000UL);
            somWifiEmFila = ARPEGGIO_WIFI_DOWN;
        }
        if (tocarSomTransicaoWifi) {
            solicitarSomNotificacao(somWifiEmFila, somWifiPendente, millis());
        } else {
            somWifiPendente = false;
        }
        if (stateMachine.getEstado() == TELA_PRINCIPAL) {
            escolherReacao(FACE_CURIOSO, PHRASES_DEV);
        } else {
            registrarReacaoApp(FACE_CURIOSO, PHRASES_DEV);
        }
    }
    if ((climaAtualizado || wifiMudou || agendaMudou || listaAgendaMudou ||
         iconeAgendaMudou || climaMudouDeVerdade) &&
        stateMachine.getEstado() == TELA_PRINCIPAL) {
        renderizarTela();
    }

    if (M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()) {
        ultimaInteracaoUsuario = millis();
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

        if (tela == TELA_PRINCIPAL && detectarComboRiff(teclas, millis())) {
            escolherReacao(FACE_MUSICA, PHRASES_MUSIC);
            solicitarArpejo(ARPEGGIO_ROCK_RIFF, millis());
            redesenhar = true;
        }

        if (tela == TELA_POMODORO &&
            !(KeyboardControls::escape(teclas, 0) || keyEscape)) {
            if (teclas.enter || keyP || keyR ||
                KeyboardControls::character(teclas, 'p') ||
                KeyboardControls::character(teclas, 'r')) {
                registrarReacaoApp(FACE_MUSICA, PHRASES_POMODORO);
                NativeApps::pomodoroKey(
                    teclas.enter ? "ENTER" :
                    (keyP || KeyboardControls::character(teclas, 'p'))
                        ? "CHAR:p" : "CHAR:r",
                    millis());
            }
        } else if (tela == TELA_ORACULO && teclas.enter) {
            registrarReacaoApp(FACE_MUSICA, PHRASES_MUSIC);
            NativeApps::nextOracle();
        } else if (tela == TELA_CONFIG_REDE && wifiSettings.editing()) {
            wifiSettings.handle(teclas, keyUp, keyDown);
            redesenhar = true;
        } else if (tela == TELA_CONFIG_CLIMA && weatherSettings.editing()) {
            weatherSettings.handle(teclas);
            redesenhar = true;
        } else if (tela == TELA_TAREFAS && NativeApps::tasksEditing()) {
            NativeApps::handleTaskKeys(teclas, keyUp, keyDown, keyEscape,
                                       memoriaBuddy);
            redesenhar = true;
        } else if (KeyboardControls::escape(teclas, 0) || keyEscape) {
            if (tela != TELA_PRINCIPAL) {
                if (tela == TELA_BLE) NativeApps::stopBleScan();
                if (tela == TELA_BLE_KEYBOARD) bleKeyboard.stop();
                if (tela == TELA_AFINADOR) NativeApps::tunerEnd();
                stateMachine.voltar();
                if (stateMachine.getEstado() == TELA_PRINCIPAL) {
                    if (reacaoAppPendente) {
                        escolherReacao(FACE_CURIOSO, grupoReacaoAppPendente);
                        reacaoAppPendente = false;
                    } else {
                        mostrarFala(PHRASES_INTERACTION);
                    }
                }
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
        } else if (tela == TELA_TAREFAS) {
            if (NativeApps::handleTaskKeys(teclas, keyUp, keyDown, false,
                                           memoriaBuddy)) {
                concederXp(BUDDY_ACTION_TASK, millis());
            }
            redesenhar = true;
        } else if (tela == TELA_REDE) {
            if (keyR || KeyboardControls::character(teclas, 'r')) {
                weatherDisplay.refreshAfterReconnect();
                googleCalendar.refreshAfterReconnect();
                redesenhar = true;
            }
        } else if (tela == TELA_BLE) {
            if (keyR || KeyboardControls::character(teclas, 'r')) {
                M5Cardputer.Display.fillScreen(BLACK);
                NativeApps::frame("SCANNER BLE");
                M5Cardputer.Display.setTextColor(WHITE, BLACK);
                M5Cardputer.Display.drawCenterString("Buscando por 3 segundos...", 120, 53);
                NativeApps::scanBle();
                redesenhar = true;
            } else if ((keyUp || keyDown) && NativeApps::bleScanComplete &&
                       !NativeApps::bleScanFailed) {
                NimBLEScan* scan = NimBLEDevice::getScan();
                const int count = scan ? scan->getResults().getCount() : 0;
                if (count) {
                    if (keyUp) NativeApps::bleSelected = NativeApps::bleSelected
                        ? NativeApps::bleSelected - 1 : count - 1;
                    else NativeApps::bleSelected =
                        (NativeApps::bleSelected + 1) % count;
                    redesenhar = true;
                }
            }
        } else if (tela == TELA_BLE_KEYBOARD && teclas.fn && keyR) {
            if (bleKeyboard.active()) {
                bleKeyboard.stop();
                bleKeyboardStartFailed = false;
            } else {
                bleKeyboardStartFailed = !bleKeyboard.start();
            }
            redesenhar = true;
        } else if (tela != TELA_STATUS && !telaDeConfiguracoes(tela) &&
            tela != TELA_BLE_KEYBOARD &&
            (teclas.tab || (tela != TELA_MENU &&
                            KeyboardControls::character(teclas, 's')))) {
            paginaStatusSelecionada = 0;
            stateMachine.abrirStatus();
            redesenhar = true;
        } else if (tela == TELA_PRINCIPAL && teclas.enter) {
            stateMachine.abrirMenu();
            registrarReacaoApp(FACE_CURIOSO, PHRASES_INTERACTION);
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
                if (stateMachine.getEstado() == TELA_STATUS) {
                    paginaStatusSelecionada = 0;
                }
                switch (stateMachine.getEstado()) {
                    case TELA_POMODORO:
                        registrarReacaoApp(FACE_FOCADO, PHRASES_POMODORO);
                        NativeApps::beginPomodoro(millis());
                        break;
                    case TELA_ORACULO:
                        registrarReacaoApp(FACE_CURIOSO, PHRASES_MUSIC);
                        NativeApps::beginOracle();
                        break;
                    case TELA_AFINADOR:
                        cancelarArpejoParaAfinador();
                        rotinaBarulhoAmbiente.pauseForPlayback();
                        registrarReacaoApp(FACE_FOCADO, PHRASES_MUSIC);
                        NativeApps::tunerBegin();
                        break;
                    case TELA_TAREFAS:
                        NativeApps::loadTasks(memoriaBuddy);
                        break;
                    default:
                        break;
                }
                redesenhar = true;
            }
        } else if (tela == TELA_STATUS) {
            if (paginaStatusSelecionada == 2 && (keyUp || keyDown)) {
                const uint8_t indiceMaximo =
                    BUDDY_ACHIEVEMENT_COUNT - STATUS_CONQUISTAS_VISIVEIS;
                if (keyUp && indiceConquistaVisivel > 0) {
                    --indiceConquistaVisivel;
                    redesenhar = true;
                } else if (keyDown && indiceConquistaVisivel < indiceMaximo) {
                    ++indiceConquistaVisivel;
                    redesenhar = true;
                }
            } else if (keyLeft || keyRight) {
                paginaStatusSelecionada = keyLeft
                    ? (paginaStatusSelecionada + 3) % 4
                    : (paginaStatusSelecionada + 1) % 4;
                redesenhar = true;
            }
        } else if (tela == TELA_CONFIGURACOES) {
            if (keyUp || keyDown) {
                categoriaConfiguracoesSelecionada = keyUp
                    ? (categoriaConfiguracoesSelecionada + 3) % 4
                    : (categoriaConfiguracoesSelecionada + 1) % 4;
                redesenhar = true;
            } else if (teclas.enter) {
                if (categoriaConfiguracoesSelecionada == 3) {
                    rotinaBarulhoAmbiente.setCaptureAllowed(false);
                    NativeApps::stopBleScan();
                    bleKeyboard.stop();
                    M5Cardputer.Speaker.end();
                    M5Cardputer.Mic.end();
                    usbStorageReady = usbMassStorage.begin();
                    stateMachine.abrirSubtela(TELA_USB_STORAGE);
                } else {
                    const EstadoTela destino = categoriaConfiguracoesSelecionada == 0
                        ? TELA_CONFIG_REDE : categoriaConfiguracoesSelecionada == 1
                            ? TELA_CONFIG_SISTEMA : TELA_CONFIG_APPS;
                    stateMachine.abrirSubtela(destino);
                }
                redesenhar = true;
            }
        } else if (tela == TELA_CONFIG_REDE) {
            redesenhar = wifiSettings.handle(teclas, keyUp, keyDown);
        } else if (tela == TELA_CONFIG_SISTEMA) {
            redesenhar = systemSettings.handle(
                teclas, keyUp, keyDown, keyLeft, keyRight);
        } else if (tela == TELA_CONFIG_APPS) {
            if (keyUp || keyDown) {
                categoriaAppsSelecionada = keyUp
                    ? (categoriaAppsSelecionada + 2) % 3
                    : (categoriaAppsSelecionada + 1) % 3;
                redesenhar = true;
            } else if (teclas.enter) {
                const EstadoTela destino = categoriaAppsSelecionada == 0
                    ? TELA_CONFIG_CLIMA : categoriaAppsSelecionada == 1
                        ? TELA_AGENDA : TELA_CONFIG_GITHUB;
                stateMachine.abrirSubtela(destino);
                redesenhar = true;
            }
        } else if (tela == TELA_CONFIG_CLIMA) {
            redesenhar = weatherSettings.handle(teclas);
        } else if (tela == TELA_AGENDA) {
            redesenhar = calendarSettings.handle(
                teclas, keyUp, keyDown, keyLeft, keyRight);
        } else if (tela == TELA_CONFIG_GITHUB) {
            redesenhar = githubSettings.handle(
                teclas, keyUp, keyDown, keyLeft, keyRight);
        }

        if (redesenhar) {
            renderizarTela();
        }
    }

    if (stateMachine.getEstado() == TELA_USB_STORAGE) return;

    const uint32_t agora = millis();
    if (wifiSettings.update() &&
        stateMachine.getEstado() == TELA_CONFIG_REDE) {
        wifiSettings.draw();
    }
    static uint32_t ultimaAtualizacaoPomodoro = 0;
    static uint32_t ultimaAtualizacaoWifiTela = 0;
    static uint32_t ultimaAtualizacaoAgendaTela = 0;
    static uint32_t ultimaAtualizacaoEventosTela = 0;
    static uint32_t ultimaAtualizacaoRuidoTela = 0;
    if (stateMachine.getEstado() == TELA_POMODORO &&
        agora - ultimaAtualizacaoPomodoro >= 1000UL) {
        ultimaAtualizacaoPomodoro = agora;
        NativeApps::drawPomodoro(agora);
        static uint32_t pomodorosConcluidosVistos = 0;
        static uint32_t orgulhoPomodoroAte = 0;
        const uint32_t pomodorosConcluidos = NativeApps::pomodoroCompletions();
        if (pomodorosConcluidos > pomodorosConcluidosVistos) {
            pomodorosConcluidosVistos = pomodorosConcluidos;
            orgulhoPomodoroAte = agora + 3000UL;
            registrarReacaoApp(FACE_ORGULHOSO, PHRASES_POMODORO);
            mostrarFalaTexto("Foco concluido. Mais um riff pro setlist.");
        }
        if (static_cast<int32_t>(orgulhoPomodoroAte - agora) > 0) {
            desenharIndicadorOrgulhoso();
            M5Cardputer.Display.setTextColor(systemSettings.buddyColor(), BLACK);
            M5Cardputer.Display.drawCenterString("Ciclo concluido!", 120, 108);
        } else {
            desenharIndicadorFoco();
        }
        
    } else if (stateMachine.getEstado() == TELA_AFINADOR) {
        NativeApps::tunerUpdate(agora);
        static uint32_t acertosAfinadorVistos = 0;
        static uint32_t orgulhoAfinadorAte = 0;
        const uint32_t acertosAfinador = NativeApps::tunerSuccesses();
        if (acertosAfinador > acertosAfinadorVistos) {
            acertosAfinadorVistos = acertosAfinador;
            orgulhoAfinadorAte = agora + 2500UL;
            registrarReacaoApp(FACE_ORGULHOSO, PHRASES_MUSIC);
            mostrarFalaTexto("Nota cravada. Dio aprovaria.");
        }
        if (static_cast<int32_t>(orgulhoAfinadorAte - agora) > 0) {
            desenharIndicadorOrgulhoso();
            M5Cardputer.Display.setTextColor(systemSettings.buddyColor(), BLACK);
            M5Cardputer.Display.drawCenterString("Nota cravada!", 120, 108);
        } else {
            desenharIndicadorFoco();
        }
        
    } else if (stateMachine.getEstado() == TELA_RUIDO &&
               agora - ultimaAtualizacaoRuidoTela >= 300UL) {
        ultimaAtualizacaoRuidoTela = agora;
        NativeApps::drawNoiseMonitor(rotinaBarulhoAmbiente.rms(),
            rotinaBarulhoAmbiente.ready(),
            rotinaBarulhoAmbiente.failedSamples(),
            rotinaBarulhoAmbiente.restartCount());
    } else if (stateMachine.getEstado() == TELA_AGENDA &&
               agora - ultimaAtualizacaoAgendaTela >= 1000UL) {
        ultimaAtualizacaoAgendaTela = agora;
        renderizarAgenda();
    } else if (stateMachine.getEstado() == TELA_EVENTOS &&
               agora - ultimaAtualizacaoEventosTela >= 1000UL) {
        ultimaAtualizacaoEventosTela = agora;
        renderizarEventosHoje();
    } else if (stateMachine.getEstado() == TELA_CONFIG_REDE &&
               !wifiSettings.editing() && agora - ultimaAtualizacaoWifiTela >= 1000UL) {
        ultimaAtualizacaoWifiTela = agora;
        wifiSettings.draw();
    }

    delay(5);
}
