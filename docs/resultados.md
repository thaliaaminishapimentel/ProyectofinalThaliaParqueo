
# Resultados y validación de ParkSense

## 1. Objetivo de las pruebas

Verificar el funcionamiento del sistema de
asistencia de estacionamiento mediante pruebas
de software y hardware.

Las pruebas físicas corresponden al prototipo
original utilizado durante el desarrollo.
Las pruebas unitarias corresponden a la lógica
del repositorio definitivo.

## 2. Entorno de desarrollo

- Microcontrolador: FRDM-MCXA156.
- Lenguaje de programación: C.
- SDK: MCUXpresso SDK 26.9.0.
- Entorno: Visual Studio Code.
- Compilador ARM GNU Toolchain.
- Programador: MCU-Link.
- Comunicación serial: 115200 baudios, 8N1.

## 3. Resultados de las pruebas físicas

| Prueba | Resultado observado | Estado |
|---|---|---|
| Compilación del prototipo | Compilación exitosa | Aprobado |
| Programación de la placa | Firmware ejecutado en el microcontrolador | Aprobado |
| Comunicación UART | Recepción de telemetría periódica | Aprobado |
| Sensor ultrasónico | Variación de distancia según proximidad | Aprobado |
| Potenciómetro y ADC | Modificación del umbral de alarma | Aprobado |
| LED rojo | Activación según proximidad | Aprobado |
| LED blanco y PWM | Variación de intensidad luminosa | Aprobado |
| Sensor de temperatura | Lecturas mediante I2C | Aprobado |
| Pantalla LCD | Visualización de información del sistema | Aprobado |
| Salida DAC | Variación del voltaje según distancia | Aprobado |
| Pulsador SW2 | Pausa y reanudación del sistema | Aprobado |
| Comandos UART | Control de estados y PWM | Aprobado |

Estas comprobaciones funcionales se realizaron
sobre el prototipo original.

## 4. Validación del sensor ultrasónico

Se modificó la posición de un obstáculo frente
al sensor HC-SR04 y se observaron cambios en
la distancia reportada mediante UART.

Entre los valores observados se registraron:

| Distancia | Umbral | Alarma | DAC |
|---|---|---|---|
| 481 mm | 37 cm | Desactivada | 597 |
| 43 mm | 37 cm | Activada | 53 |

Los resultados son coherentes con el comportamiento
esperado del sistema de proximidad.

No se realizó una calibración metrológica
de la distancia.

## 5. Validación del potenciómetro

Se comprobó que al girar el potenciómetro
se modifica el umbral de activación de la alarma.

El intervalo configurado por software comprende
desde 10 hasta 100 centímetros.

La lectura se procesa mediante el promedio
de ocho muestras del ADC.

## 6. Validación de las alertas visuales

El LED rojo indica la proximidad de un obstáculo
según el umbral configurado.

El LED blanco modifica su intensidad mediante PWM.

En modo manual se comprobaron los siguientes
valores del ciclo de trabajo:

- 0 %.
- 10 %.
- 25 %.
- 50 %.
- 100 %.

Se observó una variación de la intensidad
luminosa al modificar el ciclo de trabajo.

La histéresis de 5 centímetros se verifica
mediante las pruebas unitarias de software.

## 7. Validación de la salida DAC

Se utilizó un multímetro para comprobar
la salida analógica del DAC0.

Se observó que el voltaje aumenta cuando
aumenta la distancia medida.

La verificación fue cualitativa y no se
registraron valores exactos de tensión.

## 8. Validación de la comunicación I2C

Se comprobó la comunicación con el sensor
de temperatura integrado P3T1755.

Durante las pruebas se observaron temperaturas
cercanas a 33 grados Celsius.

La pantalla LCD mostró correctamente:

- Distancia del obstáculo.
- Temperatura.
- Estado de funcionamiento.
- Umbral seleccionado.

Los indicadores TEMP_OK y LCD reportaron
el valor 1 durante el funcionamiento.

## 9. Validación de pausa y reanudación

Se utilizó el pulsador SW2 para alternar
entre funcionamiento automático y pausa.

Durante la pausa se desactivaron las alertas
visuales, mientras continuaron las mediciones.

Al reanudar el sistema se recuperó
el funcionamiento de las alertas.

## 10. Pruebas unitarias

Las pruebas se encuentran en:

    tests/test_logic.c

Se verificaron las funciones matemáticas
definidas en:

    src/park_logic.h

### Resultados

| Función evaluada | Comprobaciones | Superadas |
|---|---:|---:|
| Distancia y temperatura | 4 | 4 |
| Conversión ADC | 3 | 3 |
| Ciclo de trabajo PWM | 5 | 5 |
| Alarma e histéresis | 8 | 8 |
| Conversión DAC | 6 | 6 |
| Total | 26 | 26 |

Porcentaje de aprobación: 100 %.

### Compilación de las pruebas

Compilador utilizado para esta verificación:
GCC 14.2.0.

Ejecutar desde la raíz del repositorio:

    gcc -std=c11 -Wall -Wextra -Werror -pedantic -Isrc tests/test_logic.c -o test_logic

Ejecutar el programa:

    ./test_logic

Resultado obtenido:

    OK: 26 comprobaciones de ParkSense superadas.

La compilación de las pruebas unitarias
finalizó sin errores ni advertencias.

## 11. Alcance de la validación

Las pruebas unitarias verifican la lógica
matemática del sistema, pero no sustituyen
las pruebas físicas de los periféricos.

La compilación y programación del firmware
se comprobaron en el prototipo original.

La compilación ARM y la programación de
la versión reorganizada del repositorio
definitivo requieren una verificación independiente.

La detección y recuperación de fallas
se encuentran implementadas en el firmware,
pero no cuentan con una prueba física
específica documentada.

## 12. Conclusión

Las pruebas realizadas demuestran la
viabilidad funcional de ParkSense como
prototipo académico de sistemas embebidos.

Se comprobó la interacción de los principales
periféricos del microcontrolador para medir
distancia, procesar información y generar
alertas visuales.

Las 26 comprobaciones unitarias confirman
el comportamiento esperado de las funciones
matemáticas evaluadas.
