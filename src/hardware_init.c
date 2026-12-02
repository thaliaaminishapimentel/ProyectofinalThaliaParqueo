
#include "pin_mux.h"
#include "board.h"
#include "clock_config.h"
#include "fsl_clock.h"
#include "fsl_reset.h"

void BOARD_InitHardware(void)
{
    BOARD_InitPins();
    BOARD_InitBootClocks();

    RESET_ReleasePeripheralReset(kADC1_RST_SHIFT_RSTn);

    CLOCK_AttachClk(kFRO12M_to_ADC1);
    CLOCK_SetClockDiv(kCLOCK_DivADC1, 1U);

    BOARD_InitDebugConsole();
}
