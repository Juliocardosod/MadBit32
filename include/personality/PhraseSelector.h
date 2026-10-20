#ifndef MADBIT_PHRASE_SELECTOR_H
#define MADBIT_PHRASE_SELECTOR_H

#include <stdint.h>

enum PhraseGroup {
    PHRASES_IRONY = 0,
    PHRASES_MUSIC,
    PHRASES_NOISE,
    PHRASES_SILENCE,
    PHRASES_CURIOSITY,
    PHRASES_SKELETON,
    PHRASE_GROUP_COUNT
};

class PhraseSelector {
private:
    static const uint8_t PHRASES_PER_GROUP = 8;
    int8_t lastIndex_[PHRASE_GROUP_COUNT];

    static const char* const* phrasesFor(PhraseGroup group) {
        static const char* const phrases[PHRASE_GROUP_COUNT]
                                           [PHRASES_PER_GROUP] = {
            {
                "Ozzy aprovaria? Nem ele.",
                "Dio ja viu finais melhores que esse arco.",
                "Sabbath faria melhor no lado B.",
                "Lenda do rock, juizo em falta.",
                "Esse plano tem filler demais.",
                "Mais drama que final de opera.",
                "Protagonista? Faltou treinamento.",
                "Essa ideia pediu passagem de som."
            },
            {
                "Dio aprovaria esse riff.",
                "Ozzy acordou: som de respeito.",
                "Black Sabbath no volume certo.",
                "Isso merece um solo lendario.",
                "Ate Tony Iommi balancou.",
                "A abertura do anime ja comecou?",
                "Meu circuito pediu bis.",
                "Isso merece um amp valvulado."
            },
            {
                "Baixa. Nem Ozzy grita sem pausa.",
                "Ruido demais ate pro Sabbath.",
                "Abafadores? Dio, traga a capa.",
                "Tem mais barulho que backstage.",
                "Mais alto que amp sem dono.",
                "Meu solo pede menos concorrencia.",
                "Nem batalha shonen precisa disso.",
                "Meu cranio pede pedal de volume."
            },
            {
                "Silencio. Sabbath entre os riffs.",
                "Quieto assim, ate Ozzy cochila.",
                "Dio descansou a voz. Eu tambem.",
                "Paz rara. Guarda antes que mude.",
                "Silencio de episodio antes do caos.",
                "Vou curtir antes do encore.",
                "O riff respira. Eu tambem.",
                "Silencio bom pede vinil e cafe."
            },
            {
                "Misterio digno de lado B.",
                "Ate Dio pediria mais detalhes.",
                "Ozzy levantou a sobrancelha.",
                "Que foi isso? Solo secreto?",
                "Sabbath chamaria de pressagio.",
                "Interessante. Nao espalha ainda.",
                "Tem algo escondido nesse compasso.",
                "Investigo depois do proximo riff."
            },
            {
                "Ozzy, achei meus ossos no chao.",
                "Dio, segura meu esqueleto.",
                "Black Sabbath: modo osso.",
                "Bateria baixa, ossos em alta.",
                "Sem energia nem pro poder da amizade.",
                "Virei reliquia antes do solo.",
                "Nem uma pocao resolve esta bateria.",
                "Ozzy, achei uma costela extra."
            }
        };

        if (group < PHRASES_IRONY || group >= PHRASE_GROUP_COUNT) {
            group = PHRASES_IRONY;
        }
        return phrases[group];
    }

public:
    PhraseSelector() {
        for (uint8_t i = 0; i < PHRASE_GROUP_COUNT; ++i) {
            lastIndex_[i] = -1;
        }
    }

    const char* choose(PhraseGroup group, uint32_t randomValue) {
        if (group < PHRASES_IRONY || group >= PHRASE_GROUP_COUNT) {
            group = PHRASES_IRONY;
        }

        const int8_t previous = lastIndex_[group];
        uint8_t index = static_cast<uint8_t>(
            randomValue % (previous < 0 ? PHRASES_PER_GROUP
                                        : PHRASES_PER_GROUP - 1));
        if (previous >= 0 && index >= previous) {
            ++index;
        }

        lastIndex_[group] = static_cast<int8_t>(index);
        return phrasesFor(group)[index];
    }

    int lastIndex(PhraseGroup group) const {
        if (group < PHRASES_IRONY || group >= PHRASE_GROUP_COUNT) {
            return -1;
        }
        return lastIndex_[group];
    }
};

#endif
