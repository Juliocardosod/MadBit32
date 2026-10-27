#ifndef FACE_SELECTOR_H
#define FACE_SELECTOR_H

#include <stddef.h>
#include <stdint.h>

enum FaceReaction {
    FACE_IRONIA = 0,
    FACE_MUSICA,
    FACE_RUIDO,
    FACE_CURIOSO,
    FACE_FOCADO,
    FACE_ORGULHOSO,
    FACE_CONFUSO,
    FACE_SONOLENTO,
    FACE_ALIVIADO,
    FACE_IRRITADO,
    FACE_REACTION_COUNT
};

inline FaceReaction faceOriginalCorrespondente(FaceReaction reacao) {
    switch (reacao) {
        case FACE_IRONIA:
        case FACE_SONOLENTO:
        case FACE_FOCADO:
            return FACE_IRONIA;
        case FACE_MUSICA:
        case FACE_ORGULHOSO:
        case FACE_ALIVIADO:
            return FACE_MUSICA;
        case FACE_RUIDO:
        case FACE_IRRITADO:
            return FACE_RUIDO;
        case FACE_CURIOSO:
        case FACE_CONFUSO:
            return FACE_CURIOSO;
        default:
            return FACE_IRONIA;
    }
}

class FaceSelector {
private:
    int ultimoIndice[FACE_REACTION_COUNT];

public:
    FaceSelector() {
        for (int i = 0; i < FACE_REACTION_COUNT; ++i) {
            ultimoIndice[i] = -1;
        }
    }

    uint8_t sortear(FaceReaction reacao, uint32_t valorAleatorio,
                    uint8_t quantidade) {
        if (quantidade == 0 || reacao < FACE_IRONIA ||
            reacao >= FACE_REACTION_COUNT) {
            return 0;
        }

        const int anterior = ultimoIndice[reacao];
        uint8_t escolhido;
        if (quantidade == 1 || anterior < 0 ||
            anterior >= static_cast<int>(quantidade)) {
            escolhido = static_cast<uint8_t>(valorAleatorio % quantidade);
        } else {
            // Quando há uma escolha anterior, o domínio tem N-1 opções.
            // O mapeamento pula o índice anterior sem viés e sem repetir face.
            const uint8_t semAnterior =
                static_cast<uint8_t>(valorAleatorio % (quantidade - 1));
            escolhido = semAnterior >= anterior
                            ? static_cast<uint8_t>(semAnterior + 1)
                            : semAnterior;
        }

        ultimoIndice[reacao] = escolhido;
        return escolhido;
    }

    int ultimo(FaceReaction reacao) const {
        if (reacao < FACE_IRONIA || reacao >= FACE_REACTION_COUNT) {
            return -1;
        }
        return ultimoIndice[reacao];
    }
};

#endif
