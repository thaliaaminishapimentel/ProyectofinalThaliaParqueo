
#include "fsl_common.h"
#include "fsl_clock.h"
#include "fsl_reset.h"
#include "fsl_port.h"
#include "fsl_gpio.h"
#include "pin_mux.h"

static const port_pin_config_t digital = {
    kPORT_PullDisable,
    kPORT_LowPullResistor,
    kPORT_FastSlewRate,
    kPORT_PassiveFilterDisable,
    kPORT_OpenDrainDisable,
    kPORT_LowDriveStrength,
    kPORT_NormalDriveStrength,
    kPORT_MuxAlt0,
    kPORT_InputBufferEnable,
    kPORT_InputNormal,
    kPORT_UnlockRegister
};

void Park_PwmMux(int enabled)
{
    port_pin_config_t p = digital;

    p.mux = enabled ? kPORT_MuxAlt4 : kPORT_MuxAlt0;

    PORT_SetPinConfig(PORT3, 12U, &p);
}

void BOARD_InitBootPins(void)
{
    BOARD_InitPins();
}

void BOARD_InitPins(void)
{
    /* Habilitacion de relojes GPIO y PORT */
    CLOCK_EnableClock(kCLOCK_GateGPIO1);
    CLOCK_EnableClock(kCLOCK_GateGPIO3);

    CLOCK_EnableClock(kCLOCK_GatePORT0);
    CLOCK_EnableClock(kCLOCK_GatePORT1);
    CLOCK_EnableClock(kCLOCK_GatePORT2);
    CLOCK_EnableClock(kCLOCK_GatePORT3);

    /* Liberacion de reset de perifericos */
    RESET_ReleasePeripheralReset(kGPIO1_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kGPIO3_RST_SHIFT_RSTn);

    RESET_ReleasePeripheralReset(kPORT0_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kPORT1_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kPORT2_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kPORT3_RST_SHIFT_RSTn);

    RESET_ReleasePeripheralReset(kLPUART0_RST_SHIFT_RSTn);

    port_pin_config_t p = digital;

    /* Comunicacion UART */
    p.mux = kPORT_MuxAlt2;
    p.pullSelect = kPORT_PullUp;

    PORT_SetPinConfig(PORT0, 2U, &p);
    PORT_SetPinConfig(PORT0, 3U, &p);

    /* Comunicacion I2C */
    PORT_SetPinConfig(PORT0, 16U, &p);
    PORT_SetPinConfig(PORT0, 17U, &p);

    /* Entradas y salidas analogicas */
    p = digital;
    p.inputBuffer = kPORT_InputBufferDisable;

    PORT_SetPinConfig(PORT1, 10U, &p);
    PORT_SetPinConfig(PORT2, 2U, &p);

    /* Pulsador SW2 */
    p = digital;
    p.pullSelect = kPORT_PullUp;

    PORT_SetPinConfig(PORT1, 7U, &p);

    /* Captura ECHO del sensor ultrasonico */
    p = digital;
    p.mux = kPORT_MuxAlt4;

    PORT_SetPinConfig(PORT1, 14U, &p);

    /* TRIG y LED rojo de alarma */
    PORT_SetPinConfig(PORT3, 1U, &digital);
    PORT_SetPinConfig(PORT3, 31U, &digital);

    /* LED blanco controlado mediante PWM */
    Park_PwmMux(0);

    const gpio_pin_config_t out = {
        kGPIO_DigitalOutput, 0U
    };

    const gpio_pin_config_t in = {
        kGPIO_DigitalInput, 0U
    };

    GPIO_PinInit(GPIO3, 1U, &out);
    GPIO_PinInit(GPIO3, 31U, &out);
    GPIO_PinInit(GPIO3, 12U, &out);
    GPIO_PinInit(GPIO1, 7U, &in);
}
