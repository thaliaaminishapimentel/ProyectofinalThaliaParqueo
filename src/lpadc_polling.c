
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

/* Contador global de tiempo en milisegundos */
static volatile uint32_t ms;

/* Funcion ejecutada por la interrupcion del temporizador */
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

    /* Generacion de interrupciones cada 1 ms */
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

/* Programa principal */
int main(void)
{
    BOARD_InitHardware();
    timers_init();

    uint32_t report_at = 0U;

    PRINTF("ParkSense iniciado\r\n");

    for (;;)
    {
        uint32_t now = ms;

        /* Reporte temporal cada segundo */
        if ((uint32_t)(now - report_at) >= 1000U)
        {
            report_at = now;

            PRINTF("t=%lu\r\n", (unsigned long)now);
        }
    }
}
