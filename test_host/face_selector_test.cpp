#include <cassert>
#include "personality/FaceSelector.h"

int main() {
    assert(faceOriginalCorrespondente(FACE_IRONIA) == FACE_IRONIA);
    assert(faceOriginalCorrespondente(FACE_MUSICA) == FACE_MUSICA);
    assert(faceOriginalCorrespondente(FACE_RUIDO) == FACE_RUIDO);
    assert(faceOriginalCorrespondente(FACE_CURIOSO) == FACE_CURIOSO);
    assert(faceOriginalCorrespondente(FACE_FOCADO) == FACE_IRONIA);
    assert(faceOriginalCorrespondente(FACE_ORGULHOSO) == FACE_MUSICA);
    assert(faceOriginalCorrespondente(FACE_CONFUSO) == FACE_CURIOSO);
    assert(faceOriginalCorrespondente(FACE_SONOLENTO) == FACE_IRONIA);
    assert(faceOriginalCorrespondente(FACE_ALIVIADO) == FACE_MUSICA);
    assert(faceOriginalCorrespondente(FACE_IRRITADO) == FACE_RUIDO);
    assert(faceOriginalCorrespondente(static_cast<FaceReaction>(FACE_REACTION_COUNT)) ==
           FACE_IRONIA);

    FaceSelector selector;
    assert(selector.ultimo(FACE_IRONIA) == -1);

    const uint8_t primeira = selector.sortear(FACE_IRONIA, 2, 4);
    assert(primeira == 2);
    assert(selector.ultimo(FACE_IRONIA) == 2);

    for (uint32_t aleatorio = 0; aleatorio < 12; ++aleatorio) {
        const uint8_t anterior = static_cast<uint8_t>(selector.ultimo(FACE_IRONIA));
        const uint8_t proxima = selector.sortear(FACE_IRONIA, aleatorio, 4);
        assert(proxima < 4);
        assert(proxima != anterior);
    }

    const uint8_t musica = selector.sortear(FACE_MUSICA, 3, 4);
    assert(musica == 3);
    assert(selector.ultimo(FACE_MUSICA) == 3);

    assert(selector.sortear(FACE_RUIDO, 7, 1) == 0);
    assert(selector.sortear(FACE_CURIOSO, 9, 0) == 0);
    assert(selector.sortear(static_cast<FaceReaction>(FACE_REACTION_COUNT), 2, 4) == 0);

    FaceSelector novasEmocoes;
    for (int valor = FACE_FOCADO; valor <= FACE_IRRITADO; ++valor) {
        const FaceReaction emocao = static_cast<FaceReaction>(valor);
        assert(novasEmocoes.ultimo(emocao) == -1);
        const uint8_t variante =
            novasEmocoes.sortear(emocao, static_cast<uint32_t>(valor), 4);
        assert(variante < 4);
        assert(novasEmocoes.ultimo(emocao) == variante);
    }
}
