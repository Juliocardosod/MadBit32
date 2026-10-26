#ifndef MADBIT_ARPEGGIO_PLAYER_H
#define MADBIT_ARPEGGIO_PLAYER_H

#include <AudioFileSourcePROGMEM.h>
#include <AudioGeneratorRTTTL.h>
#include <AudioOutputI2S.h>
#include <M5Cardputer.h>
#include "PdmMicCapture.h"
#include <cstring>

enum BuddyArpeggio {
    ARPEGGIO_BOOT,
    ARPEGGIO_NOISE,
    ARPEGGIO_LOW_BATTERY,
    ARPEGGIO_XP,
    ARPEGGIO_LEVEL_UP,
    ARPEGGIO_ROCK_RIFF,
    ARPEGGIO_AGENDA,
    ARPEGGIO_WIFI_UP,
    ARPEGGIO_WIFI_DOWN,
    ARPEGGIO_WEATHER_ALERT
};

// Saída direta no I2S do NS4168, seguindo o caminho de RTTTL usado pelo
// Bruce. O Cardputer V1 liga BCLK=G41, LRCLK=G43 e DOUT=G42.
class ArpeggioPlayer {
public:
    bool play(BuddyArpeggio arpeggio, uint8_t volumePercent) {
        const char* melody = sequence(arpeggio);
        if (!melody) return false;
        // GPIO43 is shared with the microphone; reset the pin matrix before speaker I2S.
        M5Cardputer.Speaker.end();
        M5Cardputer.Mic.end();
        delay(50);
        resetCardputerAudioPins();
        delay(10);


        AudioOutputI2S output;
        output.SetPinout(SPEAKER_BCLK, SPEAKER_LRCLK, SPEAKER_DOUT, -1);
        if (volumePercent > 100) volumePercent = 100;
        output.SetGain(static_cast<float>(volumePercent) / 100.0f);

        AudioFileSourcePROGMEM source(melody, strlen(melody));
        AudioGeneratorRTTTL generator;
        if (!generator.begin(&source, &output)) {
            source.close();
            output.stop();
            return false;
        }

        // RTTTL e I2S são executados em loop cooperativo, como no modo
        // bloqueante do Bruce; o delay curto deixa o RTOS atender as tarefas.
        while (generator.isRunning()) {
            if (!generator.loop()) generator.stop();
            delay(1);
        }

        generator.stop();
        source.close();
        output.stop();
        delay(40);
        return true;
    }

private:
    static constexpr int SPEAKER_BCLK = 41;
    static constexpr int SPEAKER_LRCLK = 43;
    static constexpr int SPEAKER_DOUT = 42;

    static const char* sequence(BuddyArpeggio arpeggio) {
        // RTTTL toca as notas em sequência, formando arpejos distintos.
        // Maiúsculas/minúsculas não alteram as notas; # representa sustenido.
        static const char boot[] =
            "MadBitBoot:d=8,o=4,b=118:e5,g5,b5";              // Em
        static const char noise[] =
            "MadBitNoise:d=8,o=4,b=140:b4,d5,f5";             // B dim.
        static const char lowBattery[] =
            "MadBitLow:d=8,o=4,b=95:b4,f5,b4";                // B-F: tritono
        static const char xp[] =
            "MadBitXP:d=16,o=5,b=180:e6,g6";
        static const char levelUp[] =
            "MadBitLevel:d=8,o=5,b=150:c6,e6,g6,c7";
        static const char rockRiff[] =
            "MadBitRiff:d=8,o=5,b=150:e5,g5,b5";
        static const char agenda[] =
            "MadBitAgenda:d=8,o=5,b=132:c5,e5,g5";              // C
        static const char wifiUp[] =
            "MadBitWifiUp:d=16,o=5,b=160:g5,c6,e6";
        static const char wifiDown[] =
            "MadBitWifiDown:d=8,o=4,b=105:e4,b4,e4";
        static const char weatherAlert[] =
            "MadBitWeather:d=8,o=4,b=110:d4,f4,a4";            // Dm

        switch (arpeggio) {
            case ARPEGGIO_BOOT: return boot;
            case ARPEGGIO_NOISE: return noise;
            case ARPEGGIO_LOW_BATTERY: return lowBattery;
            case ARPEGGIO_XP: return xp;
            case ARPEGGIO_LEVEL_UP: return levelUp;
            case ARPEGGIO_ROCK_RIFF: return rockRiff;
            case ARPEGGIO_AGENDA: return agenda;
            case ARPEGGIO_WIFI_UP: return wifiUp;
            case ARPEGGIO_WIFI_DOWN: return wifiDown;
            case ARPEGGIO_WEATHER_ALERT: return weatherAlert;
            default: return nullptr;
        }
    }
};

#endif
