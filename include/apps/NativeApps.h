#ifndef MADBIT_NATIVE_APPS_H
#define MADBIT_NATIVE_APPS_H

#include <Arduino.h>
#include <M5Cardputer.h>
#include <Preferences.h>
#include <NimBLEDevice.h>
#include <math.h>
#include <atomic>
#include "PdmMicCapture.h"
#include "PitchDetector.h"
#include "routines/SoundLevelClassifier.h"

namespace NativeApps {

enum { FOCUS_MS = 25UL * 60UL * 1000UL, BREAK_MS = 5UL * 60UL * 1000UL };
enum { MAX_TASKS = 20, VISIBLE_TASKS = 5 };

struct PomodoroState {
    bool onBreak;
    bool running;
    uint32_t deadline;
    uint32_t remaining;
    uint32_t completedFocusSessions;
};

static PomodoroState pomodoro = {false, false, 0, FOCUS_MS, 0};
inline uint32_t pomodoroCompletions() { return pomodoro.completedFocusSessions; }
inline bool pomodoroFocusActive() {
    return pomodoro.running && !pomodoro.onBreak;
}
static uint8_t oracleLast = 255;
static bool tunerReady = false;
static bool tunerSamplePending = false;
static uint32_t tunerSampleAt = 0;
static uint32_t tunerLastDebugAt = 0;
static float tunerFrequency = 0.0f;
static int tunerLastCents = 0;
static uint32_t tunerSuccessCount = 0;
static uint32_t tunerLastSignalAt = 0;
inline uint32_t tunerSuccesses() { return tunerSuccessCount; }
inline bool tunerHasSignal(uint32_t now) {
    return tunerLastSignalAt && now - tunerLastSignalAt < 2000UL;
}
inline int tunerCents() { return tunerLastCents; }
static uint8_t tunerStableInTuneCount = 0;
static bool tunerSuccessAnnounced = false;
static String tunerCurrentNote;
static const uint32_t TUNER_SAMPLE_RATE = 16000;
static const size_t TUNER_SAMPLE_COUNT = 2048;
static int16_t tunerSamples[TUNER_SAMPLE_COUNT];
static String taskTitles[MAX_TASKS];
static bool taskDone[MAX_TASKS] = {};
static uint8_t taskCount = 0;
static uint8_t taskSelected = 0;
static bool taskEditing = false;
static String taskDraft;
static bool bleScanComplete = false;
static bool bleScanRunning = false;
static bool bleScanFailed = false;
static std::atomic<bool> bleCompletionNotified(false);
static uint8_t bleSelected = 0;

class BleScanCallbacks : public NimBLEScanCallbacks {
public:
    void onScanEnd(const NimBLEScanResults&, int) override {
        bleCompletionNotified.store(true, std::memory_order_release);
    }
};

static BleScanCallbacks bleScanCallbacks;

static const char* const oracleAnswers[] = {
    "Sim. Mas confira o amplificador.",
    "Nao. Nem o Ozzy faria isso hoje.",
    "As estrelas pedem mais um ensaio.",
    "Vai. Seu arco de protagonista exige.",
    "Melhor nao. Ate o vilao hesitou.",
    "Talvez. Consulte o lado B do vinil.",
    "A resposta esta no riff que falta.",
    "Sim, mas sem episodio filler.",
    "Nao. Essa ideia precisa de um timeskip.",
    "O destino disse: ajuste a distorcao.",
    "Pergunte de novo apos o solo.",
    "Coragem, mas leve um afinador."
};

inline void frame(const char* title) {
    M5Cardputer.Display.fillScreen(BLACK);
    M5Cardputer.Display.drawRect(2, 2, 236, 131, WHITE);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(YELLOW, BLACK);
    M5Cardputer.Display.drawString(title, 12, 9);
    M5Cardputer.Display.drawFastHLine(10, 21, 220, DARKGREY);
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
}

inline void footer(const char* text) {
    M5Cardputer.Display.setTextColor(GREEN, BLACK);
    M5Cardputer.Display.drawString(text, 12, 117);
}

inline void drawPanelFooter(const char* text) {
    M5Cardputer.Display.setTextColor(GREEN, BLACK);
    M5Cardputer.Display.drawString(text, 12, 124);
}

inline void drawPanelPageIndicator(uint8_t page) {
    if (page < 2 || page > 4) return;
    M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
    M5Cardputer.Display.drawRightString(String(page) + "/4", 226, 124);
}

inline bool updatePomodoro(uint32_t now) {
    if (pomodoro.running && static_cast<int32_t>(now - pomodoro.deadline) >= 0) {
        if (!pomodoro.onBreak) ++pomodoro.completedFocusSessions;
        pomodoro.onBreak = !pomodoro.onBreak;
        pomodoro.remaining = pomodoro.onBreak ? BREAK_MS : FOCUS_MS;
        pomodoro.deadline = now + pomodoro.remaining;
        return true;
    }
    return false;
}

inline void drawPomodoro(uint32_t now) {
    updatePomodoro(now);
    const uint32_t left = pomodoro.running
        ? (static_cast<int32_t>(pomodoro.deadline - now) > 0
            ? pomodoro.deadline - now : 0)
        : pomodoro.remaining;
    const uint32_t seconds = (left + 999UL) / 1000UL;
    char timer[16];
    snprintf(timer, sizeof(timer), "%02lu:%02lu",
             static_cast<unsigned long>(seconds / 60UL),
             static_cast<unsigned long>(seconds % 60UL));
    frame("POMODORO BRUTAL");
    M5Cardputer.Display.setTextColor(pomodoro.onBreak ? CYAN : WHITE, BLACK);
    M5Cardputer.Display.setTextSize(3);
    M5Cardputer.Display.drawCenterString(timer, 120, 43);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.drawCenterString(
        pomodoro.onBreak ? "PAUSA. Ate o amplificador respira." : "FOCO. O riff pode esperar.",
        120, 83);
    footer(pomodoro.running ? "P: pausar R: reiniciar `: sair"
                            : "ENTER: iniciar R: reiniciar `: sair");
}

inline void startPomodoro(uint32_t now) {
    pomodoro.onBreak = false;
    pomodoro.running = true;
    pomodoro.remaining = FOCUS_MS;
    pomodoro.deadline = now + FOCUS_MS;
    drawPomodoro(now);
}

inline void pomodoroKey(const char* event, uint32_t now) {
    if (!strcmp(event, "ENTER")) {
        if (!pomodoro.running) {
            pomodoro.running = true;
            pomodoro.deadline = now + pomodoro.remaining;
        }
    } else if (!strcmp(event, "CHAR:p") || !strcmp(event, "CHAR:P")) {
        if (pomodoro.running) {
            pomodoro.remaining = static_cast<int32_t>(pomodoro.deadline - now) > 0
                ? pomodoro.deadline - now : 0;
            pomodoro.running = false;
        } else {
            pomodoro.running = true;
            pomodoro.deadline = now + pomodoro.remaining;
        }
    } else if (!strcmp(event, "CHAR:r") || !strcmp(event, "CHAR:R")) {
        startPomodoro(now);
        return;
    }
    drawPomodoro(now);
}

inline void beginPomodoro(uint32_t now) {
    pomodoro.onBreak = false;
    pomodoro.running = false;
    pomodoro.remaining = FOCUS_MS;
    drawPomodoro(now);
}

inline void drawOracle() {
    frame("ORACULO DO ROCK");
    M5Cardputer.Display.setTextSize(2);
    M5Cardputer.Display.setTextColor(YELLOW, BLACK);
    M5Cardputer.Display.drawCenterString("Consulte o riff", 120, 34);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    M5Cardputer.Display.drawCenterString(oracleAnswers[oracleLast], 120, 68);
    footer("ENTER: outra resposta  `: sair");
}

inline void beginOracle() {
    const uint8_t count = sizeof(oracleAnswers) / sizeof(oracleAnswers[0]);
    uint8_t next = static_cast<uint8_t>(random(count));
    if (count > 1 && next == oracleLast) next = (next + 1) % count;
    oracleLast = next;
    drawOracle();
}

inline void nextOracle() {
    const uint8_t count = sizeof(oracleAnswers) / sizeof(oracleAnswers[0]);
    uint8_t next = static_cast<uint8_t>(random(count - 1));
    if (oracleLast != 255 && next >= oracleLast) ++next;
    oracleLast = next;
    drawOracle();
}

inline void tunerBegin() {
    M5Cardputer.Speaker.end();
    M5Cardputer.Mic.end();
    tunerReady = pdmMicCapture().begin(TUNER_SAMPLE_RATE);
    tunerSamplePending = false;
    tunerFrequency = 0.0f;
    tunerLastCents = 0;
    tunerSampleAt = 0;
    tunerLastSignalAt = 0;
    tunerStableInTuneCount = 0;
    tunerSuccessAnnounced = false;
    tunerCurrentNote = "";
    if (!tunerReady) Serial.println("[MIC TUNER] PDM initialization failed");
    frame("AFINADOR");
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    M5Cardputer.Display.drawCenterString(
        tunerReady ? "Toque uma corda perto do microfone" : "Microfone indisponivel",
        120, 43);
    footer("`: sair");
}

inline void tunerEnd() {
    if (tunerReady) pdmMicCapture().end();
    tunerReady = false;
    tunerSamplePending = false;
}

inline void drawTuner() {
    frame("AFINADOR");
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    M5Cardputer.Display.drawCenterString(
        tunerReady ? "Toque uma corda perto do microfone" : "Microfone indisponivel",
        120, 43);
    footer("`: sair");
}

inline void drawTunerReading(const char* note, int cents, float frequency) {
    char line[40];
    snprintf(line, sizeof(line), "%s %+d cents", note, cents);
    M5Cardputer.Display.drawRoundRect(10, 29, 220, 29, 4, YELLOW);
    M5Cardputer.Display.setTextSize(2);
    M5Cardputer.Display.setTextColor(YELLOW, BLACK);
    M5Cardputer.Display.drawCenterString(line, 120, 37);

    snprintf(line, sizeof(line), "%.1f Hz", frequency);
    M5Cardputer.Display.setTextColor(CYAN, BLACK);
    M5Cardputer.Display.drawCenterString(line, 120, 65);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
}

inline void processTunerSamples(uint32_t now) {
    const float detectedFrequency = PitchDetector::detectFrequency(
        tunerSamples, TUNER_SAMPLE_COUNT, TUNER_SAMPLE_RATE);
    frame("AFINADOR");
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    if (detectedFrequency < 1.0f) {
        tunerStableInTuneCount = 0;
        if (tunerLastSignalAt && now - tunerLastSignalAt >= 2000UL) {
            tunerSuccessAnnounced = false;
        }
        M5Cardputer.Display.setTextSize(1);
        if (tunerCurrentNote.length()) {
            drawTunerReading(tunerCurrentNote.c_str(), tunerLastCents,
                             tunerFrequency);
            M5Cardputer.Display.drawCenterString("Sem sinal - ultima nota", 120, 91);
        } else {
            M5Cardputer.Display.drawCenterString("Aguardando som...", 120, 55);
        }
    } else {
        tunerFrequency = detectedFrequency;
        int cents = 0;
        int octave = 0;
        const char* note = PitchDetector::noteName(
            tunerFrequency, cents, octave);
        tunerLastSignalAt = now;
        char noteWithOctave[8];
        snprintf(noteWithOctave, sizeof(noteWithOctave), "%s%d", note, octave);
        if (tunerCurrentNote != noteWithOctave) {
            tunerCurrentNote = noteWithOctave;
            tunerStableInTuneCount = 0;
            tunerSuccessAnnounced = false;
        }
        if (abs(cents) <= 5) {
            if (tunerStableInTuneCount < 3) ++tunerStableInTuneCount;
            if (tunerStableInTuneCount >= 3 && !tunerSuccessAnnounced) {
                ++tunerSuccessCount;
                tunerSuccessAnnounced = true;
            }
        } else {
            tunerStableInTuneCount = 0;
            if (abs(cents) > 8) tunerSuccessAnnounced = false;
        }
        tunerLastCents = cents;
        drawTunerReading(tunerCurrentNote.c_str(), cents, tunerFrequency);
        M5Cardputer.Display.drawCenterString(
            cents < -5 ? "Afine para cima" : cents > 5 ? "Afine para baixo" : "Afinada",
            120, 91);
    }
    footer("`: sair");
}

inline void tunerUpdate(uint32_t now) {
    if (!tunerReady) return;
    if (!pdmMicCapture().running()) {
        if (now - tunerLastDebugAt >= 2000UL) {
            tunerLastDebugAt = now;
            Serial.println("[MIC TUNER] capture task not running");
        }
        return;
    }
    if (tunerSamplePending) {
        if (pdmMicCapture().busy()) return;
        tunerSamplePending = false;
        if (!pdmMicCapture().takeResult()) {
            if (now - tunerLastDebugAt >= 2000UL) {
                tunerLastDebugAt = now;
                Serial.println("[MIC TUNER] I2S capture failed");
            }
            return;
        }
        processTunerSamples(now);
        return;
    }
    if (now - tunerSampleAt < 250) return;
    tunerSampleAt = now;
    tunerSamplePending = pdmMicCapture().request(
        tunerSamples, TUNER_SAMPLE_COUNT);
    if (!tunerSamplePending && now - tunerLastDebugAt >= 2000UL) {
        tunerLastDebugAt = now;
        Serial.println("[MIC TUNER] record request rejected");
    }
}

inline void drawNoiseMonitor(uint16_t rms, bool micReady,
                             bool noiseStateKnown, bool noiseDetected) {
    frame("MONITOR DE RUIDO");
    if (!micReady) {
        M5Cardputer.Display.setTextColor(YELLOW, BLACK);
        M5Cardputer.Display.drawCenterString("Microfone indisponivel", 120, 52);
        footer("Tentando reconectar  `: voltar");
        return;
    }
    const uint8_t level = static_cast<uint8_t>(min(100UL,
        static_cast<unsigned long>(rms) * 100UL /
            SOUND_LEVEL_RMS_REFERENCE));
    const char* label = !noiseStateKnown ? "ANALISANDO" :
                        noiseDetected ? "BARULHENTO" : "SILENCIO";
    const uint16_t color = !noiseStateKnown ? YELLOW :
                           noiseDetected ? RED : GREEN;
    M5Cardputer.Display.setTextColor(color, BLACK);
    M5Cardputer.Display.drawCenterString(label, 120, 33);
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    M5Cardputer.Display.drawCenterString(
        "Nivel relativo: " + String(level) + "%", 120, 49);
    M5Cardputer.Display.drawRect(25, 69, 190, 14, DARKGREY);
    M5Cardputer.Display.fillRect(27, 71, (186 * level) / 100, 10, color);
    for (uint8_t segmento = 1; segmento < 4; ++segmento) {
        const int x = 27 + (186 * segmento) / 4;
        M5Cardputer.Display.drawFastVLine(x, 71, 10, BLACK);
    }
    footer("Microfone ao vivo  `: voltar");
}

inline void drawNetworkDiagnostic(bool wifiConnected, const String& ssid,
                                  int rssi, const String& ip,
                                  const String& gateway,
                                  bool internetKnown, bool internetOnline,
                                  const String& weatherStatus,
                                  const String& calendarStatus) {
    frame("DIAGNOSTICO DE REDE");
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    String line = wifiConnected ? "Wi-Fi: " + ssid : "Wi-Fi: desconectado";
    if (line.length() > 32) line = line.substring(0, 29) + "...";
    M5Cardputer.Display.drawString(line, 12, 29);
    if (wifiConnected) {
        char signal[24];
        snprintf(signal, sizeof(signal), "Sinal: %d dBm", rssi);
        M5Cardputer.Display.drawString(signal, 12, 45);
        M5Cardputer.Display.drawString("IP: " + ip, 12, 61);
        M5Cardputer.Display.drawString("Gateway: " + gateway, 12, 77);
    } else {
        M5Cardputer.Display.drawString("IP: --", 12, 61);
        M5Cardputer.Display.drawString("Gateway: --", 12, 77);
    }
    M5Cardputer.Display.setTextColor(internetKnown
        ? (internetOnline ? GREEN : RED) : YELLOW, BLACK);
    M5Cardputer.Display.drawString("Internet: " + String(!internetKnown
        ? "aguardando verificacao" : internetOnline ? "disponivel" : "sem resposta"), 12, 93);
    M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
    String services = "Clima " + weatherStatus + " | Agenda " + calendarStatus;
    if (services.length() > 36) services = services.substring(0, 33) + "...";
    M5Cardputer.Display.drawString(services, 12, 106);
    footer("R: atualizar  `: voltar");
}

inline void loadTasks(Preferences& prefs) {
    taskCount = 0;
    for (uint8_t i = 0; i < MAX_TASKS; ++i) {
        const String titleKey = "todo" + String(i);
        const String doneKey = "todod" + String(i);
        taskTitles[i] = prefs.getString(titleKey.c_str(), "");
        taskDone[i] = prefs.getBool(doneKey.c_str(), false);
        if (taskTitles[i].length()) taskCount = i + 1;
    }
    taskSelected = taskCount ? min(taskSelected, static_cast<uint8_t>(taskCount - 1)) : 0;
    taskEditing = false;
    taskDraft = "";
}

inline void saveTasks(Preferences& prefs) {
    for (uint8_t i = 0; i < MAX_TASKS; ++i) {
        const String titleKey = "todo" + String(i);
        const String doneKey = "todod" + String(i);
        prefs.putString(titleKey.c_str(), taskTitles[i]);
        prefs.putBool(doneKey.c_str(), taskDone[i]);
    }
}

template <typename Keys>
inline void drawTasks(const Keys& keys) {
    frame("LISTA DE TAREFAS");
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    if (taskEditing) {
        M5Cardputer.Display.drawString("Nova tarefa:", 14, 34);
        String visible = taskDraft.length() > 29
            ? taskDraft.substring(taskDraft.length() - 29) : taskDraft;
        M5Cardputer.Display.setTextColor(CYAN, BLACK);
        M5Cardputer.Display.drawString(visible + "_", 14, 55);
        M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
        M5Cardputer.Display.drawString("Digite e pressione ENTER", 14, 83);
        drawPanelFooter("DEL: apagar  `: cancelar");
        drawPanelPageIndicator(4);
        return;
    }
    if (!taskCount) {
        M5Cardputer.Display.drawCenterString("Nenhuma tarefa", 120, 42);
    }
    const uint8_t first = taskSelected >= VISIBLE_TASKS
        ? taskSelected - VISIBLE_TASKS + 1 : 0;
    const uint8_t end = min(taskCount,
        static_cast<uint8_t>(first + VISIBLE_TASKS));
    for (uint8_t i = first; i < end; ++i) {
        const int y = 31 + (i - first) * 15;
        if (i == taskSelected) M5Cardputer.Display.drawRoundRect(9, y - 2, 221, 14, 3, YELLOW);
        M5Cardputer.Display.setTextColor(taskDone[i] ? DARKGREY : WHITE, BLACK);
        String title = (taskDone[i] ? "[x] " : "[ ] ") + taskTitles[i];
        if (title.length() > 33) title = title.substring(0, 30) + "...";
        M5Cardputer.Display.drawString(title, 15, y);
    }
    M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
    if (taskCount) {
        M5Cardputer.Display.drawRightString(
            String(first + 1) + "-" + String(end) + "/" + String(taskCount),
            226, 22);
    }
    M5Cardputer.Display.drawCenterString("ENTER feito  A nova  R apagar", 120, 103);
    drawPanelFooter(", / : telas  ; / . : rolar");
    drawPanelPageIndicator(4);
}

inline bool tasksEditing() { return taskEditing; }

template <typename Keys>
inline bool handleTaskKeys(const Keys& keys, bool up, bool down,
                           bool escape, Preferences& prefs) {
    if (taskEditing) {
        if (escape) { taskEditing = false; taskDraft = ""; return false; }
        if (keys.del && taskDraft.length()) {
            taskDraft.remove(taskDraft.length() - 1);
        }
        if (keys.enter) {
            if (taskDraft.length() && taskCount < MAX_TASKS) {
                taskTitles[taskCount] = taskDraft;
                taskDone[taskCount] = false;
                taskSelected = taskCount++;
                saveTasks(prefs);
            }
            taskEditing = false;
            taskDraft = "";
            return false;
        }
        for (char c : keys.word) {
            if (c >= 32 && c <= 126 && taskDraft.length() < 26) taskDraft += c;
        }
        return false;
    }
    if (up && taskCount) taskSelected = taskSelected ? taskSelected - 1 : taskCount - 1;
    else if (down && taskCount) taskSelected = (taskSelected + 1) % taskCount;
    else if (keys.enter && taskCount) {
        const bool completed = !taskDone[taskSelected];
        taskDone[taskSelected] = !taskDone[taskSelected];
        saveTasks(prefs);
        return completed;
    } else {
        bool add = false, remove = false;
        for (char c : keys.word) {
            if (c == 'a' || c == 'A') add = true;
            if (c == 'r' || c == 'R') remove = true;
        }
        if (add && taskCount < MAX_TASKS) { taskEditing = true; taskDraft = ""; }
        else if (remove && taskCount) {
            for (uint8_t i = taskSelected; i + 1 < taskCount; ++i) {
                taskTitles[i] = taskTitles[i + 1]; taskDone[i] = taskDone[i + 1];
            }
            taskTitles[--taskCount] = ""; taskDone[taskCount] = false;
            if (taskCount && taskSelected >= taskCount) taskSelected = taskCount - 1;
            saveTasks(prefs);
        }
    }
    return false;
}

inline bool scanBle() {
    if (bleScanRunning) return false;
    if (!NimBLEDevice::isInitialized() && !NimBLEDevice::init("")) {
        Serial.println("[BLE SCAN] NimBLE init failed");
        return false;
    }
    NimBLEScan* scan = NimBLEDevice::getScan();
    if (!scan) {
        Serial.println("[BLE SCAN] scan object unavailable");
        return false;
    }
    scan->setActiveScan(false);
    scan->setInterval(100);
    scan->setWindow(40);
    scan->setMaxResults(8);
    scan->setScanCallbacks(&bleScanCallbacks, false);
    bleScanComplete = false;
    bleScanFailed = false;
    bleCompletionNotified.store(false, std::memory_order_release);
    bleScanRunning = scan->start(3, false);
    bleScanFailed = !bleScanRunning;
    bleScanComplete = !bleScanRunning;
    bleSelected = 0;
    return bleScanRunning;
}

inline bool updateBleScan() {
    if (!bleScanRunning ||
        !bleCompletionNotified.load(std::memory_order_acquire)) {
        return false;
    }
    bleScanRunning = false;
    bleScanComplete = true;
    bleSelected = 0;
    return true;
}

inline void stopBleScan() {
    if (!bleScanRunning) return;
    NimBLEScan* scan = NimBLEDevice::getScan();
    if (scan) scan->stop();
    bleScanRunning = false;
    bleScanComplete = false;
    bleCompletionNotified.store(false, std::memory_order_release);
}

inline void drawBleScanner() {
    frame("SCANNER BLE");
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    if (!bleScanComplete) {
        M5Cardputer.Display.drawCenterString(
            bleScanRunning ? "Buscando dispositivos..." : "Pressione R para buscar",
            120, 48);
    } else if (bleScanFailed) {
        M5Cardputer.Display.drawCenterString("Falha ao iniciar busca BLE", 120, 48);
    } else {
        NimBLEScan* scan = NimBLEDevice::getScan();
        NimBLEScanResults results = scan ? scan->getResults() : NimBLEScanResults();
        const int count = results.getCount();
        if (!count) {
        M5Cardputer.Display.drawCenterString("Nenhum dispositivo", 120, 48);
        } else {
            if (bleSelected >= count) bleSelected = count - 1;
            uint8_t first = bleSelected > 4 ? bleSelected - 4 : 0;
            for (uint8_t row = 0; row < 5 && first + row < count; ++row) {
            const NimBLEAdvertisedDevice* dev = results.getDevice(first + row);
            if (!dev) continue;
            String name = dev->getName().c_str();
            if (!name.length()) name = dev->getAddress().toString().c_str();
            if (name.length() > 23) name = name.substring(0, 20) + "...";
            char line[40];
            snprintf(line, sizeof(line), "%s%s  %d dBm",
                     first + row == bleSelected ? "> " : "  ", name.c_str(), dev->getRSSI());
            M5Cardputer.Display.setTextColor(first + row == bleSelected ? CYAN : WHITE, BLACK);
            M5Cardputer.Display.drawString(line, 12, 29 + row * 15);
            }
        }
    }
    footer("R: buscar  ;/.: mover  `: voltar");
}

inline void drawBleKeyboard(bool active, bool connected, bool startFailed) {
    frame("TECLADO BLE");
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    M5Cardputer.Display.drawCenterString(
        connected ? "Conectado ao host" : active ? "Aguardando pareamento" :
        startFailed ? "Falha ao iniciar BLE" : "Desconectado",
        120, 43);
    M5Cardputer.Display.setTextColor(CYAN, BLACK);
    M5Cardputer.Display.drawCenterString(
        active ? "Teclas fisicas enviadas ao vivo" : "Pareie como MadBit32 Teclado",
        120, 68);
    footer("FN+R: iniciar/parar  `: sair");
}

}  // namespace NativeApps

#endif
