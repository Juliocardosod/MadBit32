#ifndef AUDIO_RIFFS_H
#define AUDIO_RIFFS_H

#include <Arduino.h>
#include "personality/PersonalityConfig.h"

// Frequências das notas musicais
#define NOTE_E4  330
#define NOTE_G4  392
#define NOTE_A4  440
#define NOTE_Bb4 466
#define NOTE_B4  494

inline void tocarNota(int frequencia, int duracaoMs) {
    if (frequencia > 0) {
        tone(BUZZER_PIN, frequencia, duracaoMs);
    } else {
        noTone(BUZZER_PIN);
    }
    delay(duracaoMs * 1.1);
}

// Riff Clássico de Rock / Smoke on the Water em 8-Bit
inline void tocarRiffRock() {
    int notas[]  = { NOTE_E4, NOTE_G4, NOTE_A4, NOTE_E4, NOTE_G4, NOTE_Bb4, NOTE_A4 };
    int tempos[] = { 200,     200,     300,     200,     200,      150,      300    };

    for (size_t i = 0; i < sizeof(notas)/sizeof(notas[0]); i++) {
        tocarNota(notas[i], tempos[i]);
    }
    noTone(BUZZER_PIN);
}

// Som de Morte / Ossinhos caindo (Dry Bones)
inline void tocarSomOssinhos() {
    int notas[]  = { 880, 660, 440, 220, 110 };
    int tempos[] = { 80,  80,  100, 120, 250 };

    for (size_t i = 0; i < sizeof(notas)/sizeof(notas[0]); i++) {
        tocarNota(notas[i], tempos[i]);
    }
    noTone(BUZZER_PIN);
}

#endif