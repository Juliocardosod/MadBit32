#include <assert.h>
#include <string.h>

#include "personality/PhraseSelector.h"

int main() {
    PhraseSelector selector;
    for (int group = PHRASES_IRONY; group < PHRASE_GROUP_COUNT; ++group) {
        const PhraseGroup category = static_cast<PhraseGroup>(group);
        const char* previous = 0;
        for (uint32_t i = 0; i < 18; ++i) {
            const char* phrase = selector.choose(category, i * 17 + 3);
            assert(phrase != 0);
            assert(strlen(phrase) <= 36);
            assert(previous == 0 || strcmp(previous, phrase) != 0);
            previous = phrase;
        }
    }
    assert(selector.lastIndex(static_cast<PhraseGroup>(PHRASE_GROUP_COUNT)) == -1);
    return 0;
}
