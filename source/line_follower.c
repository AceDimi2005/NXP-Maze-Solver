#include "line_follower.h"

enum {
    CRUISE = 36,
    GAP_MS = 30,
    SEARCH_MS = 220,
    CROSSING_MS = 110
};

bool line_centered(uint8_t raw)
{
    uint8_t mask = (raw & 1U) ? (uint8_t)~raw : raw;
    /* Only the middle four sensors may be over the line. */
    if ((mask & 0xC3U) || !(mask & 0x18U)) {
        return false;
    }
    while (!(mask & 1U)) {
        mask >>= 1;
    }
    return (mask & (mask + 1U)) == 0U;  /* One contiguous group. */
}

bool follower_start(Follower *state, uint8_t raw)
{
    *state = (Follower){0};
    if (!line_centered(raw)) {
        return false;
    }
    state->background = (raw & 1U) ? 0xFFU : 0U;
    state->running = true;
    return true;
}

static uint8_t duty(int value)
{
    if (value < 0) return 0;
    if (value > MAX_DUTY) return MAX_DUTY;
    return (uint8_t)value;
}

Drive follower_step(Follower *state, uint8_t raw)
{
    if (!state->running) return (Drive){0, 0};

    uint8_t mask = raw ^ state->background;
    int sum = 0;
    int count = 0;
    for (int i = 0; i < 8; ++i) {
        if (mask & (1U << i)) {
            sum += 2 * i - 7;  /* -7,-5,-3,-1,+1,+3,+5,+7 */
            ++count;
        }
    }

    if (count == 0 || count >= 6) {
        /* Bound the entire interval even if wide and empty readings alternate. */
        state->ambiguous_ms += CONTROL_MS;
        state->derivative = 0;
        if (state->ambiguous_ms >= (count ? CROSSING_MS : SEARCH_MS)) {
            state->running = false;
            return (Drive){0, 0};
        }
        if (count || state->ambiguous_ms <= GAP_MS) return (Drive){26, 26};
        if (state->previous < 0) return (Drive){0, 35};
        if (state->previous > 0) return (Drive){35, 0};
        state->running = false;
        return (Drive){0, 0};
    }

    int error = sum / count;
    int magnitude = error < 0 ? -error : error;
    /* Filter the derivative to limit kicks as a digital sensor changes state. */
    int delta = state->ambiguous_ms ? 0 : error - state->previous;
    state->derivative = (2 * state->derivative + 9 * delta) / 3;
    state->previous = error;
    state->ambiguous_ms = 0;
    int turn = 5 * error + state->derivative;
    int speed = CRUISE - 2 * magnitude;
    return (Drive){duty(speed + turn), duty(speed - turn)};
}

Drive control_step(RunControl *control, bool on, uint8_t raw)
{
    /* After boot, any failed start or a loss, require a fresh OFF -> ON. */
    if (!on) {
        control->follower.running = false;
        control->start_ms = 0;
        control->centered_ms = 0;
        if (control->off_ms < 100) control->off_ms += CONTROL_MS;
        if (control->off_ms >= 100) control->armed = true;
    } else {
        control->off_ms = 0;
        if (control->armed) {
            control->start_ms += CONTROL_MS;
            control->centered_ms = line_centered(raw) ? control->centered_ms + CONTROL_MS : 0;
            if (control->start_ms >= 1000) {
                control->armed = false;
                if (control->centered_ms >= 100) follower_start(&control->follower, raw);
            }
        }
    }
    return follower_step(&control->follower, raw);
}
