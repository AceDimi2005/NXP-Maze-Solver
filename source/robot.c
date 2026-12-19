#include "robot.h"
#include "board.h"
#include "fsl_clock.h"
#include "fsl_ctimer.h"
#include "fsl_gpio.h"
#include "fsl_port.h"

/* NXP Cup shield, J8. S10..S17 are listed in the kit project's pin_mux.h. */
typedef struct {
    PORT_Type *port;
    GPIO_Type *gpio;
    uint8_t pin;
} Input;

/* D1 is on the right when viewed from above. Return bit 0 on the left. */
static const Input sensors[] = {
    {PORT3, GPIO3, 21}, {PORT3, GPIO3, 19}, {PORT3, GPIO3, 17}, {PORT3, GPIO3, 18},
    {PORT1, GPIO1, 21}, {PORT3, GPIO3, 20}, {PORT4, GPIO4, 13}, {PORT3, GPIO3, 16}
};

static void input_init(Input input, enum _port_pull pull)
{
    const gpio_pin_config_t gpio = {.pinDirection = kGPIO_DigitalInput};
    const port_pin_config_t port = {
        .mux = kPORT_MuxAlt0, .inputBuffer = kPORT_InputBufferEnable, .pullSelect = pull
    };
    GPIO_PinInit(input.gpio, input.pin, &gpio);
    PORT_SetPinConfig(input.port, input.pin, &port);
}

static ctimer_match_t period, right, left;

bool robot_init(void)
{
    CLOCK_EnableClock(kCLOCK_Port0);
    CLOCK_EnableClock(kCLOCK_Gpio0);
    /* Hold both DRV8833 inputs low until PWM is running at 0%.
     * P0_27 also drives the green LED. Never call BOARD_InitLEDsPins here. */
    const gpio_pin_config_t low = {.pinDirection = kGPIO_DigitalOutput, .outputLogic = 0};
    for (unsigned pin = 24; pin <= 27; ++pin) {
        GPIO_PinInit(GPIO0, pin, &low);
        PORT_SetPinMux(PORT0, pin, kPORT_MuxAlt0);
    }

    /* Only red is free. Green shares a bridge pin and blue belongs to J7. */
    const gpio_pin_config_t led = {.pinDirection = kGPIO_DigitalOutput, .outputLogic = LOGIC_LED_OFF};
    GPIO_PinInit(BOARD_LED_RED_GPIO, BOARD_LED_RED_GPIO_PIN, &led);
    PORT_SetPinMux(PORT0, BOARD_LED_RED_GPIO_PIN, kPORT_MuxAlt0);

    CLOCK_EnableClock(kCLOCK_Port1);
    CLOCK_EnableClock(kCLOCK_Gpio1);
    CLOCK_EnableClock(kCLOCK_Port2);
    CLOCK_EnableClock(kCLOCK_Gpio2);
    CLOCK_EnableClock(kCLOCK_Port3);
    CLOCK_EnableClock(kCLOCK_Gpio3);
    CLOCK_EnableClock(kCLOCK_Port4);
    CLOCK_EnableClock(kCLOCK_Gpio4);
    for (unsigned i = 0; i < 8; ++i) input_init(sensors[i], kPORT_PullUp);
    for (unsigned pin = 4; pin <= 7; ++pin) {
        input_init((Input){PORT2, GPIO2, pin}, kPORT_PullDown);
    }

    /* Latch polarity at boot. Drive one input of each bridge with PWM
     * and hold the other low, so both polarities coast at zero duty.
     * CT0_MAT0..3 map to P0_24..27 respectively. */
    SDK_DelayAtLeastUs(1000, SystemCoreClock);
    uint8_t dip = robot_switches();
    right = (dip & 2U) ? kCTIMER_Match_0 : kCTIMER_Match_1;
    left = (dip & 8U) ? kCTIMER_Match_3 : kCTIMER_Match_2;
    period = (right == kCTIMER_Match_0) ? kCTIMER_Match_1 : kCTIMER_Match_0;
    CLOCK_AttachClk(kPLL0_to_CTIMER0);
    CLOCK_SetClkDiv(kCLOCK_DivCtimer0Clk, 1U);
    ctimer_config_t timer;
    CTIMER_GetDefaultConfig(&timer);
    CTIMER_Init(CTIMER0, &timer);
    uint32_t clock = CLOCK_GetCTimerClkFreq(0);
    if (CTIMER_SetupPwm(CTIMER0, period, right, 0, 1000, clock, false) != kStatus_Success ||
        CTIMER_SetupPwm(CTIMER0, period, left, 0, 1000, clock, false) != kStatus_Success) {
        return false;
    }
    CTIMER_StartTimer(CTIMER0);
    PORT_SetPinMux(PORT0, 24U + right, kPORT_MuxAlt4);
    PORT_SetPinMux(PORT0, 24U + left, kPORT_MuxAlt4);
    return true;
}

uint8_t robot_sensors(void)
{
    uint8_t raw = 0;
    for (unsigned i = 0; i < 8; ++i) {
        raw |= GPIO_PinRead(sensors[i].gpio, sensors[i].pin) << (7U - i);
    }
    return raw;
}

uint8_t robot_switches(void)
{
    /* RevB, physical switch numbering as printed on the blue DIP package. */
    return GPIO_PinRead(GPIO2, 5) | (GPIO_PinRead(GPIO2, 4) << 1) |
           (GPIO_PinRead(GPIO2, 7) << 2) | (GPIO_PinRead(GPIO2, 6) << 3);
}

void robot_drive(Drive drive)
{
    /* RevB as wired: J11 = right, J12 = left. Forward/coast only. */
    CTIMER_UpdatePwmDutycycle(CTIMER0, period, right, drive.right);
    CTIMER_UpdatePwmDutycycle(CTIMER0, period, left, drive.left);
}
