
#ifndef PARK_LOGIC_H
#define PARK_LOGIC_H

#include <stdint.h>
#include <stdbool.h>

/* Calculo de distancia compensado por temperatura.
 * Distancia en mm y temperatura en centesimas
 * de grado Celsius.
 */
static inline uint32_t park_distance(uint32_t us, int32_t tc)
{
    int32_t speed = 331300 + (606 * tc) / 100;

    return (uint32_t)(((uint64_t)us * (uint32_t)speed
                       + 1000000U) / 2000000U);
}

/* Conversion del ADC a un umbral entre 10 y 100 cm */
static inline unsigned park_threshold(uint32_t raw)
{
    return 10U + (raw * 90U + 32767U) / 65535U;
}

/* Control de intensidad del LED blanco mediante PWM */
static inline unsigned park_duty(uint32_t mm)
{
    return mm >= 1000U ? 0U : (1000U - mm) / 10U;
}

/* Control del LED rojo con histeresis de 5 cm */
static inline bool park_alarm(bool prior, uint32_t mm,
                              unsigned cm)
{
    return prior ? mm < (cm + 5U) * 10U
                 : mm <= cm * 10U;
}

/* Conversion de distancia a valor digital del DAC */
static inline unsigned park_dac(uint32_t mm)
{
    return mm >= 3000U ? 3723U
                       : (unsigned)((mm * 3723U + 1500U)
                                    / 3000U);
}

#endif
