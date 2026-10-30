#ifndef MADBIT_FACE_FILL_MASK_H
#define MADBIT_FACE_FILL_MASK_H

#include <stdint.h>

enum FaceFillPixelState {
    FACE_FILL_UNVISITED,
    FACE_FILL_OUTSIDE,
    FACE_FILL_ENCLOSED,
    FACE_FILL_SELECTED
};

static const uint16_t FACE_FILL_MIN_COMPONENT_PIXELS = 24;

inline bool faceBitmapPixelSet(const uint8_t* bitmap, uint16_t pixel) {
    return (bitmap[pixel / 8] & (1U << (pixel % 8))) != 0;
}

inline uint16_t buildFaceFillMask(
    const uint8_t* bitmap, uint8_t width, uint8_t height,
    uint8_t* state, uint16_t* queue) {
    if (!bitmap || !state || !queue || width < 3 || height < 3) return 0;

    const uint16_t pixelCount = static_cast<uint16_t>(width) * height;
    for (uint16_t i = 0; i < pixelCount; ++i) {
        state[i] = FACE_FILL_UNVISITED;
    }

    uint16_t tail = 0;
    for (uint8_t x = 0; x < width; ++x) {
        const uint16_t top = x;
        const uint16_t bottom = static_cast<uint16_t>(height - 1) * width + x;
        if (!faceBitmapPixelSet(bitmap, top) &&
            state[top] == FACE_FILL_UNVISITED) {
            state[top] = FACE_FILL_OUTSIDE;
            queue[tail++] = top;
        }
        if (!faceBitmapPixelSet(bitmap, bottom) &&
            state[bottom] == FACE_FILL_UNVISITED) {
            state[bottom] = FACE_FILL_OUTSIDE;
            queue[tail++] = bottom;
        }
    }
    for (uint8_t y = 1; y + 1 < height; ++y) {
        const uint16_t left = static_cast<uint16_t>(y) * width;
        const uint16_t right = left + width - 1;
        if (!faceBitmapPixelSet(bitmap, left) &&
            state[left] == FACE_FILL_UNVISITED) {
            state[left] = FACE_FILL_OUTSIDE;
            queue[tail++] = left;
        }
        if (!faceBitmapPixelSet(bitmap, right) &&
            state[right] == FACE_FILL_UNVISITED) {
            state[right] = FACE_FILL_OUTSIDE;
            queue[tail++] = right;
        }
    }

    uint16_t head = 0;
    while (head < tail) {
        const uint16_t pixel = queue[head++];
        const uint8_t x = pixel % width;
        const uint8_t y = pixel / width;
        const uint16_t neighbors[4] = {
            x ? static_cast<uint16_t>(pixel - 1) : pixel,
            x + 1 < width ? static_cast<uint16_t>(pixel + 1) : pixel,
            y ? static_cast<uint16_t>(pixel - width) : pixel,
            y + 1 < height ? static_cast<uint16_t>(pixel + width) : pixel
        };
        for (uint8_t i = 0; i < 4; ++i) {
            const uint16_t neighbor = neighbors[i];
            if (neighbor == pixel || faceBitmapPixelSet(bitmap, neighbor) ||
                state[neighbor] != FACE_FILL_UNVISITED) {
                continue;
            }
            state[neighbor] = FACE_FILL_OUTSIDE;
            queue[tail++] = neighbor;
        }
    }

    uint16_t selectedPixels = 0;
    for (uint16_t seed = 0; seed < pixelCount; ++seed) {
        if (faceBitmapPixelSet(bitmap, seed) ||
            state[seed] != FACE_FILL_UNVISITED) {
            continue;
        }
        const uint16_t componentStart = tail;
        state[seed] = FACE_FILL_ENCLOSED;
        queue[tail++] = seed;
        head = componentStart;
        while (head < tail) {
            const uint16_t pixel = queue[head++];
            const uint8_t x = pixel % width;
            const uint8_t y = pixel / width;
            const uint16_t neighbors[4] = {
                x ? static_cast<uint16_t>(pixel - 1) : pixel,
                x + 1 < width ? static_cast<uint16_t>(pixel + 1) : pixel,
                y ? static_cast<uint16_t>(pixel - width) : pixel,
                y + 1 < height ? static_cast<uint16_t>(pixel + width) : pixel
            };
            for (uint8_t i = 0; i < 4; ++i) {
                const uint16_t neighbor = neighbors[i];
                if (neighbor == pixel || faceBitmapPixelSet(bitmap, neighbor) ||
                    state[neighbor] != FACE_FILL_UNVISITED) {
                    continue;
                }
                state[neighbor] = FACE_FILL_ENCLOSED;
                queue[tail++] = neighbor;
            }
        }
        const uint16_t componentSize = tail - componentStart;
        if (componentSize >= FACE_FILL_MIN_COMPONENT_PIXELS) {
            for (uint16_t i = componentStart; i < tail; ++i) {
                state[queue[i]] = FACE_FILL_SELECTED;
            }
            selectedPixels += componentSize;
        }
    }
    return selectedPixels;
}

#endif
