#pragma once
#include <stdbool.h>
#include <stddef.h>

typedef struct {
    int x, y, w, h;
    char buf[256];
    size_t len;
    bool focused;
} TextBox;

typedef struct {
    int x, y, w, h;
    const char *label;
} Button;

static inline bool point_in_rect(int px, int py, int x, int y, int w, int h) {
    return (px >= x && px <= x + w && py >= y && py <= y + h);
}