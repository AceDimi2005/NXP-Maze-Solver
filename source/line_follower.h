#ifndef LINE_FOLLOWER_H
#define LINE_FOLLOWER_H

#include <stdbool.h>
#include <stdint.h>

enum { CONTROL_MS = 5, MAX_DUTY = 55 };

typedef struct {
    bool running;
    uint8_t background;
    int previous;
    int derivative;
    unsigned ambiguous_ms;
} Follower;

typedef struct {
    uint8_t left;
    uint8_t right;
} Drive;

typedef struct {
    Follower follower;
    unsigned off_ms;
    unsigned start_ms;
    unsigned centered_ms;
    bool armed;
} RunControl;

Drive control_step(RunControl *control, bool on, uint8_t raw);

/* Bit 0 is leftmost. Acquire polarity only on a narrow, centered line. */
bool line_centered(uint8_t raw);
bool follower_start(Follower *state, uint8_t raw);
Drive follower_step(Follower *state, uint8_t raw);

#endif
