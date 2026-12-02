
# Conexiones físicas de ParkSense

## 1. Componentes utilizados

- Placa de desarrollo FRDM-MCXA156.
- Sensor ultrasónico HC-SR04.
- Potenciómetro de 5 kΩ.
- Pantalla LCD 16x2 con módulo I2C.
- LED rojo de alarma.
- LED blanco de intensidad variable.
- Resistencias para protección de los LED.
- Resistencias para divisor de tensión.
- Protoboard.
- Cables de conexión.
- Cable USB.
- Multímetro para verificar la salida DAC.

## 2. Asignación de pines

| Componente | Señal | Pin MCU | Conector | Periférico |
|---|---|---|---|---|
| HC-SR04 | TRIG | P3_1 | J1-6 | GPIO |
| HC-SR04 | ECHO | P1_14 | J1-16 | CTIMER0 |
| Potenciómetro | Cursor | P1_10 | J4-2 (A0) | ADC1 |
| LED rojo | Alarma | P3_31 | J1-10 | GPIO |
| LED blanco | Intensidad | P3_12 | J1-15 | PWM |
| LCD | SDA | P0_16 | J2-18 | I2C |
| LCD | SCL | P0_17 | J2-20 | I2C |
| DAC | Salida analógica | P2_2 | J2-9 | DAC0 |
| Pulsador SW2 | Entrada digital | P1_7 | Integrado | GPIO |
| UART | TX/RX | P0_2/P0_3 | MCU-Link | LPUART0 |

## 3. Alimentación

| Componente | Alimentación |
|---|---|
| FRDM-MCXA156 | USB MCU-Link J21 |
| HC-SR04 | 5 V |
| Potenciómetro | 3.3 V |
| LCD I2C | 3.3 V, si el módulo es compatible |

Todos los componentes deben compartir una tierra común.

## 4. Sensor ultrasónico HC-SR04

Conexiones:

- VCC: alimentación de 5 V.
- GND: tierra común.
- TRIG: P3_1.
- ECHO: P1_14 mediante divisor de tensión.

La señal ECHO debe reducirse a un nivel compatible
con las entradas de 3.3 V del microcontrolador.

Divisor de tensión recomendado:

    ECHO (5 V)
        |
      1.2 kΩ
        |
        +-------- P1_14
        |
       2 kΩ
        |
       GND

La tensión nominal del nodo es aproximadamente 3.125 V.

El temporizador CTIMER0 captura los flancos de la
señal ECHO con resolución nominal de 1 microsegundo.

## 5. Potenciómetro

El potenciómetro establece el umbral de activación
de la alarma entre 10 y 100 centímetros.

Conexiones:

- Primer extremo: 3.3 V.
- Segundo extremo: GND.
- Cursor central: P1_10, entrada ADC1, canal 8.

El firmware utiliza el promedio de ocho muestras
para reducir las fluctuaciones de la lectura.

## 6. LED rojo de alarma

Conexión:

    P3_31 ---- Resistencia 330 Ω ---- LED rojo ---- GND

El LED rojo se activa cuando la distancia medida
es igual o inferior al umbral seleccionado.

Se utiliza una histéresis de 5 centímetros para
evitar cambios repetitivos cerca del umbral.

## 7. LED blanco controlado por PWM

Conexión:

    P3_12 ---- Resistencia 330 Ω ---- LED blanco ---- GND

El brillo del LED blanco aumenta a medida que
disminuye la distancia del obstáculo.

Configuración:

- Temporizador CTIMER1.
- Frecuencia PWM: 1000 Hz.
- Ciclo de trabajo: 0 a 100 %.
- Modo automático y manual.

## 8. Pantalla LCD I2C

Conexiones:

- VCC: 3.3 V para el módulo compatible.
- GND: tierra común.
- SDA: P0_16.
- SCL: P0_17.

Configuración:

- Periférico LPI2C0.
- Frecuencia del bus: 100 kHz.
- Dirección inicial: 0x27.
- Dirección alternativa: 0x3F.

La pantalla muestra la distancia, la temperatura,
el estado del sistema y el umbral seleccionado.

No conectar resistencias pull-up a 5 V directamente
a los pines I2C del microcontrolador.

## 9. Sensor de temperatura

La placa FRDM-MCXA156 incorpora el sensor P3T1755.

- Comunicación: I2C.
- Dirección: 0x48.
- Función: compensar la velocidad del sonido
  utilizada en el cálculo de distancia.
- Temperatura de respaldo: 20 °C.

No requiere conexiones externas adicionales.

## 10. Salida DAC

La salida DAC0 se encuentra en P2_2 (J2-9).

El valor digital varía entre 0 y 3723 para
representar distancias de 0 a 300 centímetros.

La salida puede comprobarse mediante un multímetro
de alta impedancia:

- Punta positiva: P2_2.
- Punta negativa: GND.

No conectar directamente cargas de baja impedancia
ni dispositivos de alto consumo a esta salida.

## 11. Pulsador SW2

Se utiliza el pulsador integrado en la placa.

- Pin: P1_7.
- Entrada activa en nivel bajo.
- Interrupción mediante ambos flancos.
- Antirrebote por software: 30 ms.

Permite pausar, reanudar y recuperar el sistema
del estado de falla.

## 12. Comunicación UART

La comunicación con el computador se realiza
mediante la interfaz serial de MCU-Link.

Configuración:

- Velocidad: 115200 baudios.
- Bits de datos: 8.
- Paridad: ninguna.
- Bits de parada: 1.
- Terminación de línea: CR, LF o CRLF.

El puerto COM depende del computador utilizado.

## 13. Precauciones eléctricas

- Desconectar la alimentación antes de modificar conexiones.
- Mantener todas las tierras en común.
- No aplicar 5 V directamente a los pines del MCU.
- Utilizar resistencias limitadoras de corriente en los LED.
- Verificar la polaridad de los componentes.
- Verificar el divisor de tensión antes de conectar ECHO.
- Comprobar la serigrafía de los conectores de la placa.

## 14. Alcance

ParkSense es un prototipo académico de asistencia
de estacionamiento basado en sistemas embebidos.

No constituye un sistema automotriz de seguridad
certificado.
