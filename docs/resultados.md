# Resultados y validación final de ParkSense

## 1. Alcance y entorno

El firmware definitivo de ParkSense fue compilado, programado y probado físicamente en la placa FRDM-MCXA156, utilizando MCUXpresso SDK 26.9.0, Visual Studio Code, Arm GNU Toolchain y MCU-Link/LinkServer. El monitor serial se configuró a 115200 baudios, 8N1. La salida DAC fue medida con multímetro digital.

Se distinguen tres fuentes de evidencia: la captura de compilación, los registros UART compartidos durante la verificación y la confirmación final de las pruebas realizadas en el montaje físico. Las pruebas del prototipo original constituyen un antecedente de desarrollo; los resultados siguientes corresponden al firmware definitivo.

## 2. Compilación y programación

La compilación completó 25/25 etapas, generó `parksense.elf` y finalizó con el mensaje:

```text
[25/25] Linking C executable parksense.elf
build finished successfully.
```

| Región | Memoria usada | Capacidad | Uso |
|---|---:|---:|---:|
| m_interrupts | 420 B | 512 B | 82.03 % |
| m_text | 38 444 B | 1 048 064 B | 3.67 % |
| m_data | 4 728 B | 120 KB | 3.85 % |
| m_sramx0 | 0 B | 8 KB | 0.00 % |

La ejecución en hardware se comprobó mediante la recepción de telemetría y las respuestas a comandos UART del nuevo firmware.

## 3. Pruebas funcionales finales

| N.º | Prueba | Criterio verificado | Resultado |
|---:|---|---|---|
| 1 | UART | Recepción de telemetría y respuesta a HELP/STATUS | Aprobada |
| 2 | Estado general | Lecturas, temperatura, LCD y modo disponibles | Aprobada |
| 3 | HC-SR04 | Distancia varía con la posición del obstáculo | Aprobada |
| 4 | ADC | Umbral ajustable con el potenciómetro | Aprobada |
| 5 | LED rojo | Activación por proximidad en AUTO | Aprobada |
| 6 | Histéresis | Comportamiento de la alarma cerca del límite | Aprobada |
| 7 | PWM automático | Brillo aumenta al acercar el obstáculo | Aprobada |
| 8 | PWM manual | Ajuste de brillo por DUTY | Aprobada |
| 9 | STOP/START | Pausa y reanudación de alertas | Aprobada |
| 10 | SW2 | Alternancia de pausa y funcionamiento | Aprobada |
| 11 | Temperatura | Lectura del P3T1755 por I2C | Aprobada |
| 12 | LCD | Distancia, temperatura, modo y límite visibles | Aprobada |
| 13 | DAC | Variación de tensión comprobada con multímetro | Aprobada |
| 14 | Comandos inválidos | Rechazo de entradas incorrectas | Aprobada |
| 15 | FALLA/RESET | Detección de fallos y recuperación | Aprobada |

**Resultado: 15/15 pruebas funcionales confirmadas por la persona que ejecutó la validación física.** No todas cuentan con un registro serial individual; las pruebas unitarias verifican adicionalmente las fronteras exactas de histéresis y saturación.

## 4. Registros UART del firmware definitivo

Durante el ensayo se observó inicialmente una lectura ultrasónica intermitente. La condición de falla fue detectada correctamente y quedó enclavada, incluso al recuperarse una lectura válida. Estas líneas corresponden al registro compartido:

```text
t=51000;Dmm=220;VALID=0;THR=46;TEMPc100=3168;TEMP_OK=1;LCD=1;MODE=FALLA;ALARM=0;DAC=0
t=52000;Dmm=55;VALID=1;THR=46;TEMPc100=3175;TEMP_OK=1;LCD=1;MODE=FALLA;ALARM=0;DAC=68
```

Tras enviar `RESET` y seleccionar `MODE AUTO`, se registraron 14 reportes consecutivos válidos (t=107000 a t=120000 ms). Se muestran tres de ellos:

```text
t=107000;Dmm=286;VALID=1;THR=46;TEMPc100=3168;TEMP_OK=1;LCD=1;MODE=AUTO;ALARM=1;DAC=355
t=108000;Dmm=291;VALID=1;THR=46;TEMPc100=3162;TEMP_OK=1;LCD=1;MODE=AUTO;ALARM=1;DAC=361
t=120000;Dmm=285;VALID=1;THR=46;TEMPc100=3162;TEMP_OK=1;LCD=1;MODE=AUTO;ALARM=1;DAC=354
```

| Indicador del intervalo | Resultado |
|---|---|
| Reportes válidos | 14/14 |
| Distancia mínima y máxima | 281–296 mm |
| Distancia media | 287.86 mm (28.79 cm) |
| Diferencia máximo–mínimo | 15 mm |
| Umbral | 46 cm |
| Temperatura | 31.62–31.68 °C |
| Estado | AUTO, alarma activa |
| TEMP_OK y LCD | 1 en todos los reportes del intervalo |

Este intervalo verifica estabilidad de los reportes, no exactitud respecto de un instrumento patrón. Posteriormente volvió a observarse intermitencia; la persona responsable del montaje identificó un problema de la placa, lo corrigió y confirmó la aprobación de todas las pruebas finales. No se modificó el firmware para ocultar la condición de falla.

## 5. ADC, alertas y control

El potenciómetro produjo reportes con umbrales de 10 y 100 cm, además de valores intermedios, verificando el rango de ajuste. Se comprobó físicamente el LED rojo, el PWM automático y manual del LED blanco, la histéresis, el pulsador SW2 y los comandos de pausa, reanudación y control. Las pruebas unitarias verifican que, con un umbral de 30 cm, una alarma previamente activa permanece encendida a 349 mm y se apaga a 350 mm; una alarma previamente inactiva se activa a 300 mm o menos.

## 6. I2C y salida DAC

El P3T1755 suministró lecturas válidas de temperatura y el LCD mostró los datos correspondientes. Durante los ensayos se observaron los indicadores `TEMP_OK=1` y `LCD=1`. Se verificó la presentación física de la pantalla.

Para el DAC0 se utilizó un multímetro en tensión continua entre P2_2 (J2-9) y GND. Se comprobó que la tensión de salida cambia con la distancia válida medida, de acuerdo con el comportamiento programado. La comprobación física fue completada; no se dispone aquí de los valores numéricos de tensión registrados por el operador, por lo que no se publican cifras inventadas. Los valores 355, 361 y 354 de los registros anteriores son códigos digitales DAC, no mediciones en voltios. Cuando `VALID=0`, el código de salida es cero.

## 7. Pruebas unitarias

Se verificaron las funciones de `src/park_logic.h` mediante las 26 aserciones de `tests/test_logic.c`. La lógica y las aserciones del repositorio se ejecutaron en un entorno de escritorio con GCC 14.2.0, utilizando `-Wall -Wextra -Werror -pedantic` y el estándar C11.

```bash
gcc -std=c11 -Wall -Wextra -Werror -pedantic -Isrc tests/test_logic.c -o test_logic
./test_logic
```

```text
OK: 26 comprobaciones de ParkSense superadas.
```

| Categoría | Superadas |
|---|---:|
| Distancia y compensación térmica | 4/4 |
| Umbral ADC | 3/3 |
| PWM | 5/5 |
| Alarma e histéresis | 8/8 |
| DAC | 6/6 |
| **Total** | **26/26** |

## 8. Conclusión y límites

Se completó la compilación ARM, programación y validación funcional del firmware definitivo en la FRDM-MCXA156. La integración GPIO, ADC, DAC, TIMER, UART, I2C y PWM funcionó según las pruebas físicas confirmadas, incluyendo las mediciones con multímetro. Las pruebas unitarias pasaron 26/26. La validación corresponde a un prototipo académico: no certifica precisión metrológica, frecuencia PWM medida con osciloscopio ni seguridad automotriz. No se reportan cifras de tensión sin datos originales disponibles.
