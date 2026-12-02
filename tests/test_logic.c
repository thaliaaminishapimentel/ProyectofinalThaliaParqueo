
#include <assert.h>
#include <stdio.h>
#include "park_logic.h"

/* Pruebas de distancia y compensacion por temperatura */
static void test_distance(void)
{
    assert(park_distance(0U, 2000) == 0U);

    assert(park_distance(2912U, 2000) == 500U);

    assert(park_distance(2912U, 3000) >
           park_distance(2912U, 2000));

    assert(park_distance(2912U, 1000) <
           park_distance(2912U, 2000));
}

/* Pruebas de conversion del ADC a umbral */
static void test_threshold(void)
{
    assert(park_threshold(0U) == 10U);
    assert(park_threshold(32768U) == 55U);
    assert(park_threshold(65535U) == 100U);
}

/* Pruebas del ciclo de trabajo PWM */
static void test_pwm(void)
{
    assert(park_duty(0U) == 100U);
    assert(park_duty(250U) == 75U);
    assert(park_duty(500U) == 50U);
    assert(park_duty(1000U) == 0U);
    assert(park_duty(1500U) == 0U);
}

/* Pruebas de activacion e histeresis de la alarma */
static void test_alarm(void)
{
    assert(park_alarm(false, 299U, 30U));
    assert(park_alarm(false, 300U, 30U));

    assert(!park_alarm(false, 301U, 30U));
    assert(!park_alarm(false, 340U, 30U));

    assert(park_alarm(true, 340U, 30U));
    assert(park_alarm(true, 349U, 30U));

    assert(!park_alarm(true, 350U, 30U));
    assert(!park_alarm(true, 400U, 30U));
}

/* Pruebas de conversion digital para el DAC */
static void test_dac(void)
{
    assert(park_dac(0U) == 0U);
    assert(park_dac(500U) == 621U);
    assert(park_dac(1000U) == 1241U);
    assert(park_dac(2000U) == 2482U);
    assert(park_dac(3000U) == 3723U);
    assert(park_dac(4000U) == 3723U);
}

/* Ejecucion de todas las pruebas unitarias */
int main(void)
{
    test_distance();
    test_threshold();
    test_pwm();
    test_alarm();
    test_dac();

    puts("OK: 26 comprobaciones de ParkSense superadas.");

    return 0;
}
