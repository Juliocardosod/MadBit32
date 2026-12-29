#ifndef MADBIT_NATIVE_APPS_H
#define MADBIT_NATIVE_APPS_H

#include <Arduino.h>
#include <M5Cardputer.h>
#include <Preferences.h>
#include <math.h>
#include "BuddyStatsStorage.h"
#include "PdmMicCapture.h"
#include "PitchDetector.h"
#include "routines/SoundLevelClassifier.h"

namespace NativeApps {

static uint16_t uiAccent = 0x4F5B;
static uint16_t uiSecondary = 0xF28C;
static uint16_t uiPanel = 0x1083;
inline void setTheme(uint16_t accent, uint16_t secondary, uint16_t panel) {
    uiAccent = accent; uiSecondary = secondary; uiPanel = panel;
}

enum { FOCUS_MS = 25UL * 60UL * 1000UL, BREAK_MS = 5UL * 60UL * 1000UL };
enum { MAX_TASKS = BUDDY_TASKS_MAX, VISIBLE_TASKS = 5 };

struct PomodoroState {
    bool onBreak;
    bool running;
    uint32_t deadline;
    uint32_t remaining;
    uint32_t completedFocusSessions;
};

static PomodoroState pomodoro = {false, false, 0, FOCUS_MS, 0};
static bool pomodoroFrameReady = false;
inline uint32_t pomodoroCompletions() { return pomodoro.completedFocusSessions; }
inline bool pomodoroFocusActive() {
    return pomodoro.running && !pomodoro.onBreak;
}
static uint8_t oracleLast = 255;
static bool tunerReady = false;
static bool tunerSamplePending = false;
static uint32_t tunerSampleAt = 0;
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
static bool tunerSignalLost = false;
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
static bool tasksPendingOnSd = false;
static uint32_t lastTasksSdSaveAttempt = 0;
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
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(uiAccent, BLACK);
    M5Cardputer.Display.fillRoundRect(8, 7, 3, 10, 1, uiAccent);
    M5Cardputer.Display.drawString(title, 17, 8);
    M5Cardputer.Display.drawFastHLine(8, 22, 224, 0x2945);
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
}

inline void footer(const char* text) {
    M5Cardputer.Display.setTextColor(uiAccent, BLACK);
    M5Cardputer.Display.drawString(text, 12, 117);
}

inline void drawPanelFooter(const char* text) {
    M5Cardputer.Display.setTextColor(uiAccent, BLACK);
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
    if (!pomodoroFrameReady) {
        frame("POMODORO BRUTAL");
        pomodoroFrameReady = true;
    } else {
        M5Cardputer.Display.fillRect(8, 28, 224, 87, BLACK);
    }
    M5Cardputer.Display.fillRoundRect(16, 30, 208, 65, 10, uiPanel);
    M5Cardputer.Display.drawRoundRect(16, 30, 208, 65, 10, 0x2945);
    M5Cardputer.Display.setTextColor(uiAccent, uiPanel);
    M5Cardputer.Display.drawCenterString(pomodoro.onBreak ? "PAUSA" : "FOCO", 120, 36);
    M5Cardputer.Display.setTextColor(pomodoro.onBreak ? uiSecondary : WHITE, uiPanel);
    M5Cardputer.Display.setTextSize(3);
    M5Cardputer.Display.drawCenterString(timer, 120, 49);
    M5Cardputer.Display.setTextSize(1);
    const uint32_t duration = pomodoro.onBreak ? BREAK_MS : FOCUS_MS;
    const uint32_t elapsed = left < duration ? duration - left : 0;
    M5Cardputer.Display.fillRoundRect(31, 84, 178, 5, 2, 0x2945);
    M5Cardputer.Display.fillRoundRect(31, 84,
        static_cast<int>(elapsed * 178UL / duration), 5, 2, uiAccent);
    M5Cardputer.Display.drawCenterString(
        pomodoro.onBreak ? "Respira. Depois volta ao riff." : "O riff pode esperar.",
        120, 103);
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
    (void)now;
    pomodoro.onBreak = false;
    pomodoro.running = false;
    pomodoro.remaining = FOCUS_MS;
    pomodoroFrameReady = false;
}

inline void drawOracleAnswer() {
    const uint8_t count = sizeof(oracleAnswers) / sizeof(oracleAnswers[0]);
    M5Cardputer.Display.fillRoundRect(81, 29, 151, 70, 9, uiPanel);
    M5Cardputer.Display.drawRoundRect(81, 29, 151, 70, 9, 0x2945);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(uiSecondary, BLACK);
    M5Cardputer.Display.drawString(
        "RESPOSTA " + String(oracleLast + 1) + "/" + String(count), 91, 37);
    String answer = oracleAnswers[oracleLast];
    int split = answer.length() > 21 ? answer.lastIndexOf(' ', 21) : -1;
    if (split <= 0) split = answer.length();
    String first = answer.substring(0, split);
    first.trim();
    String second = split < answer.length() ? answer.substring(split + 1) : "";
    second.trim();
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    M5Cardputer.Display.drawString(first, 91, 53);
    M5Cardputer.Display.drawString(second, 91, 68);
}

inline void drawOracle() {
    frame("ORACULO DO ROCK");
    M5Cardputer.Display.fillRoundRect(8, 29, 65, 70, 9, uiPanel);
    M5Cardputer.Display.drawRoundRect(8, 29, 65, 70, 9, 0x2945);
    const int cx = 40, cy = 63;
    M5Cardputer.Display.fillCircle(cx, cy, 25, 0x18E3);
    M5Cardputer.Display.drawCircle(cx, cy, 25, uiSecondary);
    M5Cardputer.Display.drawCircle(cx, cy, 20, 0x39E7);
    M5Cardputer.Display.drawCircle(cx, cy, 14, 0x18E3);
    M5Cardputer.Display.drawCircle(cx, cy, 8, uiAccent);
    M5Cardputer.Display.fillCircle(cx, cy, 3, uiPanel);
    M5Cardputer.Display.drawLine(58, 37, 46, 55, uiSecondary);
    M5Cardputer.Display.fillCircle(58, 37, 3, uiAccent);
    M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
    M5Cardputer.Display.drawCenterString("SIDE B", cx, 88);
    drawOracleAnswer();
    footer("ENTER: outra resposta  `: sair");
}

inline void beginOracle() {
    const uint8_t count = sizeof(oracleAnswers) / sizeof(oracleAnswers[0]);
    uint8_t next = static_cast<uint8_t>(random(count));
    if (count > 1 && next == oracleLast) next = (next + 1) % count;
    oracleLast = next;
}

inline void nextOracle() {
    const uint8_t count = sizeof(oracleAnswers) / sizeof(oracleAnswers[0]);
    uint8_t next = static_cast<uint8_t>(random(count - 1));
    if (oracleLast != 255 && next >= oracleLast) ++next;
    oracleLast = next;
    drawOracleAnswer();
}

inline void drawTuner();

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
    tunerSignalLost = false;
    tunerCurrentNote = "";
}

inline void tunerEnd() {
    if (tunerReady) pdmMicCapture().end();
    tunerReady = false;
    tunerSamplePending = false;
}

inline void drawTunerIdlePanel() {
    M5Cardputer.Display.fillRoundRect(8, 29, 224, 70, 10, uiPanel);
    M5Cardputer.Display.drawRoundRect(8, 29, 224, 70, 10, 0x2945);
    M5Cardputer.Display.setTextColor(uiAccent, BLACK);
    M5Cardputer.Display.drawCenterString(tunerReady ? "OUVINDO" : "MICROFONE OFF", 120, 37);
    M5Cardputer.Display.setTextSize(3);
    M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
    M5Cardputer.Display.drawCenterString("---", 120, 49);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
    M5Cardputer.Display.drawCenterString(
        tunerReady ? "Toque uma corda" : "Verifique a captura de audio", 120, 82);
}

inline void drawTuner() {
    frame("AFINADOR");
    drawTunerIdlePanel();
    footer("`: sair");
}

inline void drawTunerGauge(int cents) {
    M5Cardputer.Display.fillRect(20, 68, 200, 31, uiPanel);
    M5Cardputer.Display.fillRoundRect(31, 76, 178, 6, 3, 0x2945);
    M5Cardputer.Display.fillRoundRect(116, 74, 8, 10, 3, uiAccent);
    for (int tick = -4; tick <= 4; ++tick) {
        const int x = 120 + tick * 19;
        M5Cardputer.Display.drawFastVLine(x, 86, tick == 0 ? 5 : 3,
                                           tick == 0 ? uiAccent : DARKGREY);
    }
    M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
    M5Cardputer.Display.drawString("-50", 26, 91);
    M5Cardputer.Display.drawCenterString("0", 120, 91);
    M5Cardputer.Display.drawRightString("+50", 214, 91);
    const int boundedCents = constrain(cents, -50, 50);
    const int needleX = 120 + boundedCents * 77 / 50;
    const uint16_t needleColor = abs(cents) <= 5 ? uiAccent : uiSecondary;
    M5Cardputer.Display.drawFastVLine(needleX, 72, 13, needleColor);
    M5Cardputer.Display.fillCircle(needleX, 72, 3, needleColor);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
}

inline void drawTunerFrequency(float frequency) {
    char freq[20];
    snprintf(freq, sizeof(freq), "%.1f Hz", frequency);
    M5Cardputer.Display.fillRect(164, 34, 59, 22, uiPanel);
    M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
    M5Cardputer.Display.drawRightString(freq, 218, 43);
}

inline void drawTunerReading(const char* note, int cents, float frequency) {
    M5Cardputer.Display.fillRoundRect(8, 29, 224, 70, 10, uiPanel);
    M5Cardputer.Display.drawRoundRect(8, 29, 224, 70, 10, 0x2945);
    M5Cardputer.Display.setTextColor(uiSecondary, BLACK);
    M5Cardputer.Display.drawString("NOTA", 20, 37);
    M5Cardputer.Display.setTextSize(3);
    M5Cardputer.Display.setTextColor(uiAccent, BLACK);
    M5Cardputer.Display.drawCenterString(note, 120, 37);
    M5Cardputer.Display.setTextSize(1);
    drawTunerFrequency(frequency);
    drawTunerGauge(cents);
}

inline void processTunerSamples(uint32_t now) {
    const float detectedFrequency = PitchDetector::detectFrequency(
        tunerSamples, TUNER_SAMPLE_COUNT, TUNER_SAMPLE_RATE);
    if (detectedFrequency < 1.0f) {
        tunerStableInTuneCount = 0;
        if (tunerLastSignalAt && now - tunerLastSignalAt >= 2000UL) {
            tunerSuccessAnnounced = false;
        }
        if (tunerCurrentNote.length() && !tunerSignalLost) {
            tunerSignalLost = true;
            drawTunerGauge(tunerLastCents);
            M5Cardputer.Display.fillRect(8, 101, 224, 15, BLACK);
            M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
            M5Cardputer.Display.drawCenterString("Sem sinal - ultima nota", 120, 106);
        }
    } else {
        tunerSignalLost = false;
        tunerFrequency = detectedFrequency;
        int cents = 0;
        int octave = 0;
        const char* note = PitchDetector::noteName(
            tunerFrequency, cents, octave);
        tunerLastSignalAt = now;
        char noteWithOctave[8];
        snprintf(noteWithOctave, sizeof(noteWithOctave), "%s%d", note, octave);
        const bool noteChanged = tunerCurrentNote != noteWithOctave;
        if (noteChanged) {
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
        if (noteChanged) drawTunerReading(tunerCurrentNote.c_str(), cents, tunerFrequency);
        else {
            drawTunerFrequency(tunerFrequency);
            drawTunerGauge(cents);
        }
        M5Cardputer.Display.fillRect(8, 101, 224, 15, BLACK);
        M5Cardputer.Display.setTextColor(abs(cents) <= 5 ? uiAccent : uiSecondary, BLACK);
        M5Cardputer.Display.drawCenterString(
            cents < -5 ? "SUBA A AFINACAO" : cents > 5 ? "ABAIXE A AFINACAO" : "AFINADA",
            120, 106);
    }
    footer("`: sair");
}

inline void tunerUpdate(uint32_t now) {
    if (!tunerReady) return;
    if (!pdmMicCapture().running()) return;
    if (tunerSamplePending) {
        if (pdmMicCapture().busy()) return;
        tunerSamplePending = false;
        if (!pdmMicCapture().takeResult()) return;
        processTunerSamples(now);
        return;
    }
    if (now - tunerSampleAt < 250) return;
    tunerSampleAt = now;
    tunerSamplePending = pdmMicCapture().request(
        tunerSamples, TUNER_SAMPLE_COUNT);
}

static bool noiseMonitorFrameReady = false;
static uint8_t noiseLevelHistory[18] = {};
static uint8_t noiseHistoryPosition = 0;
inline void resetNoiseMonitorFrame() {
    noiseMonitorFrameReady = false;
    noiseHistoryPosition = 0;
    memset(noiseLevelHistory, 0, sizeof(noiseLevelHistory));
}

inline void drawNoiseMonitor(uint16_t rms, bool micReady,
                             bool noiseStateKnown, bool noiseDetected,
                             uint32_t capturedSamples,
                             uint16_t failedSamples) {
    if (!noiseMonitorFrameReady) {
        frame("MONITOR DE RUIDO");
        M5Cardputer.Display.fillRoundRect(8, 29, 224, 82, 9, uiPanel);
        M5Cardputer.Display.drawRoundRect(8, 29, 224, 82, 9, 0x2945);
        noiseMonitorFrameReady = true;
    }
    if (!micReady) {
        M5Cardputer.Display.fillRect(14, 35, 212, 72, uiPanel);
        footer("`: voltar");
        return;
    }
    const uint8_t level = static_cast<uint8_t>(min(100UL,
        static_cast<unsigned long>(rms) * 100UL /
            SOUND_LEVEL_RMS_REFERENCE));
    noiseLevelHistory[noiseHistoryPosition] = level;
    noiseHistoryPosition = (noiseHistoryPosition + 1) %
        (sizeof(noiseLevelHistory) / sizeof(noiseLevelHistory[0]));
    const char* label = !noiseStateKnown ? "ANALISANDO" :
                        noiseDetected ? "BARULHO" : "SILENCIO";
    const uint16_t color = !noiseStateKnown ? uiSecondary :
                           noiseDetected ? uiSecondary : uiAccent;

    M5Cardputer.Display.fillRoundRect(16, 35, 208, 18, 6, color);
    M5Cardputer.Display.setTextColor(BLACK, color);
    M5Cardputer.Display.drawCenterString(label, 120, 40);

    M5Cardputer.Display.fillRoundRect(16, 57, 77, 35, 6, uiPanel);
    M5Cardputer.Display.fillRoundRect(99, 57, 121, 35, 6, uiPanel);
    M5Cardputer.Display.setTextSize(2);
    M5Cardputer.Display.setTextColor(color, BLACK);
    M5Cardputer.Display.drawString(String(level) + "%", 20, 60);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
    M5Cardputer.Display.drawString("RMS " + String(rms), 20, 81);

    M5Cardputer.Display.drawFastHLine(103, 88, 113, 0x2945);
    for (uint8_t i = 0; i < 18; ++i) {
        const uint8_t index = (noiseHistoryPosition + i) % 18;
        const int barHeight = max(2, static_cast<int>(noiseLevelHistory[index]) * 24 / 100);
        const int x = 104 + i * 6;
        M5Cardputer.Display.fillRoundRect(x, 87 - barHeight, 4,
            barHeight, 2, noiseLevelHistory[index] ? color : 0x2945);
    }

    M5Cardputer.Display.fillRoundRect(16, 96, 208, 10, 4, uiPanel);
    M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
    M5Cardputer.Display.drawString(
        "CAP " + String(capturedSamples) + "  ERR " + String(failedSamples), 20, 97);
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

inline BuddyTasksSnapshot tasksSnapshot() {
    BuddyTasksSnapshot snapshot = {};
    snapshot.count = taskCount;
    for (uint8_t i = 0; i < taskCount; ++i) {
        snapshot.titles[i] = taskTitles[i];
        snapshot.done[i] = taskDone[i];
    }
    return snapshot;
}

inline void writeTasksToNvs(Preferences& prefs) {
    for (uint8_t i = 0; i < MAX_TASKS; ++i) {
        const String titleKey = "todo" + String(i);
        const String doneKey = "todod" + String(i);
        prefs.putString(titleKey.c_str(), taskTitles[i]);
        prefs.putBool(doneKey.c_str(), taskDone[i]);
    }
}

inline void syncTasksToSd(BuddyStatsStorage& storage) {
    lastTasksSdSaveAttempt = millis();
    tasksPendingOnSd = !storage.saveTasks(tasksSnapshot());
}

inline void saveTasks(Preferences& prefs, BuddyStatsStorage& storage) {
    writeTasksToNvs(prefs);
    syncTasksToSd(storage);
}

inline void retryTasksSdSave(BuddyStatsStorage& storage, uint32_t now) {
    if (!tasksPendingOnSd ||
        now - lastTasksSdSaveAttempt < 30000UL) {
        return;
    }
    syncTasksToSd(storage);
}

inline void loadTasks(Preferences& prefs, BuddyStatsStorage& storage) {
    bool hasNvsTasks = false;
    for (uint8_t i = 0; i < MAX_TASKS; ++i) {
        const String titleKey = "todo" + String(i);
        const String doneKey = "todod" + String(i);
        if (prefs.isKey(titleKey.c_str()) || prefs.isKey(doneKey.c_str())) {
            hasNvsTasks = true;
            break;
        }
    }

    BuddyTasksSnapshot sdTasks = {};
    const bool hasSdTasks = storage.loadTasks(sdTasks);
    taskCount = 0;
    for (uint8_t i = 0; i < MAX_TASKS; ++i) {
        taskTitles[i] = "";
        taskDone[i] = false;
    }
    if (!hasNvsTasks && hasSdTasks) {
        taskCount = sdTasks.count;
        for (uint8_t i = 0; i < taskCount; ++i) {
            taskTitles[i] = sdTasks.titles[i];
            taskDone[i] = sdTasks.done[i];
        }
        writeTasksToNvs(prefs);
    } else {
        for (uint8_t i = 0; i < MAX_TASKS; ++i) {
            const String titleKey = "todo" + String(i);
            const String doneKey = "todod" + String(i);
            taskTitles[i] = prefs.getString(titleKey.c_str(), "");
            taskDone[i] = prefs.getBool(doneKey.c_str(), false);
            if (taskTitles[i].length()) taskCount = i + 1;
        }
        if (hasNvsTasks) syncTasksToSd(storage);
    }
    taskSelected = taskCount ? min(taskSelected, static_cast<uint8_t>(taskCount - 1)) : 0;
    taskEditing = false;
    taskDraft = "";
}

template <typename Keys>
inline void drawTasks(const Keys& keys) {
    frame("LISTA DE TAREFAS");
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    if (taskEditing) {
        M5Cardputer.Display.fillRoundRect(8, 31, 224, 60, 8, uiPanel);
        M5Cardputer.Display.setTextColor(uiAccent, BLACK);
        M5Cardputer.Display.drawString("NOVA TAREFA", 16, 39);
        String visible = taskDraft.length() > 29
            ? taskDraft.substring(taskDraft.length() - 29) : taskDraft;
        M5Cardputer.Display.setTextColor(WHITE, BLACK);
        M5Cardputer.Display.drawString(visible + "_", 16, 58);
        M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
        M5Cardputer.Display.drawString("ENTER salva  ` cancela", 16, 77);
        drawPanelFooter("DEL: apagar  `: cancelar");
        drawPanelPageIndicator(4);
        return;
    }
    if (!taskCount) {
        M5Cardputer.Display.fillRoundRect(8, 34, 224, 44, 8, uiPanel);
        M5Cardputer.Display.setTextColor(uiAccent, BLACK);
        M5Cardputer.Display.drawCenterString("Nenhuma tarefa", 120, 52);
    }
    const uint8_t first = taskSelected >= VISIBLE_TASKS
        ? taskSelected - VISIBLE_TASKS + 1 : 0;
    const uint8_t end = min(taskCount,
        static_cast<uint8_t>(first + VISIBLE_TASKS));
    for (uint8_t i = first; i < end; ++i) {
        const int y = 29 + (i - first) * 15;
        const bool selected = i == taskSelected;
        const uint16_t fundo = selected ? uiAccent : uiPanel;
        M5Cardputer.Display.fillRoundRect(8, y, 224, 14, 4, fundo);
        if (!selected) M5Cardputer.Display.drawRoundRect(8, y, 224, 14, 4, 0x2945);
        M5Cardputer.Display.setTextColor(selected ? BLACK : (taskDone[i] ? DARKGREY : WHITE), fundo);
        String title = (taskDone[i] ? "[x] " : "[ ] ") + taskTitles[i];
        if (title.length() > 33) title = title.substring(0, 30) + "...";
        M5Cardputer.Display.drawString(title, 15, y + 3);
    }
    M5Cardputer.Display.setTextColor(uiAccent, BLACK);
    if (taskCount) {
        M5Cardputer.Display.drawRightString(
            String(first + 1) + "-" + String(end) + "/" + String(taskCount),
            226, 22);
    }
    M5Cardputer.Display.drawCenterString("ENTER concluir  A nova  R remover", 120, 108);
    drawPanelFooter(", / : telas  ; / . : rolar");
    drawPanelPageIndicator(4);
}

inline bool tasksEditing() { return taskEditing; }

template <typename Keys>
inline bool handleTaskKeys(const Keys& keys, bool up, bool down,
                           bool escape, Preferences& prefs,
                           BuddyStatsStorage& storage) {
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
                saveTasks(prefs, storage);
            }
            taskEditing = false;
            taskDraft = "";
            return false;
        }
        for (char c : keys.word) {
            if (c >= 32 && c <= 126 &&
                taskDraft.length() < BUDDY_TASK_TITLE_MAX) {
                taskDraft += c;
            }
        }
        return false;
    }
    if (up && taskCount) taskSelected = taskSelected ? taskSelected - 1 : taskCount - 1;
    else if (down && taskCount) taskSelected = (taskSelected + 1) % taskCount;
    else if (keys.enter && taskCount) {
        const bool completed = !taskDone[taskSelected];
        taskDone[taskSelected] = !taskDone[taskSelected];
        saveTasks(prefs, storage);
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
            saveTasks(prefs, storage);
        }
    }
    return false;
}

inline void drawRepositoryQr() {
    frame("REPOSITORIO GITHUB");
    M5Cardputer.Display.qrcode(
        "https://github.com/Juliocardosod/MadBit32", 73, 23, 94, 3, true);
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    M5Cardputer.Display.drawCenterString("github.com/Juliocardosod/MadBit32",
                                         120, 120);
}

}  // namespace NativeApps

#endif
