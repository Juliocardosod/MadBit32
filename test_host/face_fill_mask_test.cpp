#include <assert.h>
#include <stdint.h>
#include "personality/FaceFillMask.h"

static void setPixel(uint8_t* bitmap, uint8_t width,
                     uint8_t x, uint8_t y) {
    const uint16_t pixel = static_cast<uint16_t>(y) * width + x;
    bitmap[pixel / 8] |= static_cast<uint8_t>(1U << (pixel % 8));
}

int main() {
    const uint8_t width = 11;
    const uint8_t height = 8;
    uint8_t bitmap[(width * height + 7) / 8] = {};
    uint8_t state[width * height];
    uint16_t queue[width * height];

    for (uint8_t x = 1; x <= 5; ++x) {
        setPixel(bitmap, width, x, 1);
        setPixel(bitmap, width, x, 5);
    }
    for (uint8_t y = 1; y <= 5; ++y) {
        setPixel(bitmap, width, 1, y);
        setPixel(bitmap, width, 5, y);
    }
    setPixel(bitmap, width, 3, 3);  // Detalhe preto dentro da face.

    for (uint8_t x = 7; x <= 9; ++x) {
        setPixel(bitmap, width, x, 2);
        setPixel(bitmap, width, x, 4);
    }
    setPixel(bitmap, width, 7, 3);
    setPixel(bitmap, width, 9, 3);

    assert(buildLargestFaceFillMask(bitmap, width, height, state, queue) == 8);
    assert(state[2 * width + 2] == FACE_FILL_SELECTED);
    assert(state[3 * width + 3] == FACE_FILL_UNVISITED);
    assert(state[3 * width + 8] == FACE_FILL_ENCLOSED);
    assert(state[0] == FACE_FILL_OUTSIDE);
}
