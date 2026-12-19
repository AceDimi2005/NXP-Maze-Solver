/*
 * Copyright 2016-2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include "board.h"
#include "peripherals.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "fsl_debug_console.h"
#include "robot.h"

static volatile uint32_t ticks;

void SysTick_Handler(void)
{
    ++ticks;
}

int main(void)
{
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitBootPeripherals();
    bool ready = robot_init();
    BOARD_InitDebugConsole();
    if (!ready || SysTick_Config(SystemCoreClock / (1000U / CONTROL_MS)) != 0U) {
        PRINTF("LF timer error\r\n");
        for (;;) __WFI();
    }

    RunControl control = {0};
    uint32_t last = ticks;
    uint8_t previous = robot_sensors();
    uint8_t older = previous;

    for (;;) {
        while (ticks == last) __WFI();
        uint32_t now = ticks;
        uint8_t dip = robot_switches();
        uint8_t sample = robot_sensors();
        uint8_t raw = (sample & previous) | (sample & older) | (previous & older);
        older = previous;
        previous = sample;

        if (now - last > 4U) control = (RunControl){0};
        last = now;
        Drive drive = control_step(&control, (dip & 1U) != 0U, raw);
        robot_drive(drive);

        /* Blink while a centered start is possible, even without USB. */
        bool centered = line_centered(raw);
        bool blink = control.armed && centered && ((now / (200 / CONTROL_MS)) & 1U);
        GPIO_PinWrite(BOARD_LED_RED_GPIO, BOARD_LED_RED_GPIO_PIN, blink ? LOGIC_LED_ON : LOGIC_LED_OFF);
        if (!control.follower.running && now % (250 / CONTROL_MS) == 0) {
            PRINTF("LF %s DIP=%x raw=%02x center=%d PWM=0,0\r\n",
                   !control.armed ? "LOCK" : control.start_ms ? "WAIT" : "IDLE",
                   (unsigned)dip, (unsigned)raw, centered);
        }
    }
}
