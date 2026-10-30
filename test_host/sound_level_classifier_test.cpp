#include <cassert>
#include <stdint.h>
#include "routines/SoundLevelClassifier.h"

int main() {
    int16_t quiet[256];
    int16_t loud[256];
    int16_t middle[256];
    int16_t offsetQuiet[256];
    int16_t oneQuarter[256];
    int16_t betweenThresholds[256];
    int16_t twoQuarters[256];
    for (int i = 0; i < 256; ++i) {
        quiet[i] = (i % 2) ? 600 : -600;
        loud[i] = (i % 2) ? 5000 : -5000;
        middle[i] = (i % 2) ? 1400 : -1400;
        offsetQuiet[i] = (i % 2) ? 2800 : 2000;
        oneQuarter[i] = (i % 2) ? 600 : -600;
        betweenThresholds[i] = (i % 2) ? 900 : -900;
        twoQuarters[i] = (i % 2) ? 1200 : -1200;
    }

    SoundLevelClassifier classifier;
    assert(!classifier.stateKnown());
    assert(!classifier.noiseDetected());
    assert(classifier.update(quiet, 256) == NOISE_CHANGE_NONE);
    assert(classifier.update(quiet, 256) == NOISE_CHANGE_SILENCE);
    assert(classifier.stateKnown());
    assert(!classifier.noiseDetected());
    assert(classifier.update(loud, 256) == NOISE_CHANGE_NONE);
    assert(classifier.update(loud, 256) == NOISE_CHANGE_NOISE);
    assert(classifier.noiseDetected());
    assert(classifier.update(middle, 256) == NOISE_CHANGE_NONE);
    assert(classifier.update(middle, 256) == NOISE_CHANGE_NONE);
    assert(classifier.noiseDetected());
    assert(classifier.update(quiet, 256) == NOISE_CHANGE_NONE);
    assert(classifier.update(quiet, 256) == NOISE_CHANGE_SILENCE);
    assert(!classifier.noiseDetected());

    SoundLevelClassifier centeredClassifier;
    assert(centeredClassifier.update(offsetQuiet, 256) == NOISE_CHANGE_NONE);
    assert(centeredClassifier.update(offsetQuiet, 256) == NOISE_CHANGE_SILENCE);

    SoundLevelClassifier thresholdClassifier;
    assert(thresholdClassifier.update(oneQuarter, 256) == NOISE_CHANGE_NONE);
    assert(thresholdClassifier.update(oneQuarter, 256) == NOISE_CHANGE_SILENCE);
    assert(thresholdClassifier.update(betweenThresholds, 256) ==
           NOISE_CHANGE_NONE);
    assert(thresholdClassifier.update(betweenThresholds, 256) ==
           NOISE_CHANGE_NONE);
    assert(thresholdClassifier.update(twoQuarters, 256) == NOISE_CHANGE_NONE);
    assert(thresholdClassifier.update(twoQuarters, 256) == NOISE_CHANGE_NOISE);
    assert(thresholdClassifier.update(betweenThresholds, 256) ==
           NOISE_CHANGE_NONE);
    assert(thresholdClassifier.update(oneQuarter, 256) == NOISE_CHANGE_NONE);
    assert(thresholdClassifier.update(oneQuarter, 256) == NOISE_CHANGE_SILENCE);

    assert(classifier.update(0, 256) == NOISE_CHANGE_NONE);
    assert(classifier.update(quiet, 0) == NOISE_CHANGE_NONE);
}
