#include <Arduino.h>
#include <M5Cardputer.h>
#include <Preferences.h>
#include <time.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include "KeyboardControls.h"
#include "personality/Bitmaps.h"
#include "personality/BatteryAge.h"
#include "personality/BuddyProgress.h"
#include "BuddyStatsStorage.h"
#include "personality/BuddyMoodController.h"
#include "personality/FaceIdlePolicy.h"
#include "personality/FaceFillMask.h"
#include "personality/ArpeggioPlayer.h"
#include "personality/FaceSelector.h"
#include "personality/PhraseSelector.h"
#include "personality/StatusLed.h"
#include "routines/AmbientNoiseRoutine.h"
#include "routines/RoutineManager.h"
#include "StateMachine.h"
#include "apps/NativeApps.h"
#include "WifiSettings.h"
#include "SystemSettings.h"
#include "WeatherSettings.h"
#include "RoutineSettings.h"
#include "CalendarConfig.h"
#include "CalendarSettings.h"
#include "CalendarBrowser.h"
#include "WeatherDisplay.h"
#include "GoogleCalendar.h"
#include "FirmwareVersion.h"
#include "apps/SpotifyPlayback.h"
#include "apps/TvRemote.h"

static_assert(sizeof(epd_bitmap_madbit_ironia_1) ==
                  MADBIT_FACE_WIDTH * MADBIT_FACE_HEIGHT / 8,
              "Cada face deve ser um bitmap XBM de 96x64 pixels");
StateMachine stateMachine;
FaceSelector seletorFaces;
PhraseSelector seletorFrases;
RoutineManager gerenciadorRotinas;
WifiSettings wifiSettings;
SystemSettings systemSettings;
StatusLed statusLed;
WeatherSettings weatherSettings;
RoutineSettings routineSettings;
CalendarSettings calendarSettings;
CalendarBrowser calendarBrowser;
WeatherDisplay weatherDisplay;
GoogleCalendar googleCalendar;
String tituloEventoAgendaAtual;
String mensagemSpotifyInicio;
String ultimaFaixaSpotifyPremiada;
String ultimaFaixaSpotifyNoHome;
bool eventoAgendaEmCurso = false;
uint32_t proximaMensagemSpotifyHome = 0;
uint8_t etapaMensagemSpotifyHome = 0;
bool rodizioSpotifyHomeAtivo = false;
uint8_t indiceEventoVisivel = 0;
AmbientNoiseRoutine rotinaBarulhoAmbiente;
ArpeggioPlayer arpejador;
SpotifyPlayback spotifyPlayback;
TvRemote tvRemote;
SpotifyPlayback spotifyNetworkWorker;
WeatherDisplay weatherNetworkWorker;
GoogleCalendar calendarNetworkWorker;
CalendarBrowser calendarBrowserNetworkWorker;
enum BackgroundNetworkJobType : uint8_t {
    NETWORK_JOB_SPOTIFY_POLL,
    NETWORK_JOB_SPOTIFY_CONTROL,
    NETWORK_JOB_WEATHER,
    NETWORK_JOB_CALENDAR,
    NETWORK_JOB_CALENDAR_BROWSER
};
struct BackgroundNetworkJob {
    BackgroundNetworkJobType type;
    bool active;
    bool connected;
    bool enabled;
    uint8_t intervalMinutes;
    SpotifyAction spotifyAction;
    uint32_t requestedAt;
};
struct BackgroundNetworkResult {
    BackgroundNetworkJobType type;
    bool changed;
};
QueueHandle_t backgroundNetworkQueue = nullptr;
QueueHandle_t backgroundNetworkResultQueue = nullptr;
String backgroundWeatherCity;
bool backgroundNetworkBusy = false;
bool backgroundNetworkReady = false;
bool calendarRefreshPending = false;
bool weatherRefreshPending = false;
bool spotifyRefreshPending = false;
SpotifyAction pendingSpotifyActions[8];
uint8_t pendingSpotifyActionCount = 0;
uint32_t lastSpotifyJobAt = 0;
uint32_t lastWeatherJobAt = 0;
uint32_t lastCalendarJobAt = 0;
uint32_t lastCalendarBrowserJobAt = 0;
uint8_t nextBackgroundService = 0;
bool microfoneAtivoAntesDoArpejo = false;
bool audioBloqueadoAposReset = false;
bool somInicialTocado = false;
RTC_DATA_ATTR bool audioInterrompidoPorReset = false;
bool bateriaBaixaNotificada = false;
uint32_t audioCooldownAte = 0;
uint32_t somInicialAgendadoPara = 0;
uint32_t ultimoArpejoDeRuido = 0;
BatteryAgeStage idadeBateriaAtual = BATTERY_AGE_UNKNOWN;
FaceReaction reacaoAtual = FACE_IRONIA;
uint8_t variacaoAtual = 0;
uint8_t categoriaConfiguracoesSelecionada = 0;
uint8_t categoriaAppsSelecionada = 0;
String avisoBuddyTitulo;
String avisoBuddyDetalhe;
uint16_t avisoBuddyCor = CYAN;
uint32_t avisoBuddyAte = 0;
uint32_t duracaoAvisoBuddy = 3500UL;
bool avisoBuddyPendente = false;
bool progressoBuddySujo = false;
bool progressoBuddyPendenteNoSD = true;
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
BuddyStatsStorage armazenamentoProgressoSD;
BuddyProgress progressoBuddy;
BuddyMoodController humorBuddy;
uint8_t paginaStatusSelecionada = 0;
uint8_t indiceConquistaVisivel = 0;
const uint8_t STATUS_CONQUISTAS_VISIVEIS = 5;
const char* const CHAVES_ACOES_XP[BUDDY_ACTION_COUNT] = {
    "xp_affection", "xp_pomodoro", "xp_task", "xp_tuner", "xp_music"
};
uint32_t pomodorosSalvos = 0;
uint32_t afinacoesConfirmadasVistas = 0;
uint16_t diasAgendaSalvos = 0;
int32_t ultimoDiaAgendaSalvo = -1;
int32_t ultimoDiaParte = -1;
int8_t ultimoPeriodoDoDia = -1;
uint32_t ultimaTentativaNtp = 0;
String ultimoEventoLembrado;
bool internetDisponibilidadeConhecida = false;
bool internetEstaDisponivel = false;
uint8_t falhasInternetConsecutivas = 0;
bool wifiEstadoMonitorInicializado = false;
bool wifiConectadoCandidato = false;
bool wifiConectadoEstavel = false;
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
const int HOME_BUDDY_Y = 18;
bool telaInicioInicializada = false;
int64_t minutoRelogioInicioExibido = -2;
bool relogioInicioSincronizado = false;

void renderizarTela();

void backgroundNetworkTask(void*) {
    BackgroundNetworkJob job;
    for (;;) {
        if (xQueueReceive(backgroundNetworkQueue, &job, portMAX_DELAY) != pdTRUE) {
            continue;
        }
        BackgroundNetworkResult result = {job.type, false};
        switch (job.type) {
            case NETWORK_JOB_SPOTIFY_POLL:
                result.changed = spotifyNetworkWorker.update(
                    job.active, job.connected, job.requestedAt);
                break;
            case NETWORK_JOB_SPOTIFY_CONTROL:
            {
                const String previousStatus = spotifyNetworkWorker.status();
                spotifyNetworkWorker.control(job.spotifyAction,
                                             job.connected);
                result.changed = previousStatus !=
                                 spotifyNetworkWorker.status();
                break;
            }
            case NETWORK_JOB_WEATHER:
                result.changed = weatherNetworkWorker.update(
                    backgroundWeatherCity, job.connected, job.requestedAt);
                break;
            case NETWORK_JOB_CALENDAR: {
                const uint32_t before = calendarNetworkWorker.revision();
                calendarNetworkWorker.update(
                    GOOGLE_CALENDAR_ENDPOINT, GOOGLE_CALENDAR_KEY,
                    job.enabled, job.connected, job.intervalMinutes,
                    job.requestedAt);
                result.changed = before != calendarNetworkWorker.revision();
                break;
            }
            case NETWORK_JOB_CALENDAR_BROWSER:
                result.changed = calendarBrowserNetworkWorker.update(
                    GOOGLE_CALENDAR_ENDPOINT, GOOGLE_CALENDAR_KEY,
                    job.connected);
                break;
        }
        xQueueSend(backgroundNetworkResultQueue, &result, portMAX_DELAY);
    }
}

bool enqueueBackgroundNetworkJob(const BackgroundNetworkJob& job) {
    if (!backgroundNetworkQueue || backgroundNetworkBusy) return false;
    if (xQueueSend(backgroundNetworkQueue, &job, 0) != pdTRUE) return false;
    backgroundNetworkBusy = true;
    return true;
}

void startBackgroundNetwork() {
    backgroundNetworkQueue = xQueueCreate(1, sizeof(BackgroundNetworkJob));
    backgroundNetworkResultQueue = xQueueCreate(
        1, sizeof(BackgroundNetworkResult));
    if (!backgroundNetworkQueue || !backgroundNetworkResultQueue) return;
    backgroundNetworkReady = xTaskCreatePinnedToCore(
        backgroundNetworkTask, "madbit_net", 12288,
        nullptr, 1, nullptr, 0) == pdPASS;
}

void applyBackgroundNetworkResult(bool& spotifyChanged,
                                  bool& weatherChanged,
                                  bool& browserChanged) {
    if (!backgroundNetworkResultQueue) return;
    BackgroundNetworkResult result;
    if (xQueueReceive(backgroundNetworkResultQueue, &result, 0) != pdTRUE) {
        return;
    }
    backgroundNetworkBusy = false;
    switch (result.type) {
        case NETWORK_JOB_SPOTIFY_POLL:
        case NETWORK_JOB_SPOTIFY_CONTROL:
            spotifyPlayback = spotifyNetworkWorker;
            spotifyChanged = result.changed;
            break;
        case NETWORK_JOB_WEATHER:
            weatherDisplay = weatherNetworkWorker;
            if (weatherRefreshPending) {
                weatherDisplay.refreshAfterReconnect();
                weatherRefreshPending = false;
            }
            weatherChanged = result.changed;
            break;
        case NETWORK_JOB_CALENDAR:
            googleCalendar = calendarNetworkWorker;
            if (calendarRefreshPending) {
                googleCalendar.requestRefresh();
                calendarRefreshPending = false;
            }
            break;
        case NETWORK_JOB_CALENDAR_BROWSER:
            calendarBrowser.mergeNetworkCache(calendarBrowserNetworkWorker);
            browserChanged = result.changed;
            break;
    }
}

bool queueSpotifyControl(SpotifyAction action) {
    if (pendingSpotifyActionCount >=
        sizeof(pendingSpotifyActions) / sizeof(pendingSpotifyActions[0])) {
        return false;
    }
    pendingSpotifyActions[pendingSpotifyActionCount++] = action;
    return true;
}

void scheduleBackgroundNetwork(uint32_t now, bool connected) {
    if (backgroundNetworkBusy || !backgroundNetworkReady) return;
    BackgroundNetworkJob job = {};
    job.connected = connected;
    job.requestedAt = now;

    if (pendingSpotifyActionCount) {
        spotifyNetworkWorker = spotifyPlayback;
        if (spotifyRefreshPending) {
            spotifyNetworkWorker.requestRefresh();
            spotifyRefreshPending = false;
        }
        job.type = NETWORK_JOB_SPOTIFY_CONTROL;
        job.spotifyAction = pendingSpotifyActions[0];
        for (uint8_t i = 1; i < pendingSpotifyActionCount; ++i) {
            pendingSpotifyActions[i - 1] = pendingSpotifyActions[i];
        }
        --pendingSpotifyActionCount;
        enqueueBackgroundNetworkJob(job);
        return;
    }

    if (stateMachine.getEstado() == TELA_CALENDARIO &&
        calendarBrowser.networkRequestPending() &&
        now - lastCalendarBrowserJobAt >= 1000UL &&
        GOOGLE_CALENDAR_ENDPOINT[0] && GOOGLE_CALENDAR_KEY[0]) {
        calendarBrowserNetworkWorker = calendarBrowser;
        job.type = NETWORK_JOB_CALENDAR_BROWSER;
        lastCalendarBrowserJobAt = now;
        enqueueBackgroundNetworkJob(job);
        return;
    }

    for (uint8_t attempt = 0; attempt < 3; ++attempt) {
        const uint8_t candidate = (nextBackgroundService + attempt) % 3;
        if (candidate == 0 &&
            (stateMachine.getEstado() == TELA_SPOTIFY ||
             stateMachine.getEstado() == TELA_PRINCIPAL) &&
            now - lastSpotifyJobAt >= 5000UL && spotifyPlayback.configured()) {
            spotifyNetworkWorker = spotifyPlayback;
            if (spotifyRefreshPending) {
                spotifyNetworkWorker.requestRefresh();
                spotifyRefreshPending = false;
            }
            job.type = NETWORK_JOB_SPOTIFY_POLL;
            job.active = true;
            lastSpotifyJobAt = now;
            nextBackgroundService = 1;
            enqueueBackgroundNetworkJob(job);
            return;
        }
        if (candidate == 1 && routineSettings.enabled(ROUTINE_CALENDAR) &&
            GOOGLE_CALENDAR_ENDPOINT[0] && GOOGLE_CALENDAR_KEY[0] &&
            now - lastCalendarJobAt >= 5000UL) {
            calendarNetworkWorker = googleCalendar;
            if (calendarRefreshPending) {
                calendarNetworkWorker.requestRefresh();
                calendarRefreshPending = false;
            }
            job.type = NETWORK_JOB_CALENDAR;
            job.enabled = routineSettings.enabled(ROUTINE_CALENDAR);
            job.intervalMinutes = calendarSettings.intervalMinutes();
            lastCalendarJobAt = now;
            nextBackgroundService = 2;
            enqueueBackgroundNetworkJob(job);
            return;
        }
        if (candidate == 2 && connected &&
            (routineSettings.enabled(ROUTINE_WEATHER) ||
             stateMachine.getEstado() == TELA_PREVISAO) &&
            now - lastWeatherJobAt >= 5000UL) {
            weatherNetworkWorker = weatherDisplay;
            if (weatherRefreshPending) {
                weatherNetworkWorker.refreshAfterReconnect();
                weatherRefreshPending = false;
            }
            backgroundWeatherCity = weatherSettings.city();
            job.type = NETWORK_JOB_WEATHER;
            lastWeatherJobAt = now;
            nextBackgroundService = 0;
            enqueueBackgroundNetworkJob(job);
            return;
        }
    }
}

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

BuddyStatsSnapshot snapshotProgressoBuddy() {
    BuddyStatsSnapshot snapshot = {};
    snapshot.level = progressoBuddy.level();
    snapshot.xp = progressoBuddy.xp();
    snapshot.totalXp = progressoBuddy.totalXp();
    snapshot.achievementMask = progressoBuddy.achievementMask();
    for (uint8_t i = 0; i < BUDDY_ACTION_COUNT; ++i) {
        snapshot.actionCounts[i] = progressoBuddy.actionCount(
            static_cast<BuddyAction>(i));
    }
    return snapshot;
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
    memoriaBuddy.putBool("buddy_stats_v3", true);

    progressoBuddyPendenteNoSD = !armazenamentoProgressoSD.save(
        snapshotProgressoBuddy());
}

void concederXp(BuddyAction acao, uint32_t agora) {
    BuddyReward recompensa;
    if (!progressoBuddy.award(acao, agora, recompensa)) return;

    progressoBuddySujo = true;
    progressoBuddyPendenteNoSD = true;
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

    static uint32_t ultimaTentativaProgressoSD = 0;
    if (progressoBuddyPendenteNoSD &&
        (!ultimaTentativaProgressoSD ||
         agora - ultimaTentativaProgressoSD >= 30000UL)) {
        ultimaTentativaProgressoSD = agora;
        progressoBuddyPendenteNoSD = !armazenamentoProgressoSD.save(
            snapshotProgressoBuddy());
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

void desenharMoldura(const char* titulo) {
    systemSettings.theme().frame(titulo);
}

void desenharRodape(const char* texto) {
    M5Cardputer.Display.setTextColor(systemSettings.theme().accent(), BLACK);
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
        tituloEventoAgendaAtual = "";
        proximaFalaEm = agora;
        return true;
    }

    const bool mudou = !eventoAgendaEmCurso ||
                       titulo != tituloEventoAgendaAtual;
    eventoAgendaEmCurso = true;
    if (mudou) {
        tituloEventoAgendaAtual = titulo;
        if (stateMachine.getEstado() == TELA_PRINCIPAL &&
            !spotifyPlayback.isPlaying()) {
            escolherFace(FACE_CURIOSO);
        }
    }
    return mudou;
}

bool atualizarMensagemSpotifyHome(uint32_t agora) {
    const bool reproduzindo =
        stateMachine.getEstado() == TELA_PRINCIPAL &&
        spotifyPlayback.isPlaying() && spotifyPlayback.trackName().length();
    if (!reproduzindo) {
        if (!rodizioSpotifyHomeAtivo) return false;
        rodizioSpotifyHomeAtivo = false;
        ultimaFaixaSpotifyNoHome = "";
        proximaMensagemSpotifyHome = 0;
        falaVisivel = false;
        proximaFalaEm = agora;
        return true;
    }

    const String uri = spotifyPlayback.trackUri();
    if (!rodizioSpotifyHomeAtivo || uri != ultimaFaixaSpotifyNoHome) {
        rodizioSpotifyHomeAtivo = true;
        ultimaFaixaSpotifyNoHome = uri;
        etapaMensagemSpotifyHome = 0;
        proximaMensagemSpotifyHome = 0;
    }
    if (proximaMensagemSpotifyHome &&
        static_cast<int32_t>(agora - proximaMensagemSpotifyHome) < 0) {
        return false;
    }

    if (etapaMensagemSpotifyHome == 0 || etapaMensagemSpotifyHome == 2) {
        mensagemSpotifyInicio = spotifyPlayback.artistName();
        if (mensagemSpotifyInicio.length()) mensagemSpotifyInicio += " - ";
        mensagemSpotifyInicio += spotifyPlayback.trackName();
        mensagemAtual = mensagemSpotifyInicio.c_str();
    } else {
        mensagemAtual = seletorFrases.choose(
            PHRASES_MUSIC, static_cast<uint32_t>(random(0, 1000000)));
    }
    falaVisivel = true;
    sumirFalaEm = agora + 8000UL;
    proximaMensagemSpotifyHome = agora + 7000UL;
    etapaMensagemSpotifyHome = (etapaMensagemSpotifyHome + 1) % 4;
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
    humorBuddy.observe(BUDDY_MOOD_FOCUS_COMPLETED, millis());
    concederXp(BUDDY_ACTION_POMODORO, millis());
    const FaceReaction reacao = humorBuddy.reaction(millis());
    if (stateMachine.getEstado() == TELA_PRINCIPAL) {
        escolherReacao(reacao, PHRASES_POMODORO);
        renderizarTela();
    } else {
        registrarReacaoApp(reacao, PHRASES_POMODORO);
    }
}

void atualizarProgressoAfinador() {
    if (NativeApps::tunerSuccessCount == afinacoesConfirmadasVistas) return;
    afinacoesConfirmadasVistas = NativeApps::tunerSuccessCount;
    humorBuddy.observe(BUDDY_MOOD_TUNER_SUCCESS, millis());
    concederXp(BUDDY_ACTION_TUNER, millis());
    const FaceReaction reacao = humorBuddy.reaction(millis());
    if (stateMachine.getEstado() == TELA_PRINCIPAL) {
        escolherReacao(reacao, PHRASES_MUSIC);
        renderizarTela();
    } else {
        registrarReacaoApp(reacao, PHRASES_MUSIC);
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
    if (!routineSettings.enabled(ROUTINE_TIME_GREETINGS)) return;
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
    if (!routineSettings.enabled(ROUTINE_CALENDAR)) return;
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
    humorBuddy.observe(BUDDY_MOOD_CALENDAR_REMINDER, agoraMs);
    solicitarSomNotificacao(ARPEGGIO_AGENDA, somAgendaPendente, agoraMs);
    if (stateMachine.getEstado() == TELA_PRINCIPAL &&
        spotifyPlayback.isPlaying()) {
        proximaMensagemSpotifyHome = 0;
    }
    mostrarAvisoBuddy("AGENDA", marcoTexto + " MIN", YELLOW, 5000UL);
    escolherFace(humorBuddy.reaction(agoraMs));
    if (stateMachine.getEstado() == TELA_PRINCIPAL) {
        renderizarTela();
    } else {
        reacaoAppPendente = true;
        grupoReacaoAppPendente = PHRASES_INTERACTION;
    }
}

void processarResultadoInternet(bool disponivel, uint32_t verificadoEm) {
    const uint32_t agora = millis();
    if (!verificadoEm || agora - verificadoEm > 10UL * 60UL * 1000UL) return;

    if (disponivel) {
        falhasInternetConsecutivas = 0;
        if (internetDisponibilidadeConhecida && !internetEstaDisponivel) {
            internetEstaDisponivel = true;
            internetDisponibilidadeConhecida = true;
            if (!routineSettings.enabled(ROUTINE_NETWORK_ALERTS)) return;
            humorBuddy.observe(BUDDY_MOOD_CONNECTION_RESTORED, agora);
            mostrarAvisoBuddy("REDE", "ONLINE", GREEN);
            const FaceReaction reacao = humorBuddy.reaction(agora);
            if (stateMachine.getEstado() == TELA_PRINCIPAL) {
                escolherReacao(reacao, PHRASES_INTERNET_UP);
                renderizarTela();
            } else {
                registrarReacaoApp(reacao, PHRASES_INTERNET_UP);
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
    if (!routineSettings.enabled(ROUTINE_NETWORK_ALERTS)) return;
    humorBuddy.observe(BUDDY_MOOD_CONNECTION_LOST, agora);
    mostrarAvisoBuddy("REDE", "OFFLINE", RED);
    const FaceReaction reacao = humorBuddy.reaction(agora);
    if (stateMachine.getEstado() == TELA_PRINCIPAL) {
        escolherReacao(reacao, PHRASES_INTERNET_DOWN);
        renderizarTela();
    } else {
        registrarReacaoApp(reacao, PHRASES_INTERNET_DOWN);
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

void desenharMascaraFaceAmpliada(int x, int y, const uint8_t* bitmap,
                                 const uint8_t* fillMask,
                                 bool desenharPreenchimento,
                                 uint16_t color) {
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
                ativo = desenharPreenchimento
                    ? fillMask[bit] == FACE_FILL_SELECTED
                    : faceBitmapPixelSet(bitmap, bit);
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

void desenharBitmapAmpliado(int x, int y, const uint8_t* bitmap,
                            uint16_t color, bool preenchido) {
    if (!preenchido) {
        desenharMascaraFaceAmpliada(
            x, y, bitmap, nullptr, false, color);
        return;
    }

    static uint8_t estadoPreenchimento[
        MADBIT_FACE_WIDTH * MADBIT_FACE_HEIGHT];
    static uint16_t filaPreenchimento[
        MADBIT_FACE_WIDTH * MADBIT_FACE_HEIGHT];
    const uint16_t pixelsPreenchidos = buildFaceFillMask(
        bitmap, MADBIT_FACE_WIDTH, MADBIT_FACE_HEIGHT,
        estadoPreenchimento, filaPreenchimento);
    if (pixelsPreenchidos) {
        desenharMascaraFaceAmpliada(
            x, y, nullptr, estadoPreenchimento, true, color);
    }
    desenharMascaraFaceAmpliada(x, y, bitmap, nullptr, false, BLACK);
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
        M5Cardputer.Display.drawCenterString(trecho, 120, linha == 0 ? 116 : 126);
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

void desenharIconeClimaHero(int x, int y, WeatherIcon icon, uint32_t agora) {
    const int fase = (agora / 260UL) % 4;
    M5Cardputer.Display.fillRoundRect(x - 4, y - 3, 40, 38, 8, 0x1082);
    uint16_t nuvem = UiTheme::color565(170, 184, 199);
    uint16_t gota = UiTheme::color565(55, 174, 255);
    if (icon == WEATHER_ICON_SUN) {
        const int ajuste = fase & 1;
        const int cx = x + 16, cy = y + 15;
        M5Cardputer.Display.fillCircle(cx, cy, 8, UiTheme::color565(255, 194, 45));
        M5Cardputer.Display.drawFastHLine(cx - 15 - ajuste, cy, 5, UiTheme::color565(255, 145, 35));
        M5Cardputer.Display.drawFastHLine(cx + 11, cy, 5 + ajuste, UiTheme::color565(255, 145, 35));
        M5Cardputer.Display.drawFastVLine(cx, cy - 15 - ajuste, 5, UiTheme::color565(255, 145, 35));
        M5Cardputer.Display.drawFastVLine(cx, cy + 11, 5 + ajuste, UiTheme::color565(255, 145, 35));
        M5Cardputer.Display.drawLine(cx - 12, cy - 12, cx - 9, cy - 9, UiTheme::color565(255, 145, 35));
        M5Cardputer.Display.drawLine(cx + 9, cy + 9, cx + 12, cy + 12, UiTheme::color565(255, 145, 35));
        return;
    }
    if (icon == WEATHER_ICON_MOON) {
        M5Cardputer.Display.fillCircle(x + 17, y + 15, 11, UiTheme::color565(105, 184, 255));
        M5Cardputer.Display.fillCircle(x + 23, y + 10, 10, 0x1082);
        M5Cardputer.Display.drawPixel(x + 8, y + 5, WHITE);
        M5Cardputer.Display.drawPixel(x + 28, y + 25, WHITE);
        return;
    }
    if (icon == WEATHER_ICON_PARTLY_CLOUDY)
        M5Cardputer.Display.fillCircle(x + 14, y + 12, 7, UiTheme::color565(255, 194, 45));
    if (icon == WEATHER_ICON_SNOW) nuvem = UiTheme::color565(165, 211, 235);
    if (icon == WEATHER_ICON_RAIN || icon == WEATHER_ICON_THUNDER)
        nuvem = UiTheme::color565(118, 145, 173);
    M5Cardputer.Display.fillCircle(x + 12, y + 17, 7, nuvem);
    M5Cardputer.Display.fillCircle(x + 20, y + 13, 9, nuvem);
    M5Cardputer.Display.fillCircle(x + 28, y + 17, 6, nuvem);
    M5Cardputer.Display.fillRoundRect(x + 8, y + 16, 23, 9, 4, nuvem);
    if (icon == WEATHER_ICON_RAIN) {
        for (int i = 0; i < 3; ++i) {
            const int dx = 11 + i * 9;
            const int dy = 28 + ((i + fase) % 2) * 3;
            M5Cardputer.Display.drawLine(x + dx, y + dy, x + dx - 2, y + dy + 4, gota);
        }
    } else if (icon == WEATHER_ICON_SNOW) {
        for (int i = 0; i < 3; ++i) {
            const int sx = x + 11 + i * 9;
            const int sy = y + 30 + ((i + fase) % 2) * 2;
            M5Cardputer.Display.drawFastHLine(sx - 2, sy, 5, WHITE);
            M5Cardputer.Display.drawFastVLine(sx, sy - 2, 5, WHITE);
        }
    } else if (icon == WEATHER_ICON_THUNDER) {
        M5Cardputer.Display.drawLine(x + 21, y + 23, x + 16, y + 30, UiTheme::color565(255, 210, 52));
        M5Cardputer.Display.drawLine(x + 16, y + 30, x + 21, y + 30, UiTheme::color565(255, 210, 52));
        M5Cardputer.Display.drawLine(x + 21, y + 30, x + 18, y + 35, UiTheme::color565(255, 210, 52));
    } else if (icon == WEATHER_ICON_FOG) {
        M5Cardputer.Display.drawFastHLine(x + 6, y + 28, 24, UiTheme::color565(122, 168, 188));
        M5Cardputer.Display.drawFastHLine(x + 10, y + 32, 17, UiTheme::color565(122, 168, 188));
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
    M5Cardputer.Display.fillRoundRect(190, 69, 48, 31, 5, 0x1082);
    M5Cardputer.Display.drawRoundRect(190, 69, 48, 31, 5, avisoBuddyCor);
    M5Cardputer.Display.setTextColor(avisoBuddyCor, 0x1082);
    M5Cardputer.Display.drawCenterString(avisoBuddyTitulo, 214, 74);
    M5Cardputer.Display.setTextColor(WHITE, 0x1082);
    M5Cardputer.Display.drawCenterString(avisoBuddyDetalhe, 214, 87);
}

void desenharProgressoBuddy() {
    char nivel[8];
    snprintf(nivel, sizeof(nivel), "LV %u", progressoBuddy.level());
    M5Cardputer.Display.fillRoundRect(195, 30, 41, 36, 5, 0x1082);
    M5Cardputer.Display.drawRoundRect(195, 30, 41, 36, 5,
                                      systemSettings.theme().secondary());
    M5Cardputer.Display.setTextColor(systemSettings.theme().accent(), 0x1082);
    M5Cardputer.Display.drawCenterString(nivel, 215, 37);
    M5Cardputer.Display.drawRoundRect(199, 53, 33, 6, 2, DARKGREY);
    const uint16_t total = progressoBuddy.xpRequiredForNextLevel();
    if (total) {
        const int preenchido =
            static_cast<int>(progressoBuddy.xp()) * 34 / total;
        M5Cardputer.Display.fillRoundRect(200, 54, preenchido, 4, 2,
                                          systemSettings.theme().accent());
    }
}

void desenharRelogioInicio() {
    M5Cardputer.Display.fillRoundRect(4, 30, 40, 36, 5, 0x1082);
    M5Cardputer.Display.drawRoundRect(4, 30, 40, 36, 5,
                                      systemSettings.theme().secondary());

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
    M5Cardputer.Display.setTextColor(systemSettings.theme().accent(), 0x1082);
    M5Cardputer.Display.drawCenterString(hora, 24, 37);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(WHITE, 0x1082);
    M5Cardputer.Display.drawCenterString(dia, 24, 51);
}

void atualizarRelogioInicio() {
    if (stateMachine.getEstado() != TELA_PRINCIPAL) return;
    const time_t agora = time(nullptr);
    const int64_t minuto = agora >= 1700000000
                               ? static_cast<int64_t>(agora) / 60
                               : -1;
    if (minuto != minutoRelogioInicioExibido) desenharRelogioInicio();
}

void renderizarInicio() {
    if (!telaInicioInicializada) {
        M5Cardputer.Display.fillScreen(BLACK);
        telaInicioInicializada = true;
    }
    M5Cardputer.Display.fillRect(0, 0, 240, 20, BLACK);
    const uint16_t acento = systemSettings.theme().accent();
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(
        wifiSettings.status() == WL_CONNECTED ? acento : DARKGREY, BLACK);
    M5Cardputer.Display.drawRightString(
        wifiSettings.status() == WL_CONNECTED ? "WIFI" : "OFF", 236, 5);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(acento, BLACK);
    if (weatherDisplay.hasTemperature()) {
        char temperatura[8];
        snprintf(temperatura, sizeof(temperatura), "%dC", weatherDisplay.temperature());
        desenharIconeClima(4, 1, weatherDisplay.icon());
        M5Cardputer.Display.drawString(temperatura, 24, 5);
    } else {
        M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
        M5Cardputer.Display.drawString("--C", 24, 5);
    }

    M5Cardputer.Display.drawFastVLine(50, 3, 12, 0x2945);
    if (routineSettings.enabled(ROUTINE_CALENDAR) &&
        googleCalendar.fetched()) {
        String descricao = googleCalendar.activeEventMessage();
        if (!descricao.length()) {
            const time_t agora = time(nullptr);
            if (agora >= 1700000000) {
                const int64_t agoraMs = static_cast<int64_t>(agora) * 1000LL;
                const GoogleCalendar::Event* proximoEvento = nullptr;
                for (uint8_t i = 0; i < googleCalendar.eventCount(); ++i) {
                    const GoogleCalendar::Event& evento = googleCalendar.eventAt(i);
                    if (evento.start > agoraMs &&
                        (!proximoEvento || evento.start < proximoEvento->start)) {
                        proximoEvento = &evento;
                    }
                }
                if (proximoEvento)
                    descricao = proximoEvento->time + " " + proximoEvento->title;
            }
        }
        if (descricao.length() > 21)
            descricao = descricao.substring(0, 18) + "...";
        if (descricao.length()) {
            M5Cardputer.Display.setTextColor(
                systemSettings.theme().secondary(), BLACK);
            M5Cardputer.Display.drawCenterString(descricao, 115, 5);
        }
    }
    M5Cardputer.Display.drawFastVLine(184, 3, 12, 0x2945);
    if (routineSettings.enabled(ROUTINE_CALENDAR) &&
        googleCalendar.hasRelevantEvents()) {
        desenharSino(187, 1);
    }
    desenharRelogioInicio();
    M5Cardputer.Display.fillRect(
        HOME_BUDDY_X, HOME_BUDDY_Y,
        MADBIT_FACE_WIDTH * 3 / 2, MADBIT_FACE_HEIGHT * 3 / 2, BLACK);
    M5Cardputer.Display.fillRect(190, 69, 48, 31, BLACK);
    const FaceReaction reacaoVisual = carinhoAtivo
                                          ? FACE_MUSICA
                                          : reacaoAtual;
    const uint8_t variacaoVisual = carinhoAtivo
                                       ? (carinhoForte ? 1 : 0)
                                       : variacaoAtual;
    const uint8_t* rosto = bitmapDaReacao(reacaoVisual, variacaoVisual);
    desenharBitmapAmpliado(HOME_BUDDY_X, HOME_BUDDY_Y, rosto,
                           systemSettings.buddyColor(),
                           systemSettings.buddyFilled());
    if (carinhoAtivo) desenharRostoCarinho();
    desenharProgressoBuddy();
    desenharAvisoBuddy();
    M5Cardputer.Display.fillRect(0, 114, 240, 21, BLACK);
    desenharFraseInicio();
}

void renderizarPrevisaoClima() {
    NativeApps::frame("PREVISAO DO TEMPO");

    String cidade = weatherSettings.city();
    if (cidade.length() > 17) cidade = cidade.substring(0, 14) + "...";
    M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
    M5Cardputer.Display.drawRightString(cidade, 232, 8);

    if (weatherDisplay.hasTemperature()) {
        M5Cardputer.Display.fillRoundRect(7, 27, 226, 40, 8,
                                           systemSettings.theme().panel());
        desenharIconeClimaHero(14, 29, weatherDisplay.icon(), millis());
        M5Cardputer.Display.setTextColor(systemSettings.theme().accent(), BLACK);
        M5Cardputer.Display.drawString("AGORA", 62, 29);
        const int temperatura = weatherDisplay.temperature();
        const uint16_t corTemperatura = temperatura <= 8
            ? UiTheme::color565(75, 180, 255)
            : temperatura >= 30 ? UiTheme::color565(255, 174, 55) : WHITE;
        M5Cardputer.Display.setTextColor(corTemperatura, BLACK);
        M5Cardputer.Display.setTextSize(2);
        M5Cardputer.Display.drawString(
            String(temperatura) + "C", 62, 40);
        M5Cardputer.Display.setTextSize(1);
        M5Cardputer.Display.setTextColor(WHITE, BLACK);
        M5Cardputer.Display.drawString(
            weatherDescriptionPt(weatherDisplay.icon()), 112, 48);
    } else {
        M5Cardputer.Display.setTextColor(WHITE, BLACK);
        M5Cardputer.Display.drawCenterString(
            WiFi.status() == WL_CONNECTED ? "Aguardando clima" : "Wi-Fi desconectado", 120, 37);
        M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
        M5Cardputer.Display.drawCenterString(
            weatherDisplay.statusText(WiFi.status() == WL_CONNECTED), 120, 51);
    }

    M5Cardputer.Display.drawFastHLine(8, 71, 224, 0x2945);
    if (!weatherDisplay.forecastCount()) {
        M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
        M5Cardputer.Display.drawCenterString(
            "Previsao de 5 dias indisponivel", 120, 91);
    } else {
        for (uint8_t i = 0; i < WEATHER_FORECAST_DAYS; ++i) {
            const int centro = 24 + i * 48;
            const WeatherForecastDay* dia = weatherDisplay.forecastDay(i);
            if (!dia) continue;

            M5Cardputer.Display.setTextColor(
                i == 0 ? systemSettings.theme().accent() : WHITE, BLACK);
            M5Cardputer.Display.drawCenterString(
                i == 0 ? "HOJE" : weatherWeekdayLabel(dia->weekday),
                centro, 73);
            desenharIconeClima(centro - 8, 83, dia->icon);

            char maxima[12];
            char minima[12];
            snprintf(maxima, sizeof(maxima), "MAX %d", dia->maximumC);
            snprintf(minima, sizeof(minima), "MIN %d", dia->minimumC);
            M5Cardputer.Display.setTextColor(WHITE, BLACK);
            M5Cardputer.Display.drawCenterString(maxima, centro, 102);
            M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
            M5Cardputer.Display.drawCenterString(minima, centro, 113);
        }
    }

    NativeApps::drawPanelFooter(", / : telas  `: Buddy");
    NativeApps::drawPanelPageIndicator(2);
}

void desenharIconeMenu(char icone, int x, int y, uint16_t cor) {
    switch (icone) {
        case 'A':
            M5Cardputer.Display.fillRoundRect(x, y, 5, 5, 1, cor);
            M5Cardputer.Display.fillRoundRect(x + 8, y, 5, 5, 1, cor);
            M5Cardputer.Display.fillRoundRect(x, y + 8, 5, 5, 1, cor);
            M5Cardputer.Display.fillRoundRect(x + 8, y + 8, 5, 5, 1, cor);
            break;
        case 'S':
            M5Cardputer.Display.drawCircle(x + 7, y + 7, 5, cor);
            M5Cardputer.Display.fillCircle(x + 7, y + 7, 2, cor);
            M5Cardputer.Display.drawFastHLine(x + 1, y + 7, 3, cor);
            M5Cardputer.Display.drawFastHLine(x + 10, y + 7, 3, cor);
            M5Cardputer.Display.drawFastVLine(x + 7, y + 1, 3, cor);
            M5Cardputer.Display.drawFastVLine(x + 7, y + 10, 3, cor);
            break;
        case 'P':
            M5Cardputer.Display.drawFastVLine(x + 1, y + 4, 9, cor);
            M5Cardputer.Display.drawFastHLine(x + 1, y + 12, 12, cor);
            M5Cardputer.Display.fillRect(x + 3, y + 8, 2, 4, cor);
            M5Cardputer.Display.fillRect(x + 7, y + 5, 2, 7, cor);
            M5Cardputer.Display.fillRect(x + 11, y + 2, 2, 10, cor);
            break;
        case 'O':
            M5Cardputer.Display.drawCircle(x + 7, y + 8, 6, cor);
            M5Cardputer.Display.drawFastHLine(x + 5, y, 5, cor);
            M5Cardputer.Display.drawLine(x + 7, y + 8, x + 7, y + 4, cor);
            M5Cardputer.Display.drawLine(x + 7, y + 8, x + 10, y + 9, cor);
            break;
        case 'C':
            M5Cardputer.Display.drawRoundRect(x, y + 1, 14, 12, 2, cor);
            M5Cardputer.Display.drawFastHLine(x + 1, y + 5, 12, cor);
            M5Cardputer.Display.drawFastVLine(x + 4, y, 4, cor);
            M5Cardputer.Display.drawFastVLine(x + 10, y, 4, cor);
            M5Cardputer.Display.fillCircle(x + 4, y + 9, 1, cor);
            M5Cardputer.Display.fillCircle(x + 9, y + 9, 1, cor);
            break;
        case 'T':
            M5Cardputer.Display.drawRoundRect(x, y + 1, 6, 6, 1, cor);
            M5Cardputer.Display.drawLine(x + 1, y + 4, x + 3, y + 6, cor);
            M5Cardputer.Display.drawLine(x + 3, y + 6, x + 6, y + 2, cor);
            M5Cardputer.Display.drawFastHLine(x + 8, y + 3, 6, cor);
            M5Cardputer.Display.drawFastHLine(x + 8, y + 7, 6, cor);
            M5Cardputer.Display.drawFastHLine(x + 1, y + 11, 13, cor);
            break;
        case 'M':
            M5Cardputer.Display.drawFastVLine(x + 9, y + 1, 10, cor);
            M5Cardputer.Display.drawFastHLine(x + 9, y + 1, 4, cor);
            M5Cardputer.Display.drawLine(x + 9, y + 3, x + 4, y + 5, cor);
            M5Cardputer.Display.fillCircle(x + 3, y + 10, 3, cor);
            M5Cardputer.Display.fillCircle(x + 9, y + 9, 3, cor);
            break;
        case 'R':
            M5Cardputer.Display.drawLine(x + 7, y, x + 13, y + 7, cor);
            M5Cardputer.Display.drawLine(x + 13, y + 7, x + 7, y + 14, cor);
            M5Cardputer.Display.drawLine(x + 7, y + 14, x, y + 7, cor);
            M5Cardputer.Display.drawLine(x, y + 7, x + 7, y, cor);
            M5Cardputer.Display.fillCircle(x + 7, y + 7, 2, cor);
            break;
        case 'G':
            M5Cardputer.Display.drawFastVLine(x + 7, y + 2, 10, cor);
            M5Cardputer.Display.drawLine(x + 7, y + 2, x + 2, y + 6, cor);
            M5Cardputer.Display.drawLine(x + 7, y + 2, x + 12, y + 6, cor);
            M5Cardputer.Display.drawCircle(x + 2, y + 7, 2, cor);
            M5Cardputer.Display.drawCircle(x + 12, y + 7, 2, cor);
            M5Cardputer.Display.drawFastHLine(x + 4, y + 12, 7, cor);
            break;
        case 'N':
            M5Cardputer.Display.drawFastVLine(x + 1, y + 5, 4, cor);
            M5Cardputer.Display.drawFastVLine(x + 4, y + 2, 10, cor);
            M5Cardputer.Display.drawFastVLine(x + 7, y, 14, cor);
            M5Cardputer.Display.drawFastVLine(x + 10, y + 3, 8, cor);
            M5Cardputer.Display.drawFastVLine(x + 13, y + 5, 4, cor);
            break;
        case 'V':
            M5Cardputer.Display.drawRoundRect(x, y + 3, 14, 9, 2, cor);
            M5Cardputer.Display.drawLine(x + 4, y + 2, x + 7, y, cor);
            M5Cardputer.Display.drawLine(x + 7, y, x + 10, y + 2, cor);
            M5Cardputer.Display.drawFastHLine(x + 4, y + 13, 6, cor);
            break;
        case 'W':
            M5Cardputer.Display.fillRect(x + 1, y + 9, 3, 4, cor);
            M5Cardputer.Display.fillRect(x + 6, y + 5, 3, 8, cor);
            M5Cardputer.Display.fillRect(x + 11, y + 1, 3, 12, cor);
            break;
        case 'Q':
            M5Cardputer.Display.drawRect(x, y, 6, 6, cor);
            M5Cardputer.Display.fillRect(x + 2, y + 2, 2, 2, cor);
            M5Cardputer.Display.drawRect(x + 8, y, 6, 6, cor);
            M5Cardputer.Display.fillRect(x + 10, y + 2, 2, 2, cor);
            M5Cardputer.Display.drawRect(x, y + 8, 6, 6, cor);
            M5Cardputer.Display.fillRect(x + 2, y + 10, 2, 2, cor);
            M5Cardputer.Display.fillRect(x + 9, y + 9, 2, 2, cor);
            M5Cardputer.Display.fillRect(x + 12, y + 12, 2, 2, cor);
            break;
        case 'D':
            M5Cardputer.Display.drawCircle(x + 7, y + 7, 6, cor);
            M5Cardputer.Display.drawLine(x + 7, y + 7, x + 11, y + 3, cor);
            M5Cardputer.Display.fillCircle(x + 7, y + 7, 1, cor);
            break;
        default:
            M5Cardputer.Display.drawCircle(x + 7, y + 7, 5, cor);
            break;
    }
}

void renderizarMenu() {
    desenharMoldura(stateMachine.tituloMenu());
    const int selecionadaAgora = stateMachine.getOpcaoSelecionada();
    const int total = stateMachine.quantidadeOpcoesMenu();
    const int linhasVisiveis = 4;
    const int inicio = min(max(0, selecionadaAgora - 1),
                           max(0, total - linhasVisiveis));
    const int fim = min(inicio + linhasVisiveis, total);
    const bool launcher = total <= 3;
    const int altura = launcher ? 24 : 20;
    const int passo = launcher ? 29 : 22;
    const int topo = launcher ? 28 : 25;
    for (int i = inicio; i < fim; ++i) {
        const int y = topo + (i - inicio) * passo;
        const bool selecionada = i == selecionadaAgora;
        const uint16_t fundo = selecionada
            ? systemSettings.theme().accent() : systemSettings.theme().panel();
        const uint16_t corIcone = selecionada
            ? BLACK : systemSettings.theme().accent();
        M5Cardputer.Display.fillRoundRect(8, y, 224, altura, 6, fundo);
        if (!selecionada)
            M5Cardputer.Display.drawRoundRect(8, y, 224, altura, 6, 0x2945);
        desenharIconeMenu(stateMachine.iconeOpcaoMenu(i), 15,
                          y + (altura - 14) / 2, corIcone);
        M5Cardputer.Display.setTextColor(selecionada ? BLACK : WHITE,
                                         fundo);
        M5Cardputer.Display.drawString(stateMachine.nomeOpcaoMenu(i),
                                       38, y + (altura - 8) / 2);
        M5Cardputer.Display.setTextColor(selecionada ? BLACK : systemSettings.theme().accent(), fundo);
        M5Cardputer.Display.drawRightString(selecionada ? ">" : "+",
                                             224, y + (altura - 8) / 2);
    }
    M5Cardputer.Display.setTextColor(systemSettings.theme().secondary(), BLACK);
    M5Cardputer.Display.drawRightString(
        String(selecionadaAgora + 1) + "/" + String(total), 231, 8);
    M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
    M5Cardputer.Display.drawString(
        stateMachine.nivelAtualMenu() == 0
            ? ";/.: escolher  ENTER: abrir  `: fechar"
            : ";/.: escolher  ENTER: abrir  `: voltar",
        12, 121);
}

void desenharNavegacaoStatus() {
    M5Cardputer.Display.setTextColor(systemSettings.theme().accent(), BLACK);
    M5Cardputer.Display.drawCenterString(paginaStatusSelecionada == 2
        ? ";/. lista   ,/ telas   ESC voltar"
        : ", /: trocar tela   ESC: voltar", 120, 117);
    M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
    M5Cardputer.Display.drawRightString(
        String(paginaStatusSelecionada + 1) + "/3", 228, 9);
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
    M5Cardputer.Display.drawString(linha, 16, 27);

    const uint32_t uptimeSegundos = millis() / 1000UL;
    const uint32_t dias = uptimeSegundos / 86400UL;
    const uint32_t horas = (uptimeSegundos / 3600UL) % 24UL;
    const uint32_t minutos = (uptimeSegundos / 60UL) % 60UL;
    snprintf(linha, sizeof(linha), "Uptime: %lu d %02lu:%02lu",
             static_cast<unsigned long>(dias),
             static_cast<unsigned long>(horas),
             static_cast<unsigned long>(minutos));
    M5Cardputer.Display.drawString(linha, 16, 38);

    snprintf(linha, sizeof(linha), "Heap livre: %lu KB",
             static_cast<unsigned long>(ESP.getFreeHeap() / 1024UL));
    M5Cardputer.Display.drawString(linha, 16, 49);

    snprintf(linha, sizeof(linha), "CPU: %u MHz",
             static_cast<unsigned int>(ESP.getCpuFreqMHz()));
    M5Cardputer.Display.drawString(linha, 16, 60);
    if (WiFi.status() == WL_CONNECTED) {
        snprintf(linha, sizeof(linha), "Wi-Fi: %d dBm  %s",
                 WiFi.RSSI(), WiFi.localIP().toString().c_str());
    } else {
        snprintf(linha, sizeof(linha), "Wi-Fi: desconectado");
    }
    M5Cardputer.Display.drawString(linha, 16, 71);
    String internetStatus = !internetDisponibilidadeConhecida
        ? "Internet: aguardando" : internetEstaDisponivel
            ? "Internet: disponivel" : "Internet: sem resposta";
    M5Cardputer.Display.drawString(internetStatus, 16, 82);
    M5Cardputer.Display.drawString(
        String("Firmware: ") + MADBIT_FIRMWARE_VERSION, 16, 93);
    snprintf(linha, sizeof(linha), "SD:%s Foco:%lu Agenda:%ud",
             armazenamentoProgressoSD.available() ? "OK" : "--",
             static_cast<unsigned long>(pomodorosSalvos),
             static_cast<unsigned int>(diasAgendaSalvos));
    M5Cardputer.Display.drawString(linha, 16, 104);
    desenharNavegacaoStatus();
}

void renderizarStatusXp() {
    desenharMoldura("STATUS / XP");
    M5Cardputer.Display.setTextColor(systemSettings.theme().accent(), BLACK);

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
    char musica[32];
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
    snprintf(musica, sizeof(musica), "Musica +2: %lu",
             static_cast<unsigned long>(
                 progressoBuddy.actionCount(BUDDY_ACTION_MUSIC)));
    M5Cardputer.Display.drawString(carinho, 16, 73);
    M5Cardputer.Display.drawString(foco, 126, 73);
    M5Cardputer.Display.drawString(tarefas, 16, 89);
    M5Cardputer.Display.drawString(afinador, 126, 89);
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    M5Cardputer.Display.drawString(musica, 16, 104);
    desenharNavegacaoStatus();
}

void renderizarStatusConquistas() {
    desenharMoldura("STATUS / CONQUISTAS");
    M5Cardputer.Display.setTextColor(systemSettings.theme().accent(), BLACK);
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

void renderizarStatus() {
    switch (paginaStatusSelecionada) {
        case 1: renderizarStatusXp(); break;
        case 2: renderizarStatusConquistas(); break;
        default:
            paginaStatusSelecionada = 0;
            renderizarStatusDiagnostico();
            break;
    }
}

void renderizarConfiguracoes() {
    desenharMoldura("CONFIGURACOES");
    M5Cardputer.Display.setTextSize(1);
    const char* const categories[] = {
        "Rede", "Sistema", "Aplicativos", "Rotinas"
    };
    for (uint8_t row = 0; row < 4; ++row) {
        const int y = 30 + row * 19;
        const bool selected = row == categoriaConfiguracoesSelecionada;
        const uint16_t fundo = selected ? systemSettings.theme().accent()
                                        : systemSettings.theme().panel();
        M5Cardputer.Display.fillRoundRect(8, y, 224, 17, 5, fundo);
        if (!selected) M5Cardputer.Display.drawRoundRect(8, y, 224, 17, 5, 0x2945);
        M5Cardputer.Display.setTextColor(selected ? BLACK : WHITE, fundo);
        M5Cardputer.Display.drawString(categories[row], 17, y + 5);
        M5Cardputer.Display.setTextColor(selected ? BLACK : systemSettings.theme().accent(), fundo);
        M5Cardputer.Display.drawRightString(selected ? ">" : "+", 222, y + 5);
    }
    M5Cardputer.Display.setTextColor(systemSettings.theme().accent(), BLACK);
    M5Cardputer.Display.drawString(";/.: navegar  ENTER: abrir", 12, 117);
}

void renderizarConfiguracoesApps() {
    desenharMoldura("APLICATIVOS");
    M5Cardputer.Display.setTextSize(1);
    const char* const apps[] = {"Clima", "Google Agenda"};
    for (uint8_t row = 0; row < 2; ++row) {
        const int y = 39 + row * 30;
        const bool selected = row == categoriaAppsSelecionada;
        const uint16_t fundo = selected ? systemSettings.theme().accent()
                                        : systemSettings.theme().panel();
        M5Cardputer.Display.fillRoundRect(8, y, 224, 22, 6, fundo);
        if (!selected) M5Cardputer.Display.drawRoundRect(8, y, 224, 22, 6, 0x2945);
        M5Cardputer.Display.setTextColor(selected ? BLACK : WHITE, fundo);
        M5Cardputer.Display.drawString(apps[row], 18, y + 7);
        M5Cardputer.Display.setTextColor(selected ? BLACK : systemSettings.theme().accent(), fundo);
        M5Cardputer.Display.drawRightString(selected ? ">" : "+", 222, y + 7);
    }
    M5Cardputer.Display.setTextColor(systemSettings.theme().accent(), BLACK);
    M5Cardputer.Display.drawString(";/.: navegar  ENTER: abrir", 12, 117);
}

bool telaDeConfiguracoes(EstadoTela tela) {
    return tela == TELA_CONFIGURACOES || tela == TELA_CONFIG_REDE ||
           tela == TELA_CONFIG_SISTEMA || tela == TELA_CONFIG_APPS ||
           tela == TELA_CONFIG_CLIMA || tela == TELA_AGENDA ||
           tela == TELA_CONFIG_ROTINAS;
}

void renderizarAgenda() {
    const bool configurada = String(GOOGLE_CALENDAR_ENDPOINT).length() &&
                             String(GOOGLE_CALENDAR_KEY).length();
    calendarSettings.draw(googleCalendar.statusMessage(
        routineSettings.enabled(ROUTINE_CALENDAR),
        wifiSettings.status() == WL_CONNECTED,
        configurada), systemSettings.theme());
}

void renderizarEventosHoje() {
    desenharMoldura("EVENTOS DE HOJE");
    if (!routineSettings.enabled(ROUTINE_CALENDAR)) {
        M5Cardputer.Display.fillRoundRect(8, 34, 224, 42, 8,
                                           systemSettings.theme().panel());
        M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
        M5Cardputer.Display.drawCenterString("Agenda desativada", 120, 50);
    } else if (!googleCalendar.fetched()) {
        M5Cardputer.Display.fillRoundRect(8, 34, 224, 42, 8,
                                           systemSettings.theme().panel());
        M5Cardputer.Display.setTextColor(WHITE, BLACK);
        String status = googleCalendar.statusMessage(
            routineSettings.enabled(ROUTINE_CALENDAR),
            wifiSettings.status() == WL_CONNECTED,
            String(GOOGLE_CALENDAR_ENDPOINT).length() &&
                String(GOOGLE_CALENDAR_KEY).length());
        if (status.length() > 30) status = status.substring(0, 27) + "...";
        M5Cardputer.Display.drawCenterString(status, 120, 50);
    } else if (!googleCalendar.eventCount()) {
        M5Cardputer.Display.fillRoundRect(8, 34, 224, 42, 8,
                                           systemSettings.theme().panel());
        M5Cardputer.Display.setTextColor(systemSettings.theme().accent(), BLACK);
        M5Cardputer.Display.drawCenterString("Nenhum evento hoje", 120, 50);
    } else {
        const uint8_t count = googleCalendar.eventCount();
        if (indiceEventoVisivel >= count) indiceEventoVisivel = count - 1;
        for (uint8_t row = 0; row < 5 && indiceEventoVisivel + row < count; ++row) {
            const GoogleCalendar::Event& event =
                googleCalendar.eventAt(indiceEventoVisivel + row);
            const String hora = event.time;
            String titulo = event.title;
            if (titulo.length() > 25) titulo = titulo.substring(0, 22) + "...";
            const int y = 28 + row * 16;
            const bool selected = row == 0;
            const uint16_t fundo = selected ? systemSettings.theme().accent()
                                            : systemSettings.theme().panel();
            M5Cardputer.Display.fillRoundRect(8, y, 224, 15, 5, fundo);
            if (!selected) M5Cardputer.Display.drawRoundRect(8, y, 224, 15, 5, 0x2945);
            M5Cardputer.Display.setTextColor(selected ? BLACK : systemSettings.theme().secondary(), fundo);
            M5Cardputer.Display.drawRightString(hora, 66, y + 4);
            M5Cardputer.Display.setTextColor(selected ? BLACK : WHITE, fundo);
            M5Cardputer.Display.drawString(titulo, 74, y + 4);
        }
        M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
        M5Cardputer.Display.drawString(
            String(indiceEventoVisivel + 1) + "/" + String(count) +
                "  ;/. rolar  R atualizar", 12, 111);
    }
    NativeApps::drawPanelFooter(", / : telas  `: Buddy");
    NativeApps::drawPanelPageIndicator(3);
}

String limitarTextoSpotify(const String& texto, size_t maximo) {
    if (texto.length() <= maximo) return texto;
    return texto.substring(0, maximo - 3) + "...";
}

void renderizarSpotify() {
    NativeApps::frame("SPOTIFY");
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.fillRoundRect(8, 29, 224, 74, 9,
                                       systemSettings.theme().panel());

    if (spotifyPlayback.artworkSize()) {
        M5Cardputer.Display.drawJpg(spotifyPlayback.artworkData(),
            spotifyPlayback.artworkSize(), 15, 35, 60, 60, 0, 0, 1.0f);
    } else {
        M5Cardputer.Display.fillRoundRect(15, 35, 60, 60, 7,
                                           systemSettings.theme().accent());
        M5Cardputer.Display.setTextColor(BLACK, systemSettings.theme().accent());
        M5Cardputer.Display.drawCenterString("PLAY", 45, 59);
    }

    if (spotifyPlayback.trackName().length()) {
        M5Cardputer.Display.setTextColor(WHITE, BLACK);
        M5Cardputer.Display.drawString(
            limitarTextoSpotify(spotifyPlayback.trackName(), 23), 86, 40);
        M5Cardputer.Display.setTextColor(systemSettings.theme().secondary(), BLACK);
        M5Cardputer.Display.drawString(
            limitarTextoSpotify(spotifyPlayback.artistName(), 22), 86, 58);
        const bool tocando = spotifyPlayback.isPlaying();
        const uint16_t estado = tocando ? systemSettings.theme().accent() : 0x2945;
        M5Cardputer.Display.fillRoundRect(86, 77, 73, 16, 5, estado);
        M5Cardputer.Display.setTextColor(tocando ? BLACK : WHITE, estado);
        M5Cardputer.Display.drawCenterString(tocando ? "TOCANDO" : "PAUSADO", 122, 82);
        if (tocando) {
            const int fase = (millis() / 180UL) % 3;
            for (int i = 0; i < 4; ++i) {
                const int altura = 3 + ((i + fase) % 3) * 3;
                M5Cardputer.Display.fillRoundRect(177 + i * 9, 91 - altura,
                    4, altura, 2, systemSettings.theme().accent());
            }
        }
    } else {
        M5Cardputer.Display.setTextColor(WHITE, BLACK);
        M5Cardputer.Display.drawString("Nenhuma faixa", 86, 48);
        M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
        M5Cardputer.Display.drawString("Conecte sua conta", 86, 65);
    }
    M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
    M5Cardputer.Display.drawString(limitarTextoSpotify(spotifyPlayback.status(), 36), 12, 108);
    NativeApps::drawPanelFooter("; anterior  ENTER play/pause  . proxima");
    NativeApps::drawPanelPageIndicator(5);
}

void desenharEfeitoClimaCalendario();

void renderizarCalendario() {
    const CalendarDate& selecionada = calendarBrowser.selectedDate();
    if (calendarBrowser.status() == "Aguardando horario NTP") {
        desenharMoldura("CALENDARIO");
        M5Cardputer.Display.setTextColor(WHITE, BLACK);
        M5Cardputer.Display.drawCenterString("Aguardando horario NTP", 120, 58);
        desenharRodape("ESC: menu");
        return;
    }
    if (calendarBrowser.view() == CalendarBrowser::DAY_VIEW) {
        desenharMoldura("EVENTOS DO DIA");
        char data[16];
        snprintf(data, sizeof(data), "%02u/%02u/%04u",
                 static_cast<unsigned int>(selecionada.day),
                 static_cast<unsigned int>(selecionada.month),
                 static_cast<unsigned int>(selecionada.year));
        M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
        M5Cardputer.Display.drawRightString(data, 226, 9);

        if (!calendarBrowser.dayLoaded()) {
            M5Cardputer.Display.setTextColor(WHITE, BLACK);
            M5Cardputer.Display.drawCenterString(calendarBrowser.status(), 120, 57);
        } else if (!calendarBrowser.eventCount()) {
            M5Cardputer.Display.setTextColor(WHITE, BLACK);
            M5Cardputer.Display.drawCenterString("Nenhum evento neste dia", 120, 57);
        } else {
            const uint8_t count = calendarBrowser.eventCount();
            const uint8_t first = calendarBrowser.firstEvent();
            for (uint8_t row = 0; row < 4 && first + row < count; ++row) {
                const CalendarBrowser::Event* event =
                    calendarBrowser.eventAt(first + row);
                if (!event) continue;
                String titulo = event->title;
                if (titulo.length() > 24) titulo = titulo.substring(0, 21) + "...";
                const int y = 28 + row * 18;
                M5Cardputer.Display.fillRoundRect(8, y, 224, 16, 5,
                    systemSettings.theme().panel());
                M5Cardputer.Display.setTextColor(systemSettings.theme().secondary(), BLACK);
                M5Cardputer.Display.drawString(event->time, 14, y + 4);
                M5Cardputer.Display.setTextColor(WHITE, BLACK);
                M5Cardputer.Display.drawString(titulo, 66, y + 4);
            }
        }
        M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
        const String status = calendarBrowser.status();
        if (status == "Eventos carregados" || status == "Nenhum evento" ||
            status == "Eventos em cache") {
            M5Cardputer.Display.drawString(
                String(calendarBrowser.eventCount()
                           ? calendarBrowser.firstEvent() + 1 : 0) +
                    "/" + String(calendarBrowser.eventCount()) + " eventos",
                12, 103);
        } else {
            M5Cardputer.Display.drawString(status, 12, 103);
        }
        desenharRodape("FN+,/. mes  ,/. dia  ;/. rolar");
        return;
    }

    desenharMoldura("CALENDARIO");
    static const char* const meses[] = {
        "JANEIRO", "FEVEREIRO", "MARCO", "ABRIL", "MAIO", "JUNHO",
        "JULHO", "AGOSTO", "SETEMBRO", "OUTUBRO", "NOVEMBRO", "DEZEMBRO"
    };
    char tituloMes[24];
    snprintf(tituloMes, sizeof(tituloMes), "%s %u", meses[selecionada.month - 1],
             static_cast<unsigned int>(selecionada.year));
    M5Cardputer.Display.setTextColor(systemSettings.theme().accent(), BLACK);
    M5Cardputer.Display.drawCenterString(tituloMes, 120, 25);

    static const char* const diasSemana[] = {"D", "S", "T", "Q", "Q", "S", "S"};
    for (uint8_t coluna = 0; coluna < 7; ++coluna) {
        const int centro = 21 + coluna * 33;
        M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
        M5Cardputer.Display.drawCenterString(diasSemana[coluna], centro, 31);
    }

    const uint8_t primeiroDia = calendarWeekday(
        selecionada.year, selecionada.month, 1);
    const uint8_t diasNoMes = calendarDaysInMonth(
        selecionada.year, selecionada.month);
    for (uint8_t dia = 1; dia <= diasNoMes; ++dia) {
        const uint8_t indice = primeiroDia + dia - 1;
        const uint8_t coluna = indice % 7;
        const uint8_t linha = indice / 7;
        const int centroX = 21 + coluna * 33;
        const int centroY = 41 + linha * 10;
        const bool escolhido = dia == selecionada.day;
        const uint8_t eventos = calendarBrowser.eventCountForDay(dia);
        if (escolhido) {
            M5Cardputer.Display.fillRoundRect(
                centroX - 12, centroY - 2, 24, 12, 4,
                systemSettings.theme().accent());
        }
        M5Cardputer.Display.setTextColor(
            escolhido ? BLACK : (eventos ? systemSettings.theme().secondary() : WHITE),
            escolhido ? systemSettings.theme().accent() : BLACK);
        M5Cardputer.Display.drawCenterString(String(dia), centroX, centroY);
        if (eventos) {
            M5Cardputer.Display.drawPixel(centroX, centroY + 8,
                                          systemSettings.theme().secondary());
        }
    }

    M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
    const String status = calendarBrowser.status();
    if (calendarBrowser.monthLoaded() &&
        (status == "Mes carregado" || status == "Mes em cache")) {
        const uint8_t eventos = calendarBrowser.eventCountForDay(selecionada.day);
        M5Cardputer.Display.drawString(
            String(selecionada.day) + "/" + String(selecionada.month) +
                "  " + String(eventos) + " evento(s)",
            12, 103);
    } else {
        M5Cardputer.Display.drawString(status, 12, 103);
    }
    desenharRodape("FN+,/. mes  ,/. dia  ;/. sem  ENTER");
    desenharEfeitoClimaCalendario();
}

void desenharEfeitoClimaCalendario() {
    M5Cardputer.Display.fillRect(207, 23, 28, 16, BLACK);
    const WeatherIcon efeito = weatherDisplay.icon();
    if (!weatherDisplay.hasTemperature() ||
        (efeito != WEATHER_ICON_RAIN && efeito != WEATHER_ICON_SNOW)) return;
    const int fase = (millis() / 220UL) % 3;
    const uint16_t cor = efeito == WEATHER_ICON_RAIN
        ? UiTheme::color565(55, 174, 255) : UiTheme::color565(165, 211, 235);
    for (int i = 0; i < 3; ++i) {
        const int x = 212 + i * 8;
        const int y = 26 + ((i + fase) % 2) * 5;
        if (efeito == WEATHER_ICON_RAIN)
            M5Cardputer.Display.drawLine(x, y, x - 2, y + 4, cor);
        else {
            M5Cardputer.Display.drawFastHLine(x - 2, y, 5, cor);
            M5Cardputer.Display.drawFastVLine(x, y - 2, 5, cor);
        }
    }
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
    NativeApps::setTheme(systemSettings.theme().accent(),
                         systemSettings.theme().secondary(),
                         systemSettings.theme().panel());
    const EstadoTela tela = stateMachine.getEstado();
    if (tela != TELA_PRINCIPAL) {
        telaInicioInicializada = false;
    }
    switch (tela) {
        case TELA_PRINCIPAL:
            renderizarInicio();
            break;
        case TELA_PREVISAO:
            renderizarPrevisaoClima();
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
            wifiSettings.draw(systemSettings.theme());
            break;
        case TELA_CONFIG_SISTEMA:
            systemSettings.draw();
            break;
        case TELA_CONFIG_APPS:
            renderizarConfiguracoesApps();
            break;
        case TELA_CONFIG_ROTINAS:
            routineSettings.draw(systemSettings.theme());
            break;
        case TELA_CONFIG_CLIMA:
            weatherSettings.draw(systemSettings.theme());
            break;
        case TELA_AGENDA:
            renderizarAgenda();
            break;
        case TELA_EVENTOS:
            renderizarEventosHoje();
            break;
        case TELA_SPOTIFY:
            renderizarSpotify();
            break;
        case TELA_CALENDARIO:
            renderizarCalendario();
            break;
        case TELA_TV:
            tvRemote.draw(systemSettings.theme());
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
            NativeApps::resetNoiseMonitorFrame();
            NativeApps::drawNoiseMonitor(rotinaBarulhoAmbiente.rms(),
                rotinaBarulhoAmbiente.ready(),
                rotinaBarulhoAmbiente.noiseStateKnown(),
                rotinaBarulhoAmbiente.noiseDetected(),
                rotinaBarulhoAmbiente.capturedSamples(),
                rotinaBarulhoAmbiente.failedSamples());
            break;
        case TELA_REDE: {
            const bool connected = WiFi.status() == WL_CONNECTED;
            const String agenda = googleCalendar.statusMessage(
                routineSettings.enabled(ROUTINE_CALENDAR), connected,
                String(GOOGLE_CALENDAR_ENDPOINT).length() &&
                    String(GOOGLE_CALENDAR_KEY).length());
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
        case TELA_QR_REPOSITORIO:
            NativeApps::drawRepositoryQr();
            break;
    }
}

void atualizarLedStatus() {
    const uint32_t agora = millis();
    const bool tunerActive = stateMachine.getEstado() == TELA_AFINADOR;
    const StatusLedState tunerLedState = selectTunerLedState(
        tunerActive, NativeApps::tunerHasSignal(agora),
        NativeApps::tunerCents());
    statusLed.update(tunerLedState, agora);
}

void atualizarBrilhoAfinador() {
    static bool afinadorAtivoAnterior = false;
    const bool afinadorAtivo = stateMachine.getEstado() == TELA_AFINADOR;
    if (afinadorAtivo == afinadorAtivoAnterior) return;
    M5Cardputer.Display.setBrightness(tunerDisplayBrightness(
        afinadorAtivo, systemSettings.brightness()));
    afinadorAtivoAnterior = afinadorAtivo;
}

void processarRotinas() {
    const uint32_t agora = millis();
    humorBuddy.setFocusActive(
        NativeApps::pomodoroFocusActive() ||
            stateMachine.getEstado() == TELA_AFINADOR,
        agora);
    if (!routineSettings.enabled(ROUTINE_NOISE_REACTIONS)) {
        humorBuddy.resetNoise(agora);
    }

    // O afinador precisa do microfone sem concorrencia da rotina ambiente.
    if (stateMachine.getEstado() == TELA_AFINADOR) {
        return;
    }
    RoutineEvent eventos[RoutineManager::MAX_ROUTINES];
    const size_t quantidade = gerenciadorRotinas.update(
        agora, eventos, RoutineManager::MAX_ROUTINES);
    bool mudou = false;
    const bool semInternet =
                             routineSettings.enabled(ROUTINE_NETWORK_ALERTS) &&
                             internetDisponibilidadeConhecida &&
                             !internetEstaDisponivel;
    const uint32_t inatividadeMs = agora - ultimaInteracaoUsuario;

    if (falaVisivel &&
        static_cast<int32_t>(agora - sumirFalaEm) >= 0) {
        falaVisivel = false;
        mudou = true;
    }

    for (size_t i = 0; i < quantidade; ++i) {
        if (eventos[i] == ROUTINE_EVENT_AMBIENT_NOISE) {
            if (!routineSettings.enabled(ROUTINE_NOISE_REACTIONS)) continue;
            humorBuddy.observe(BUDDY_MOOD_NOISE_STARTED, agora);
            escolherFace(humorBuddy.reaction(agora));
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
            if (!routineSettings.enabled(ROUTINE_NOISE_REACTIONS)) continue;
            if (!humorBuddy.observe(BUDDY_MOOD_NOISE_ENDED, agora)) continue;
            escolherFace(humorBuddy.reaction(agora));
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
        const FaceReaction reacaoHumor = humorBuddy.reaction(agora);
        const bool intervaloReacaoCumprido =
            !reacaoVoltaParaPadraoEm ||
            static_cast<int32_t>(agora - reacaoVoltaParaPadraoEm) >= 0;
        if (reacaoAtual != reacaoHumor &&
            (reacaoAtual == FACE_IRONIA || intervaloReacaoCumprido)) {
            escolherFace(reacaoHumor);
            if (reacaoHumor == FACE_IRONIA) ultimaReacaoIdle = agora;
            mudou = true;
        } else if (routineSettings.enabled(ROUTINE_IDLE_BUDDY) &&
                   FaceIdlePolicy::shouldAlternate(
                       reacaoAtual, semInternet, inatividadeMs,
                       agora - ultimaReacaoIdle)) {
            escolherFace(FaceIdlePolicy::alternateFace(semInternet, inatividadeMs));
            reacaoVoltaParaPadraoEm =
                agora + FaceIdlePolicy::alternateDurationMs();
            ultimaReacaoIdle = agora;
            mudou = true;
        }

        if (routineSettings.enabled(ROUTINE_IDLE_BUDDY) &&
            !spotifyPlayback.isPlaying() &&
            !carinhoAtivo &&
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
    if (!routineSettings.enabled(ROUTINE_CALENDAR)) return;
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
    const bool avisosAtivos =
        routineSettings.enabled(ROUTINE_BATTERY_ALERTS);
    if (nivelBateria > 17) {
        bateriaBaixaNotificada = false;
    } else if (nivelBateria >= 0 && nivelBateria <= 15 &&
               !bateriaBaixaNotificada && avisosAtivos) {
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
        if (avisosAtivos && novaIdade >= BATTERY_AGE_AGING) {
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
    if (!avisosAtivos) return;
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

void renderizarTelaBoot(uint8_t progresso, const char* estado,
                        uint16_t acento) {
    if (progresso > 100) progresso = 100;
    M5Cardputer.Display.fillScreen(BLACK);
    M5Cardputer.Display.drawRoundRect(5, 5, 230, 125, 9, 0x2945);
    M5Cardputer.Display.drawRoundRect(8, 8, 224, 119, 7, acento);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(acento, BLACK);
    M5Cardputer.Display.drawString("MADBIT // BOOT", 17, 16);
    M5Cardputer.Display.drawRightString("ESP32-S3", 222, 16);
    M5Cardputer.Display.drawFastHLine(17, 30, 206, 0x2945);

    const int onda[] = {4, 9, 14, 7, 11};
    for (uint8_t i = 0; i < sizeof(onda) / sizeof(onda[0]); ++i) {
        const int x = 40 + i * 5;
        const int altura = onda[i];
        M5Cardputer.Display.fillRoundRect(
            x, 56 - altura / 2, 3, altura, 1, acento);
    }
    M5Cardputer.Display.setTextSize(2);
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    M5Cardputer.Display.drawCenterString("MADBIT32", 120, 43);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(acento, BLACK);
    M5Cardputer.Display.drawCenterString("ROCK + CODE", 120, 68);

    M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
    M5Cardputer.Display.drawString("CARREGANDO SISTEMA", 20, 82);
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    M5Cardputer.Display.drawRightString(String(progresso) + "%", 220, 82);
    M5Cardputer.Display.drawRoundRect(19, 95, 202, 9, 4, 0x2945);
    const int preenchido = static_cast<int>(progresso) * 198 / 100;
    if (preenchido > 0) {
        M5Cardputer.Display.fillRoundRect(
            21, 97, preenchido, 5, 2, acento);
    }
    M5Cardputer.Display.setTextColor(acento, BLACK);
    M5Cardputer.Display.drawCenterString(estado, 120, 111);
}

void setup() {
    auto cfg = M5.config();
    // O fallback padrão do M5Unified para ESP32-S3 é AtomS3Lite; isso
    // configura pinos de áudio errados se a detecção automática falhar.
    cfg.fallback_board = m5::board_t::board_M5Cardputer;
    cfg.internal_mic = true;
    cfg.internal_spk = true;
    M5Cardputer.begin(cfg, true);
    M5Cardputer.Display.setRotation(1);
    renderizarTelaBoot(8, "INICIALIZANDO HARDWARE", UiTheme::color565(78, 235, 145));
    wifiSettings.begin();
    systemSettings.begin(armazenamentoProgressoSD);
    M5Cardputer.Display.setBrightness(systemSettings.brightness());
    renderizarTelaBoot(32, "CARREGANDO CONFIGURACOES",
                       systemSettings.theme().accent());
    NativeApps::setTheme(systemSettings.theme().accent(),
                         systemSettings.theme().secondary(),
                         systemSettings.theme().panel());
    tvRemote.begin();
    statusLed.begin();
    weatherSettings.begin();
    routineSettings.begin(GOOGLE_CALENDAR_ENABLED);
    calendarSettings.begin(GOOGLE_CALENDAR_INTERVAL_MINUTES);
    memoriaBuddy.begin("buddy_mem", false);
    armazenamentoProgressoSD.begin();
    ultimaFaixaSpotifyPremiada = memoriaBuddy.getString("spotify_track", "");
    NativeApps::loadTasks(memoriaBuddy, armazenamentoProgressoSD);
    BuddyStatsSnapshot statsNoSD = {};
    const bool progressoLidoDoSD = armazenamentoProgressoSD.load(statsNoSD);
    const bool usarNvsParaProgresso = !progressoLidoDoSD;
    progressoBuddyPendenteNoSD = !progressoLidoDoSD;
    const uint8_t nivelBuddySalvo = progressoLidoDoSD
        ? statsNoSD.level : memoriaBuddy.getUChar("buddy_level", 1);
    const uint16_t xpBuddySalvo = progressoLidoDoSD
        ? statsNoSD.xp : memoriaBuddy.getUShort("buddy_xp", 0);
    const bool metricasV1Salvas = memoriaBuddy.getBool("buddy_stats_v1", false);
    const bool metricasV2Salvas = memoriaBuddy.getBool("buddy_stats_v2", false);
    const bool metricasV3Salvas = memoriaBuddy.getBool("buddy_stats_v3", false);
    if (progressoLidoDoSD) {
        progressoBuddy.restore(statsNoSD.level, statsNoSD.xp,
            statsNoSD.totalXp, statsNoSD.actionCounts,
            statsNoSD.achievementMask);
    } else if (usarNvsParaProgresso && metricasV1Salvas) {
        uint32_t contagensAcoes[BUDDY_ACTION_COUNT];
        for (uint8_t i = 0; i < BUDDY_ACTION_COUNT; ++i) {
            contagensAcoes[i] = memoriaBuddy.getUInt(CHAVES_ACOES_XP[i], 0);
        }
        const uint32_t xpTotalSalvo = memoriaBuddy.getUInt("buddy_xp_all", 0);
        if (metricasV2Salvas) {
            uint32_t mascaraConquistas =
                memoriaBuddy.getUInt("buddy_ach_mask", 0);
            if (!metricasV3Salvas) {
                mascaraConquistas =
                    BuddyProgress::migrateAchievementMaskWithoutMusic(
                        mascaraConquistas);
            }
            progressoBuddy.restore(
                nivelBuddySalvo, xpBuddySalvo, xpTotalSalvo, contagensAcoes,
                mascaraConquistas);
        } else {
            progressoBuddy.restore(
                nivelBuddySalvo, xpBuddySalvo, xpTotalSalvo, contagensAcoes);
        }
    } else {
        progressoBuddy.restore(nivelBuddySalvo, xpBuddySalvo);
    }
    if (!progressoLidoDoSD || !metricasV3Salvas) {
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
    gerenciadorRotinas.begin();
    idadeBateriaAtual = BatteryAge::fromPercent(
        M5Cardputer.Power.getBatteryLevel());
    bateriaInicializada = idadeBateriaAtual != BATTERY_AGE_UNKNOWN;
    ultimaLeituraBateria = millis();

    atualizarAvisoEProgressoBuddy(millis());
    renderizarTelaBoot(100, "SISTEMA PRONTO", systemSettings.theme().accent());
    delay(350);

    randomSeed(micros());
    ultimaReacaoIdle = millis();
    ultimaInteracaoUsuario = millis();
    escolherReacao(FACE_IRONIA,
                    idadeBateriaAtual == BATTERY_AGE_SKELETON
                        ? PHRASES_SKELETON
                        : PHRASES_IRONY);
    stateMachine.setEstado(TELA_PRINCIPAL);
    renderizarTela();
    startBackgroundNetwork();
}

void loop() {
    M5Cardputer.update();
    systemSettings.retryPendingSdSave(millis());
    NativeApps::retryTasksSdSave(armazenamentoProgressoSD, millis());
    bool spotifyMudou = false;
    bool climaAtualizado = false;
    bool calendarioBrowserMudou = false;
    applyBackgroundNetworkResult(spotifyMudou, climaAtualizado,
                                 calendarioBrowserMudou);
    atualizarBrilhoAfinador();
    atualizarLedStatus();
    const uint32_t agoraAudio = millis();
    if (audioBloqueadoAposReset &&
        static_cast<int32_t>(agoraAudio - audioCooldownAte) >= 0) {
        audioBloqueadoAposReset = false;
    }
    if (!somInicialTocado &&
        static_cast<int32_t>(agoraAudio - somInicialAgendadoPara) >= 0 &&
        stateMachine.getEstado() == TELA_PRINCIPAL) {
        somInicialTocado = true;
        solicitarArpejo(ARPEGGIO_BOOT, agoraAudio);
    }
    atualizarProgressoPomodoro();
    atualizarProgressoAfinador();
    atualizarAvisoEProgressoBuddy(millis());
    const EstadoTela telaAtualAudio = stateMachine.getEstado();
    rotinaBarulhoAmbiente.setCaptureAllowed(
        telaAtualAudio == TELA_RUIDO ||
        (telaAtualAudio == TELA_PRINCIPAL &&
         routineSettings.enabled(ROUTINE_NOISE_REACTIONS)));
    processarRotinas();
    processarCarinho(millis());
    atualizarIdadePelaBateria();

    const bool wifiConectado = wifiSettings.status() == WL_CONNECTED;
    const String uriSpotifyAtual = spotifyPlayback.trackUri();
    static String ultimaUriSpotifyObservada;
    static bool spotifyTocavaAntes = false;
    const bool faixaSpotifyNova = spotifyPlayback.isPlaying() &&
        uriSpotifyAtual.length() && uriSpotifyAtual != ultimaUriSpotifyObservada;
    if (spotifyPlayback.isPlaying() &&
        (!spotifyTocavaAntes || faixaSpotifyNova)) {
        if (stateMachine.getEstado() == TELA_PRINCIPAL) {
            escolherReacao(FACE_MUSICA, PHRASES_MUSIC);
        } else {
            registrarReacaoApp(FACE_MUSICA, PHRASES_MUSIC);
        }
    }
    if (faixaSpotifyNova && uriSpotifyAtual != ultimaFaixaSpotifyPremiada) {
        ultimaFaixaSpotifyPremiada = uriSpotifyAtual;
        memoriaBuddy.putString("spotify_track", ultimaFaixaSpotifyPremiada);
        concederXp(BUDDY_ACTION_MUSIC, millis());
    }
    ultimaUriSpotifyObservada = uriSpotifyAtual;
    spotifyTocavaAntes = spotifyPlayback.isPlaying();
    if (spotifyMudou && stateMachine.getEstado() == TELA_SPOTIFY) {
        renderizarSpotify();
    }
    atualizarRotinaHorario(wifiConectado, millis());
    atualizarRelogioInicio();
    const bool telaPrevisaoAtiva = stateMachine.getEstado() == TELA_PREVISAO;
    if (!routineSettings.enabled(ROUTINE_WEATHER) && !telaPrevisaoAtiva) {
        climaAtualizado = false;
    }
    static int assinaturaClimaAnterior = -1;
    bool climaMudouDeVerdade = false;
    if (climaAtualizado && weatherDisplay.hasTemperature()) {
        const int assinaturaClima =
            static_cast<int>(weatherDisplay.icon()) * 32 +
            (weatherDisplay.temperature() + 50) / 5;
        if (assinaturaClimaAnterior < 0 ||
            assinaturaClima != assinaturaClimaAnterior) {
            const PhraseGroup grupoClima = selecionarGrupoClimatico();
            if (routineSettings.enabled(ROUTINE_WEATHER) &&
                avisarClima(grupoClima, weatherDisplay.temperature())) {
                humorBuddy.observe(BUDDY_MOOD_WEATHER_CHANGED, millis());
                escolherFace(humorBuddy.reaction(millis()));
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
    if (stateMachine.getEstado() == TELA_CALENDARIO &&
        (!GOOGLE_CALENDAR_ENDPOINT[0] || !GOOGLE_CALENDAR_KEY[0] ||
         !wifiConectado)) {
        calendarioBrowserMudou |= calendarBrowser.update(
            GOOGLE_CALENDAR_ENDPOINT, GOOGLE_CALENDAR_KEY, wifiConectado);
    }
    atualizarEstadoInternet(wifiConectado);
    memorizarDiaComAgenda();
    avisarProximoEvento(millis());
    const bool agendaMudou = alternarTituloEventoAgenda(millis());
    const bool mensagemSpotifyHomeMudou =
        atualizarMensagemSpotifyHome(millis());
    static uint32_t ultimaRevisaoAgenda = 0;
    const bool listaAgendaMudou = googleCalendar.revision() != ultimaRevisaoAgenda;
    ultimaRevisaoAgenda = googleCalendar.revision();
    static bool haviaEventoRelevante = false;
    const bool haEventoRelevante = routineSettings.enabled(ROUTINE_CALENDAR) &&
                                   googleCalendar.hasRelevantEvents();
    const bool iconeAgendaMudou = haEventoRelevante != haviaEventoRelevante;
    haviaEventoRelevante = haEventoRelevante;
    const bool wifiMudou = atualizarTransicaoWifi(wifiConectado, millis());
    if (wifiMudou) {
        if (wifiConectadoEstavel) {
            weatherRefreshPending = true;
            calendarRefreshPending = true;
            calendarBrowser.refreshAfterReconnect();
            somWifiEmFila = ARPEGGIO_WIFI_UP;
        } else {
            somWifiEmFila = ARPEGGIO_WIFI_DOWN;
        }
        if (routineSettings.enabled(ROUTINE_NETWORK_ALERTS)) {
            mostrarAvisoBuddy("WI-FI",
                wifiConectadoEstavel ? "CONECTADO" : "SEM REDE",
                wifiConectadoEstavel ? GREEN : RED, 5000UL);
            solicitarSomNotificacao(somWifiEmFila, somWifiPendente, millis());
            if (stateMachine.getEstado() == TELA_PRINCIPAL) {
                escolherReacao(FACE_CURIOSO, PHRASES_DEV);
            } else {
                registrarReacaoApp(FACE_CURIOSO, PHRASES_DEV);
            }
        }
    }
    if (calendarioBrowserMudou ||
        ((climaAtualizado || wifiMudou || agendaMudou || listaAgendaMudou ||
          iconeAgendaMudou || climaMudouDeVerdade ||
          mensagemSpotifyHomeMudou) &&
         (stateMachine.estaNoPainelHorizontal() ||
          stateMachine.getEstado() == TELA_CALENDARIO))) {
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
        const bool leftArrow = KeyboardControls::left(teclas, 0) || keyLeft;
        const bool rightArrow = KeyboardControls::right(teclas, 0) || keyRight;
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
            const String cidadeAnterior = weatherSettings.city();
            weatherSettings.handle(teclas, keyUp, keyDown);
            if (weatherSettings.city() != cidadeAnterior) weatherRefreshPending = true;
            redesenhar = true;
        } else if (tela == TELA_TAREFAS && NativeApps::tasksEditing()) {
            NativeApps::handleTaskKeys(teclas, keyUp, keyDown, keyEscape,
                                       memoriaBuddy,
                                       armazenamentoProgressoSD);
            redesenhar = true;
        } else if (tela == TELA_CALENDARIO &&
                   calendarBrowser.view() == CalendarBrowser::DAY_VIEW &&
                   (KeyboardControls::escape(teclas, 0) || keyEscape)) {
            calendarBrowser.leaveDayView();
            redesenhar = true;
        } else if (KeyboardControls::escape(teclas, 0) || keyEscape) {
            if (tela != TELA_PRINCIPAL) {
                if (tela == TELA_AFINADOR) NativeApps::tunerEnd();
                stateMachine.voltar();
                humorBuddy.setFocusActive(
                    NativeApps::pomodoroFocusActive() ||
                        stateMachine.getEstado() == TELA_AFINADOR,
                    millis());
                if (stateMachine.getEstado() == TELA_PRINCIPAL) {
                    if (reacaoAppPendente) {
                        FaceReaction reacao = humorBuddy.reaction(millis());
                        if (reacao == FACE_IRONIA) reacao = FACE_CURIOSO;
                        escolherReacao(reacao, grupoReacaoAppPendente);
                        reacaoAppPendente = false;
                    } else {
                        mostrarFala(PHRASES_INTERACTION);
                    }
                }
                redesenhar = true;
            }
        } else if (tela == TELA_TV) {
            redesenhar = tvRemote.handle(teclas, keyUp, keyDown, keyLeft,
                keyRight, teclas.enter, millis());
        } else if (tela == TELA_CALENDARIO) {
            const bool moveUp = keyUp || KeyboardControls::up(teclas, 0);
            const bool moveDown = keyDown || KeyboardControls::down(teclas, 0);
            if (calendarBrowser.view() == CalendarBrowser::MONTH_VIEW) {
                if (teclas.fn && leftArrow)
                    redesenhar = calendarBrowser.moveSelectedMonth(-1);
                else if (teclas.fn && rightArrow)
                    redesenhar = calendarBrowser.moveSelectedMonth(1);
                else if (leftArrow) redesenhar = calendarBrowser.moveSelectedBy(-1);
                else if (rightArrow) redesenhar = calendarBrowser.moveSelectedBy(1);
                else if (moveUp) redesenhar = calendarBrowser.moveSelectedBy(-7);
                else if (moveDown) redesenhar = calendarBrowser.moveSelectedBy(7);
                else if (teclas.enter) {
                    calendarBrowser.enterDayView();
                    redesenhar = true;
                } else if (keyR || KeyboardControls::character(teclas, 'r')) {
                    calendarBrowser.requestRefresh();
                    redesenhar = true;
                }
            } else {
                if (teclas.fn && leftArrow)
                    redesenhar = calendarBrowser.moveSelectedMonth(-1);
                else if (teclas.fn && rightArrow)
                    redesenhar = calendarBrowser.moveSelectedMonth(1);
                else if (leftArrow) redesenhar = calendarBrowser.moveSelectedBy(-1);
                else if (rightArrow) redesenhar = calendarBrowser.moveSelectedBy(1);
                else if (moveUp) {
                    calendarBrowser.scrollEvents(-1);
                    redesenhar = true;
                } else if (moveDown) {
                    calendarBrowser.scrollEvents(1);
                    redesenhar = true;
                } else if (teclas.enter) {
                    calendarBrowser.leaveDayView();
                    redesenhar = true;
                } else if (keyR || KeyboardControls::character(teclas, 'r')) {
                    calendarBrowser.requestRefresh();
                    redesenhar = true;
                }
            }
        } else if (stateMachine.estaNoPainelHorizontal() &&
                   (leftArrow || rightArrow)) {
            stateMachine.navegarPainelHorizontal(rightArrow ? 1 : -1);
            if (stateMachine.getEstado() == TELA_SPOTIFY) {
                spotifyRefreshPending = true;
            }
            redesenhar = true;
        } else if (tela == TELA_SPOTIFY) {
            if (teclas.enter) {
                queueSpotifyControl(spotifyPlayback.isPlaying()
                    ? SPOTIFY_PAUSE : SPOTIFY_PLAY);
                redesenhar = true;
            } else if (keyUp || KeyboardControls::up(teclas, 0)) {
                queueSpotifyControl(SPOTIFY_PREVIOUS);
                redesenhar = true;
            } else if (keyDown || KeyboardControls::down(teclas, 0)) {
                queueSpotifyControl(SPOTIFY_NEXT);
                redesenhar = true;
            } else if (keyR || KeyboardControls::character(teclas, 'r')) {
                spotifyRefreshPending = true;
            }
        } else if (tela == TELA_EVENTOS) {
            const uint8_t count = googleCalendar.eventCount();
            if (keyR || KeyboardControls::character(teclas, 'r')) {
                calendarRefreshPending = true;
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
                                           memoriaBuddy,
                                           armazenamentoProgressoSD)) {
                concederXp(BUDDY_ACTION_TASK, millis());
            }
            redesenhar = true;
        } else if (tela == TELA_REDE) {
            if (keyR || KeyboardControls::character(teclas, 'r')) {
                weatherRefreshPending = true;
                calendarRefreshPending = true;
                redesenhar = true;
            }
        } else if (tela != TELA_STATUS && !telaDeConfiguracoes(tela) &&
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
                stateMachine.opcaoAnteriorMenu(
                    stateMachine.quantidadeOpcoesMenu());
                redesenhar = true;
            } else if (KeyboardControls::down(teclas, 0) || keyDown) {
                stateMachine.proximaOpcaoMenu(
                    stateMachine.quantidadeOpcoesMenu());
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
                    case TELA_CALENDARIO:
                        calendarBrowser.open();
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
                    ? (paginaStatusSelecionada + 2) % 3
                    : (paginaStatusSelecionada + 1) % 3;
                redesenhar = true;
            }
        } else if (tela == TELA_CONFIGURACOES) {
            if (keyUp || keyDown) {
                categoriaConfiguracoesSelecionada = keyUp
                    ? (categoriaConfiguracoesSelecionada + 3) % 4
                    : (categoriaConfiguracoesSelecionada + 1) % 4;
                redesenhar = true;
            } else if (teclas.enter) {
                const EstadoTela destino = categoriaConfiguracoesSelecionada == 0
                    ? TELA_CONFIG_REDE : categoriaConfiguracoesSelecionada == 1
                        ? TELA_CONFIG_SISTEMA : categoriaConfiguracoesSelecionada == 2
                            ? TELA_CONFIG_APPS : TELA_CONFIG_ROTINAS;
                stateMachine.abrirSubtela(destino);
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
                    ? (categoriaAppsSelecionada + 1) % 2
                    : (categoriaAppsSelecionada + 1) % 2;
                redesenhar = true;
            } else if (teclas.enter) {
                stateMachine.abrirSubtela(categoriaAppsSelecionada == 0
                    ? TELA_CONFIG_CLIMA : TELA_AGENDA);
                redesenhar = true;
            }
        } else if (tela == TELA_CONFIG_CLIMA) {
            const String cidadeAnterior = weatherSettings.city();
            redesenhar = weatherSettings.handle(teclas, keyUp, keyDown);
            if (weatherSettings.city() != cidadeAnterior) weatherRefreshPending = true;
        } else if (tela == TELA_AGENDA) {
            redesenhar = calendarSettings.handle(
                teclas, keyLeft, keyRight);
        } else if (tela == TELA_CONFIG_ROTINAS) {
            redesenhar = routineSettings.handle(teclas, keyUp, keyDown);
        }

        if (redesenhar) {
            renderizarTela();
        }
    }

    const uint32_t agora = millis();
    if (wifiSettings.update() &&
        stateMachine.getEstado() == TELA_CONFIG_REDE) {
        wifiSettings.draw(systemSettings.theme());
    }
    static uint32_t ultimaAtualizacaoPomodoro = 0;
    static uint32_t ultimaAtualizacaoWifiTela = 0;
    static uint32_t ultimaAtualizacaoAgendaTela = 0;
    static uint32_t ultimaAtualizacaoEventosTela = 0;
    static uint32_t ultimaAtualizacaoRuidoTela = 0;
    static uint32_t ultimaAnimacaoCalendario = 0;
    static uint32_t ultimaAnimacaoClima = 0;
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
            M5Cardputer.Display.setTextColor(systemSettings.theme().accent(), BLACK);
            M5Cardputer.Display.drawCenterString("Ciclo concluido!", 120, 108);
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
            M5Cardputer.Display.setTextColor(systemSettings.buddyColor(), BLACK);
            M5Cardputer.Display.drawCenterString("Nota cravada!", 120, 108);
        }
        
    } else if (stateMachine.getEstado() == TELA_RUIDO &&
               agora - ultimaAtualizacaoRuidoTela >= 300UL) {
        ultimaAtualizacaoRuidoTela = agora;
        NativeApps::drawNoiseMonitor(rotinaBarulhoAmbiente.rms(),
            rotinaBarulhoAmbiente.ready(),
            rotinaBarulhoAmbiente.noiseStateKnown(),
            rotinaBarulhoAmbiente.noiseDetected(),
            rotinaBarulhoAmbiente.capturedSamples(),
            rotinaBarulhoAmbiente.failedSamples());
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
        wifiSettings.draw(systemSettings.theme());
    } else if (stateMachine.getEstado() == TELA_PREVISAO &&
               weatherDisplay.hasTemperature() &&
               agora - ultimaAnimacaoClima >= 260UL) {
        ultimaAnimacaoClima = agora;
        desenharIconeClimaHero(14, 29, weatherDisplay.icon(), agora);
    } else if (stateMachine.getEstado() == TELA_CALENDARIO &&
               calendarBrowser.view() == CalendarBrowser::MONTH_VIEW &&
               weatherDisplay.hasTemperature() &&
               (weatherDisplay.icon() == WEATHER_ICON_RAIN ||
                weatherDisplay.icon() == WEATHER_ICON_SNOW) &&
               agora - ultimaAnimacaoCalendario >= 220UL) {
        ultimaAnimacaoCalendario = agora;
        desenharEfeitoClimaCalendario();
    }

    scheduleBackgroundNetwork(millis(),
                              wifiSettings.status() == WL_CONNECTED);
    delay(5);
}
