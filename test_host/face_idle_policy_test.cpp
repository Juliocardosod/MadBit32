#include <assert.h>
#include "personality/FaceIdlePolicy.h"

int main() {
    assert(!FaceIdlePolicy::shouldAlternate(FACE_IRONIA, false, 44999, 90000));
    assert(FaceIdlePolicy::shouldAlternate(FACE_IRONIA, false, 45000, 90000));
    assert(!FaceIdlePolicy::shouldAlternate(FACE_IRONIA, true, 0, 89999));
    assert(FaceIdlePolicy::shouldAlternate(FACE_IRONIA, true, 0, 90000));
    assert(!FaceIdlePolicy::shouldAlternate(FACE_CURIOSO, true, 300000, 90000));

    assert(FaceIdlePolicy::alternateFace(false, 299999) == FACE_CURIOSO);
    assert(FaceIdlePolicy::alternateFace(false, 300000) == FACE_SONOLENTO);
    assert(FaceIdlePolicy::alternateFace(true, 0) == FACE_SONOLENTO);
    assert(FaceIdlePolicy::alternateDurationMs() == 1500);
}
