#include <assert.h>
#include <stdint.h>
#include "personality/FaceFillMask.h"

static void setPixel(uint8_t* bitmap, uint8_t width,
                     uint8_t x, uint8_t y) {
    const uint16_t pixel = static_cast<uint16_t>(y) * width + x;
    bitmap[pixel / 8] |= static_cast<uint8_t>(1U << (pixel % 8));
}

int main() {
    const uint8_t width = 20;
    const uint8_t height = 13;
    uint8_t bitmap[(width * height + 7) / 8] = {};
    uint8_t state[width * height];
    uint16_t queue[width * height];

    for (uint8_t x = 1; x <= 7; ++x) {
        setPixel(bitmap, width, x, 1);
        setPixel(bitmap, width, x, 7);
    }
    for (uint8_t y = 1; y <= 7; ++y) {
        setPixel(bitmap, width, 1, y);
        setPixel(bitmap, width, 7, y);
    }
    setPixel(bitmap, width, 4, 4);  // Detalhe preto dentro da face.

    for (uint8_t x = 10; x <= 16; ++x) {
        setPixel(bitmap, width, x, 1);
        setPixel(bitmap, width, x, 7);
    }
    for (uint8_t y = 1; y <= 7; ++y) {
        setPixel(bitmap, width, 10, y);
        setPixel(bitmap, width, 16, y);
    }

    for (uint8_t x = 1; x <= 3; ++x) {
        setPixel(bitmap, width, x, 9);
        setPixel(bitmap, width, x, 11);
    }
    for (uint8_t y = 9; y <= 11; ++y) {
        setPixel(bitmap, width, 1, y);
        setPixel(bitmap, width, 3, y);
    }

    assert(buildFaceFillMask(bitmap, width, height, state, queue) == 49);
    assert(state[2 * width + 2] == FACE_FILL_SELECTED);
    assert(state[4 * width + 4] == FACE_FILL_UNVISITED);
    assert(state[3 * width + 12] == FACE_FILL_SELECTED);
    assert(state[10 * width + 2] == FACE_FILL_ENCLOSED);
    assert(state[0] == FACE_FILL_OUTSIDE);
}
