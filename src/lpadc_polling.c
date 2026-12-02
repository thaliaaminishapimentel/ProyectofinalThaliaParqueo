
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
#include "park_logic.h"

/* Variables de temporizacion */
static volatile uint32_t ms;

/* Variables del ADC */
static uint32_t adc_sum;
static unsigned adc_n;
static unsigned threshold = 30U;
static bool adc_pending;

/* Interrupcion del temporizador */
static void tick(uint32_t flags)
{
    (void)flags;
    ++ms;
}

static ctimer_callback_t tick_cb = tick;

/* Configuracion del temporizador CTIMER2 */
static void timers_init(void)
{
    ctimer_config_t c;
    ctimer_match_config_t match = {0};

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

/* Programa principal */
int main(void)
{
    BOARD_InitHardware();

    adc_init();
    timers_init();

    uint32_t report_at = 0U;

    PRINTF("ParkSense iniciado\r\n");

    for (;;)
    {
        uint32_t now = ms;

        adc_service(now);

        /* Reporte temporal cada segundo */
        if ((uint32_t)(now - report_at) >= 1000U)
        {
            report_at = now;

            PRINTF("t=%lu;THR=%u\r\n",
                   (unsigned long)now,
                   threshold);
        }
    }
}
