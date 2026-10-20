#ifndef MADBIT_NATIVE_APPS_H
#define MADBIT_NATIVE_APPS_H

#include <Arduino.h>
#include <M5Cardputer.h>
#include <math.h>

namespace NativeApps {

enum { FOCUS_MS = 25UL * 60UL * 1000UL, BREAK_MS = 5UL * 60UL * 1000UL };

struct PomodoroState {
    bool onBreak;
    bool running;
    uint32_t deadline;
    uint32_t remaining;
};

static PomodoroState pomodoro = {false, false, 0, FOCUS_MS};
static uint8_t oracleLast = 255;
static bool tunerReady = false;
static uint32_t tunerSampleAt = 0;
static float tunerFrequency = 0.0f;
static int16_t tunerSamples[1024];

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

inline void drawPomodoro(uint32_t now) {
    if (pomodoro.running && static_cast<int32_t>(now - pomodoro.deadline) >= 0) {
        pomodoro.onBreak = !pomodoro.onBreak;
        pomodoro.remaining = pomodoro.onBreak ? BREAK_MS : FOCUS_MS;
        pomodoro.deadline = now + pomodoro.remaining;
    }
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
    tunerReady = M5Cardputer.Mic.isEnabled() && M5Cardputer.Mic.begin();
    tunerFrequency = 0.0f;
    tunerSampleAt = 0;
    frame("AFINADOR");
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(WHITE, BLACK);
    M5Cardputer.Display.drawCenterString(
        tunerReady ? "Toque uma corda perto do microfone" : "Microfone indisponivel",
        120, 43);
    footer("`: sair");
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

inline float detectFrequency(const int16_t* samples, size_t count, uint32_t rate) {
    int32_t mean = 0;
    for (size_t i = 0; i < count; ++i) mean += samples[i];
    mean /= static_cast<int32_t>(count);
    int32_t peak = 0;
    for (size_t i = 0; i < count; ++i) {
        const int32_t value = abs(static_cast<int32_t>(samples[i]) - mean);
        if (value > peak) peak = value;
    }
    if (peak < 180) return 0.0f;

    const size_t minLag = rate / 400;
    const size_t maxLag = rate / 65;
    float best = 0.0f;
    size_t bestLag = 0;
    for (size_t lag = minLag; lag <= maxLag && lag < count / 2; ++lag) {
        float corr = 0.0f;
        float energyA = 0.0f;
        float energyB = 0.0f;
        for (size_t i = 0; i + lag < count; ++i) {
            const float a = static_cast<float>(samples[i] - mean);
            const float b = static_cast<float>(samples[i + lag] - mean);
            corr += a * b;
            energyA += a * a;
            energyB += b * b;
        }
        const float norm = corr / (sqrtf(energyA * energyB) + 1.0f);
        if (norm > best) {
            best = norm;
            bestLag = lag;
        }
    }
    return best > 0.45f && bestLag ? static_cast<float>(rate) / bestLag : 0.0f;
}

inline const char* noteName(float frequency, int& cents) {
    static const char* const names[] = {"C", "C#", "D", "D#", "E", "F",
                                        "F#", "G", "G#", "A", "A#", "B"};
    const float midi = 69.0f + 12.0f * log2f(frequency / 440.0f);
    const int rounded = static_cast<int>(midi + 0.5f);
    cents = static_cast<int>((midi - rounded) * 100.0f);
    return names[(rounded % 12 + 12) % 12];
}

inline void tunerUpdate(uint32_t now) {
    if (!tunerReady || now - tunerSampleAt < 250) return;
    tunerSampleAt = now;
    if (M5Cardputer.Mic.record(tunerSamples, 1024, 8000)) {
        tunerFrequency = detectFrequency(tunerSamples, 1024, 8000);
        frame("AFINADOR");
        M5Cardputer.Display.setTextColor(WHITE, BLACK);
        if (tunerFrequency < 1.0f) {
            M5Cardputer.Display.setTextSize(1);
            M5Cardputer.Display.drawCenterString("Aguardando som...", 120, 49);
        } else {
            int cents = 0;
            const char* note = noteName(tunerFrequency, cents);
            char line[32];
            snprintf(line, sizeof(line), "%s  %.1f Hz", note, tunerFrequency);
            M5Cardputer.Display.setTextSize(2);
            M5Cardputer.Display.drawCenterString(line, 120, 38);
            snprintf(line, sizeof(line), "%+d cents", cents);
            M5Cardputer.Display.setTextSize(1);
            M5Cardputer.Display.drawCenterString(line, 120, 73);
            M5Cardputer.Display.drawCenterString(
                cents < -5 ? "Afine para cima" : cents > 5 ? "Afine para baixo" : "Afinada",
                120, 91);
        }
        footer("`: sair");
    }
}

}  // namespace NativeApps

#endif
