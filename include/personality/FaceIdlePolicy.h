#ifndef MADBIT_FACE_IDLE_POLICY_H
#define MADBIT_FACE_IDLE_POLICY_H

#include <stdint.h>
#include "FaceSelector.h"

class FaceIdlePolicy {
public:
    static bool shouldAlternate(FaceReaction current, bool offline,
                                uint32_t idleMs, uint32_t sinceLastAlternateMs) {
        const bool idleLongEnough = idleMs >= 45000UL;
        const bool intervalElapsed = sinceLastAlternateMs >= 90000UL;
        return current == FACE_IRONIA && (offline || idleLongEnough) &&
               intervalElapsed;
    }

    static FaceReaction alternateFace(bool offline, uint32_t idleMs) {
        return offline || idleMs >= 300000UL ? FACE_SONOLENTO : FACE_CURIOSO;
    }

    static uint32_t alternateDurationMs() { return 1500UL; }
};

#endif
