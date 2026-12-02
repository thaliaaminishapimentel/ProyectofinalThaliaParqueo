
/* ParkSense - Sistema de asistencia de estacionamiento */

#include <stdint.h>
#include <stdbool.h>
#include "board.h"
#include "app.h"
#include "pin_mux.h"
#include "fsl_common.h"
#include "fsl_clock.h"
#include "fsl_reset.h"
#include "fsl_ctimer.h"
#include "fsl_debug_console.h"
#include "fsl_lpadc.h"
#include "fsl_gpio.h"
#include "fsl_inputmux.h"
#include "fsl_dac.h"
#include "park_logic.h"

#define TRIG 1U
#define LED_ALARM 31U
#define BUTTON 7U

/* Variables de temporizacion */
static volatile uint32_t ms;

/* Variables del sensor ultrasonico */
static volatile uint32_t rise, pulse;
static volatile uint8_t echo_state;

static uint32_t mm, ping_at;
static unsigned failures;
static bool valid, fault, alarm;

/* Variables del pulsador y estados */
static volatile bool button_edge;
static bool paused;

/* Variables de control PWM */
static unsigned pwm_last = 101U;

/* Variables del ADC */
static uint32_t adc_sum;
static unsigned adc_n;
static unsigned threshold = 30U;
static bool adc_pending;

/* Interrupcion periodica de 1 ms */
static void tick(uint32_t flags)
{
    (void)flags;
    ++ms;
}

static ctimer_callback_t tick_cb = tick;

/* Captura de los flancos de la senal ECHO */
static void echo_cb(uint32_t flags)
{
    (void)flags;

    uint32_t t = CTIMER_GetCaptureValue(
        CTIMER0, kCTIMER_Capture_0);

    if (echo_state == 1U)
    {
        rise = t;
        echo_state = 2U;

        CTIMER_EnableRisingEdgeCapture(
            CTIMER0, kCTIMER_Capture_0, false);

        CTIMER_EnableFallingEdgeCapture(
            CTIMER0, kCTIMER_Capture_0, true);
    }
    else if (echo_state == 2U)
    {
        pulse = t - rise;
        echo_state = 3U;

        CTIMER_EnableFallingEdgeCapture(
            CTIMER0, kCTIMER_Capture_0, false);
    }
}

static ctimer_callback_t capture_cb = echo_cb;

/* Interrupcion GPIO del pulsador SW2 */
void GPIO1_IRQHandler(void)
{
    uint32_t flags =
        GPIO_GpioGetInterruptFlags(GPIO1);

    GPIO_GpioClearInterruptFlags(GPIO1, flags);

    if (flags & (1UL << BUTTON))
    {
        button_edge = true;
    }

    SDK_ISR_EXIT_BARRIER;
}

/* Configuracion de temporizadores */
static void timers_init(void)
{
    ctimer_config_t c;
    ctimer_match_config_t match = {0};

    /* CTIMER2: base de tiempo de 1 ms */
    CLOCK_AttachClk(kFRO_HF_to_CTIMER2);
    CLOCK_SetClockDiv(kCLOCK_DivCTIMER2, 1U);

    RESET_ReleasePeripheralReset(
        kCTIMER2_RST_SHIFT_RSTn);

    CTIMER_GetDefaultConfig(&c);
    CTIMER_Init(CTIMER2, &c);

    match.matchValue =
        CLOCK_GetCTimerClkFreq(2U) / 1000U;

    match.enableCounterReset = true;
    match.enableInterrupt = true;

    CTIMER_RegisterCallBack(
        CTIMER2, &tick_cb, kCTIMER_SingleCallback);

    CTIMER_SetupMatch(
        CTIMER2, kCTIMER_Match_0, &match);

    EnableIRQ(CTIMER2_IRQn);
    CTIMER_StartTimer(CTIMER2);

    /* CTIMER0: captura del sensor ultrasonico */
    CLOCK_AttachClk(kFRO_HF_to_CTIMER0);
    CLOCK_SetClockDiv(kCLOCK_DivCTIMER0, 1U);

    RESET_ReleasePeripheralReset(
        kCTIMER0_RST_SHIFT_RSTn);

    CLOCK_EnableClock(kCLOCK_GateINPUTMUX0);

    RESET_ReleasePeripheralReset(
        kINPUTMUX0_RST_SHIFT_RSTn);

    /* Entrada ECHO correspondiente al pin P1_14 */
    INPUTMUX_AttachSignal(
        INPUTMUX0, 0U,
        kINPUTMUX_CtimerInp10ToTimer0Captsel);

    CTIMER_GetDefaultConfig(&c);

    /* Resolucion de captura de 1 microsegundo */
    c.prescale =
        CLOCK_GetCTimerClkFreq(0U) / 1000000U - 1U;

    CTIMER_Init(CTIMER0, &c);

    CTIMER_RegisterCallBack(
        CTIMER0, &capture_cb,
        kCTIMER_SingleCallback);

    EnableIRQ(CTIMER0_IRQn);
    CTIMER_StartTimer(CTIMER0);

    /* CTIMER1: generacion de PWM para el LED blanco */
    CLOCK_AttachClk(kFRO_HF_to_CTIMER1);
    CLOCK_SetClockDiv(kCLOCK_DivCTIMER1, 1U);

    RESET_ReleasePeripheralReset(
        kCTIMER1_RST_SHIFT_RSTn);

    CTIMER_GetDefaultConfig(&c);
    CTIMER_Init(CTIMER1, &c);

    /* Configuracion de PWM a 1 kHz */
    (void)CTIMER_SetupPwm(
        CTIMER1,
        kCTIMER_Match_3,
        kCTIMER_Match_2,
        25U,
        1000U,
        CLOCK_GetCTimerClkFreq(1U),
        false);

    CTIMER_StartTimer(CTIMER1);
}

/* Inicializacion del convertidor DAC0 */
static void dac_init(void)
{
    dac_config_t c;

    CLOCK_AttachClk(kFRO12M_to_DAC0);
    CLOCK_SetClockDiv(kCLOCK_DivDAC0, 1U);

    RESET_ReleasePeripheralReset(
        kDAC0_RST_SHIFT_RSTn);

    /* Habilitacion de alimentacion analogica */
    SPC0->ACTIVE_CFG1 |= 0x10U;

    DAC_GetDefaultConfig(&c);

    c.referenceVoltageSource =
        kDAC_ReferenceVoltageSourceAlt1;

    DAC_Init(DAC0, &c);
    DAC_Enable(DAC0, true);

    DAC_SetData(DAC0, 0U);
}

/* Inicializacion del ADC1 */
static void adc_init(void)
{
    lpadc_config_t c;
    lpadc_conv_command_config_t cmd;
    lpadc_conv_trigger_config_t trig;

    LPADC_GetDefaultConfig(&c);

#if defined(FSL_FEATURE_LPADC_HAS_CFG_PWRSEL) && FSL_FEATURE_LPADC_HAS_CFG_PWRSEL
    c.powerLevelMode = kLPADC_PowerLevelAlt4;
#endif

    c.enableAnalogPreliminary = true;

#if !(defined(FSL_FEATURE_LPADC_HAS_CFG_REFSEL) && (FSL_FEATURE_LPADC_HAS_CFG_REFSEL == 0U))
    c.referenceVoltageSource =
        kLPADC_ReferenceVoltageAlt3;
#endif

    LPADC_Init(ADC1, &c);

    /* Calibracion del ADC */
#if defined(FSL_FEATURE_LPADC_HAS_CTRL_CALOFS) && FSL_FEATURE_LPADC_HAS_CTRL_CALOFS
    LPADC_DoOffsetCalibration(ADC1);
#endif

#if (defined(FSL_FEATURE_LPADC_HAS_CTRL_CAL_REQ) && FSL_FEATURE_LPADC_HAS_CTRL_CAL_REQ) || (defined(FSL_FEATURE_LPADC_HAS_CFG_CALOFS) && FSL_FEATURE_LPADC_HAS_CFG_CALOFS)
    SDK_DelayAtLeastUs(1U, SystemCoreClock);
    LPADC_DoAutoCalibration(ADC1);
#endif

    /* Configuracion del canal analogico 8 */
    LPADC_GetDefaultConvCommandConfig(&cmd);

    cmd.channelNumber = 8U;
    cmd.conversionResolutionMode =
        kLPADC_ConversionResolutionHigh;

    LPADC_SetConvCommandConfig(ADC1, 1U, &cmd);

    /* Disparo de conversion por software */
    LPADC_GetDefaultConvTriggerConfig(&trig);

    trig.targetCommandId = 1U;
    trig.enableHardwareTrigger = false;

    LPADC_SetConvTriggerConfig(ADC1, 0U, &trig);
}

/* Lectura periodica del potenciometro */
static void adc_service(uint32_t now)
{
    static uint32_t last;
    lpadc_conv_result_t r;

    if (adc_pending)
    {
        bool ready;

#if defined(FSL_FEATURE_LPADC_FIFO_COUNT) && (FSL_FEATURE_LPADC_FIFO_COUNT == 2U)
        ready = LPADC_GetConvResult(ADC1, &r, 0U);
#else
        ready = LPADC_GetConvResult(ADC1, &r);
#endif

        if (ready)
        {
            adc_pending = false;
            adc_sum += r.convValue;

            /* Promedio de ocho muestras */
            if (++adc_n == 8U)
            {
                threshold =
                    park_threshold(adc_sum / 8U);

                adc_sum = 0U;
                adc_n = 0U;
            }
        }
    }

    /* Nueva conversion cada 12 ms */
    if (!adc_pending &&
        (uint32_t)(now - last) >= 12U)
    {
        last = now;
        adc_pending = true;

        LPADC_DoSoftwareTrigger(ADC1, 1U);
    }
}

/* Servicio periodico del sensor ultrasonico */
static void sonar_service(uint32_t now)
{
    /* Procesamiento del pulso recibido */
    if (echo_state == 3U)
    {
        uint32_t p = pulse;
        echo_state = 0U;

        if (p >= 100U && p <= 30000U)
        {
            /* Temperatura provisional de 20 grados */
            mm = park_distance(p, 2000);

            valid = true;
            failures = 0U;
        }
        else
        {
            valid = false;

            if (failures < 5U)
            {
                ++failures;
            }
        }
    }

    /* Tiempo maximo de espera de ECHO */
    if ((echo_state == 1U || echo_state == 2U) &&
        (uint32_t)(now - ping_at) >= 30U)
    {
        DisableIRQ(CTIMER0_IRQn);

        if (echo_state != 3U)
        {
            echo_state = 0U;

            CTIMER0->CCR = 0U;
            CTIMER0->IR = 1UL << 4U;

            valid = false;

            if (failures < 5U)
            {
                ++failures;
            }
        }

        EnableIRQ(CTIMER0_IRQn);
    }

    /* Nueva medicion cada 70 ms */
    if (echo_state == 0U &&
        (uint32_t)(now - ping_at) >= 70U)
    {
        ping_at = now;

        DisableIRQ(CTIMER0_IRQn);

        CTIMER0->CCR = 0U;
        CTIMER0->IR = 1UL << 4U;

        echo_state = 1U;

        CTIMER_SetupCapture(
            CTIMER0,
            kCTIMER_Capture_0,
            kCTIMER_Capture_RiseEdge,
            true);

        EnableIRQ(CTIMER0_IRQn);

        /* Generacion del pulso TRIG de 12 us */
        GPIO_PinWrite(GPIO3, TRIG, 1U);

        SDK_DelayAtLeastUs(12U, SystemCoreClock);

        GPIO_PinWrite(GPIO3, TRIG, 0U);
    }

    /* Deteccion de cinco mediciones fallidas */
    if (failures >= 5U)
    {
        fault = true;
    }
}

/* Actualizacion del ciclo de trabajo PWM */
static void pwm_set(unsigned d)
{
    if (d == pwm_last)
    {
        return;
    }

    pwm_last = d;

    /* Control directo para los valores extremos */
    if (d == 0U || d == 100U)
    {
        GPIO_PinWrite(GPIO3, 12U, d == 100U);

        Park_PwmMux(0);
    }
    else
    {
        /* Actualizacion del ciclo de trabajo */
        (void)CTIMER_UpdatePwmDutycycle(
            CTIMER1,
            kCTIMER_Match_3,
            kCTIMER_Match_2,
            (uint8_t)d);

        Park_PwmMux(1);
    }
}

/* Identificacion del estado actual */
static const char *mode(void)
{
    if (fault)
    {
        return "FALLA";
    }

    if (paused)
    {
        return "PAUSA";
    }

    return "AUTO";
}

/* Control de alertas visuales y salida analogica */
static void outputs(void)
{
    /* LED rojo con histeresis de 5 cm */
    alarm = !paused && !fault && valid &&
            park_alarm(alarm, mm, threshold);

    GPIO_PinWrite(
        GPIO3, LED_ALARM, alarm ? 1U : 0U);

    /* Desactivacion del PWM en pausa o falla */
    pwm_set(
        (paused || fault) ? 0U :
        valid ? park_duty(mm) : 0U);

    /* Salida DAC proporcional a la distancia */
    static unsigned last_dac = 4096U;

    unsigned d = valid ? park_dac(mm) : 0U;

    if (d != last_dac)
    {
        DAC_SetData(DAC0, d);
        last_dac = d;
    }
}

/* Servicio del pulsador SW2 con antirrebote */
static void button_service(uint32_t now)
{
    static bool stable;
    static bool candidate;
    static bool tracking = true;
    static uint32_t changed;

    /* Deteccion de un cambio mediante interrupcion */
    if (button_edge)
    {
        button_edge = false;
        tracking = true;
    }

    if (!tracking)
    {
        return;
    }

    /* Pulsador activo en nivel bajo */
    bool pressed =
        GPIO_PinRead(GPIO1, BUTTON) == 0U;

    if (pressed != candidate)
    {
        candidate = pressed;
        changed = now;
    }

    /* Validacion del estado durante 30 ms */
    if ((uint32_t)(now - changed) >= 30U)
    {
        if (stable != candidate)
        {
            stable = candidate;

            if (stable)
            {
                /* Recuperacion del estado de falla */
                if (fault)
                {
                    fault = false;
                    failures = 0U;
                }
                else
                {
                    /* Alternar entre AUTO y PAUSA */
                    paused = !paused;
                }
            }
        }

        tracking = false;
    }
}

/* Programa principal */
int main(void)
{
    BOARD_InitHardware();

    adc_init();
    timers_init();
    dac_init();

    /* Configuracion de interrupcion del pulsador SW2 */
    GPIO_GpioClearInterruptFlags(
        GPIO1, 1UL << BUTTON);

    GPIO_SetPinInterruptConfig(
        GPIO1, BUTTON, kGPIO_InterruptEitherEdge);

    EnableIRQ(GPIO1_IRQn);

    uint32_t report_at = 0U;

    PRINTF("ParkSense iniciado\r\n");

    for (;;)
    {
        uint32_t now = ms;

        sonar_service(now);
        adc_service(now);
        button_service(now);
        outputs();

        /* Reporte periodico del sistema */
        if ((uint32_t)(now - report_at) >= 1000U)
        {
            report_at = now;

            PRINTF(
                "t=%lu;Dmm=%lu;VALID=%u;THR=%u;MODE=%s;ALARM=%u;PWM=%u;DAC=%u\r\n",
                (unsigned long)now,
                (unsigned long)mm,
                valid ? 1U : 0U,
                threshold,
                mode(),
                alarm ? 1U : 0U,
                pwm_last,
                valid ? park_dac(mm) : 0U);
        }
    }
}
