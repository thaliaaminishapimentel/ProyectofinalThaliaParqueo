
#ifndef PARK_I2C_H
#define PARK_I2C_H

#include "fsl_lpi2c.h"
#include "fsl_clock.h"
#include "fsl_reset.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* Variables de comunicacion I2C */
static lpi2c_master_handle_t bus_handle;
static volatile bool bus_done;
static volatile status_t bus_result;
static bool bus_busy;

static uint32_t bus_at, lcd_due, temp_due;
static uint8_t bus_data[6];
static uint8_t lcd_addr = 0x27U;
static uint8_t lcd_init_step, lcd_pos;
static unsigned bus_kind;

static bool lcd_ok, temp_ok;
static int32_t temp_centi = 2000;
static char lcd_frame[33];

/* Finalizacion de transferencia I2C */
static void bus_cb(LPI2C_Type *base,
                   lpi2c_master_handle_t *handle,
                   status_t status, void *user)
{
    (void)base;
    (void)handle;
    (void)user;

    bus_result = status;
    bus_done = true;
}

/* Inicializacion del periferico LPI2C0 */
static void bus_init(void)
{
    lpi2c_master_config_t c;

    CLOCK_AttachClk(kFRO12M_to_LPI2C0);
    CLOCK_SetClockDiv(kCLOCK_DivLPI2C0, 1U);

    RESET_ReleasePeripheralReset(
        kLPI2C0_RST_SHIFT_RSTn);

    LPI2C_MasterGetDefaultConfig(&c);
    c.baudRate_Hz = 100000U;

    LPI2C_MasterInit(
        LPI2C0, &c, CLOCK_GetLpi2cClkFreq(0U));

    LPI2C_MasterTransferCreateHandle(
        LPI2C0, &bus_handle, bus_cb, NULL);

    lcd_due = 50U;
}

/* Inicio de transferencia no bloqueante */
static bool bus_start(unsigned kind, uint8_t addr,
                      bool read, unsigned size,
                      uint32_t now)
{
    lpi2c_master_transfer_t t = {0};

    t.slaveAddress = addr;
    t.direction = read ? kLPI2C_Read : kLPI2C_Write;
    t.subaddress = 0U;
    t.subaddressSize = read ? 1U : 0U;
    t.data = bus_data;
    t.dataSize = size;
    t.flags = kLPI2C_TransferDefaultFlag;

    bus_done = false;
    bus_kind = kind;
    bus_at = now;

    if (LPI2C_MasterTransferNonBlocking(
        LPI2C0, &bus_handle, &t) != kStatus_Success)
    {
        return false;
    }

    bus_busy = true;
    return true;
}

/* Envio de comandos y caracteres al LCD */
static bool lcd_send(uint8_t value, bool rs,
                     bool single, uint32_t now)
{
    uint8_t a = (value & 0xf0U) | 8U |
                (rs ? 1U : 0U);

    uint8_t b = ((value << 4U) & 0xf0U) | 8U |
                (rs ? 1U : 0U);

    bus_data[0] = a;
    bus_data[1] = a | 4U;
    bus_data[2] = a;

    bus_data[3] = b;
    bus_data[4] = b | 4U;
    bus_data[5] = b;

    return bus_start(1U, lcd_addr, false,
                     single ? 3U : 6U, now);
}

/* Recuperacion ante fallos del LCD */
static void lcd_failed(uint32_t now)
{
    lcd_ok = false;
    lcd_init_step = 0U;
    lcd_pos = 0U;

    lcd_addr = lcd_addr == 0x27U ? 0x3fU : 0x27U;

    lcd_due = now + 1000U;
}

/* Comprobacion de tiempo programado */
static bool due(uint32_t now, uint32_t at)
{
    return (int32_t)(now - at) >= 0;
}

/* Servicio periodico del bus I2C */
static void bus_service(uint32_t now, uint32_t mm,
                        unsigned threshold,
                        const char *mode, bool valid)
{
    if (bus_busy)
    {
        if (!bus_done &&
            (uint32_t)(now - bus_at) < 25U)
        {
            return;
        }

        if (!bus_done)
        {
            LPI2C_MasterTransferAbort(
                LPI2C0, &bus_handle);

            bus_result = kStatus_Fail;
        }

        bus_busy = false;

        /* Procesamiento del sensor de temperatura */
        if (bus_kind == 2U)
        {
            temp_ok = bus_result == kStatus_Success;

            if (temp_ok)
            {
                int16_t raw = (int16_t)(
                    ((uint16_t)bus_data[0] << 8U) |
                    bus_data[1]);

                temp_centi = ((int32_t)raw * 100) / 256;
            }
            else
            {
                temp_centi = 2000;
            }
        }
        else if (bus_result != kStatus_Success)
        {
            lcd_failed(now);
        }
        else if (lcd_init_step < 8U)
        {
            ++lcd_init_step;
            lcd_due = now + 5U;

            if (lcd_init_step == 8U)
            {
                lcd_ok = true;
            }
        }
        else
        {
            ++lcd_pos;
            lcd_due = now + 2U;

            if (lcd_pos == 34U)
            {
                lcd_pos = 0U;
                lcd_due = now + 300U;
            }
        }
    }

    /* Lectura de temperatura cada segundo */
    if (due(now, temp_due))
    {
        temp_due = now + 1000U;

        if (!bus_start(2U, 0x48U, true, 2U, now))
        {
            temp_ok = false;
            temp_centi = 2000;
        }

        return;
    }

    if (!due(now, lcd_due))
    {
        return;
    }

    /* Secuencia de inicializacion del LCD */
    if (lcd_init_step < 8U)
    {
        static const uint8_t init[] = {
            0x30, 0x30, 0x30, 0x20,
            0x28, 0x0c, 0x06, 0x01
        };

        if (!lcd_send(init[lcd_init_step], false,
                      lcd_init_step < 4U, now))
        {
            lcd_failed(now);
        }

        return;
    }

    /* Preparacion de informacion para las dos filas */
    if (lcd_pos == 0U)
    {
        char line[40];

        memset(lcd_frame, ' ', 32U);
        lcd_frame[32] = '\0';

        if (valid)
        {
            (void)snprintf(
                line, sizeof(line),
                "D:%3lu cm T:%2ld",
                (unsigned long)(mm / 10U),
                (long)(temp_centi / 100));
        }
        else
        {
            (void)snprintf(
                line, sizeof(line),
                "D:--- cm T:%2ld",
                (long)(temp_centi / 100));
        }

        size_t n = strlen(line);

        memcpy(lcd_frame, line, n > 16U ? 16U : n);

        (void)snprintf(
            line, sizeof(line),
            "%s LIM:%3u", mode, threshold);

        n = strlen(line);

        memcpy(lcd_frame + 16, line,
               n > 16U ? 16U : n);
    }

    /* Actualizacion de caracteres en pantalla */
    bool ok;

    if (lcd_pos == 0U || lcd_pos == 17U)
    {
        ok = lcd_send(
            lcd_pos == 0U ? 0x80U : 0xc0U,
            false, false, now);
    }
    else
    {
        ok = lcd_send(
            (uint8_t)lcd_frame[
                lcd_pos - (lcd_pos < 17U ? 1U : 2U)],
            true, false, now);
    }

    if (!ok)
    {
        lcd_failed(now);
    }
}

#endif
