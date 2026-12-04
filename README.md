# ParkSense — Sistema de asistencia de estacionamiento

**Institución:** Instituto Tecnológico de Las Américas (ITLA)\
**Asignatura:** Microcontroladores\
**Estudiante:** Thalía Aminisha Pimentel\
**Matrícula:** 2025-0531\
**Repositorio:** [ProyectofinalThaliaParqueo](https://github.com/thaliaaminishapimentel/ProyectofinalThaliaParqueo)\
**Lenguaje:** C\
**Placa:** NXP FRDM-MCXA156\
**Microcontrolador:** NXP MCXA156VLL (Arm Cortex-M33)

ParkSense es un prototipo académico de asistencia de estacionamiento desarrollado en C para la placa FRDM-MCXA156. Detecta obstáculos con un sensor ultrasónico HC-SR04, calcula su distancia con compensación térmica y genera alertas visuales mediante un LED rojo y un LED blanco de intensidad variable. El umbral de alarma se ajusta con un potenciómetro; una pantalla LCD muestra los datos locales, la UART permite supervisar y controlar el sistema, y el DAC entrega una tensión proporcional a la distancia válida.

**Estado del proyecto:** firmware definitivo compilado, programado y verificado funcionalmente en hardware. La validación final incluye mediciones de tensión con multímetro. El sistema integra GPIO, ADC, DAC, TIMER, UART, I2C y PWM en una sola aplicación bare-metal, sin RTOS, motor ni teclado matricial.

## Objetivos

**Objetivo general:** implementar un sistema embebido de detección de proximidad que integre adquisición, procesamiento, temporización, comunicación y control de salidas.

- Medir distancias mediante captura de hardware y compensación por temperatura.
- Ajustar un umbral de alarma mediante ADC y aplicar histéresis.
- Controlar dos LED mediante GPIO y PWM, con modos automático y manual.
- Mostrar información en un LCD I2C y transmitir telemetría mediante UART.
- Generar una salida analógica con DAC y gestionar fallas y recuperación.
- Verificar el sistema con pruebas unitarias y funcionales en la placa.

## Entorno y componentes

| Elemento | Especificación |
|---|---|
| Placa | NXP FRDM-MCXA156 |
| Lenguaje | C |
| SDK | MCUXpresso SDK 26.9.0 |
| IDE | Visual Studio Code + MCUXpresso for VS Code |
| Compilación | Arm GNU Toolchain, CMake |
| Programación | MCU-Link / LinkServer |
| Componentes externos | HC-SR04, potenciómetro de 5 kΩ, LCD 16×2 con módulo I2C, LED rojo y blanco, resistencias, protoboard y cables |
| Sensor integrado | P3T1755 |
| Instrumento de prueba | Multímetro digital |

## Arquitectura

```mermaid
flowchart TD
    H[HC-SR04] --> C0[CTIMER0: captura ECHO]
    P[Potenciómetro] --> A[ADC1]
    T[P3T1755] --> I[I2C]
    S[SW2] --> G[GPIO e interrupción]
    C0 --> M[FRDM-MCXA156: procesamiento y estados]
    A --> M
    I --> M
    G --> M
    C2[CTIMER2: tick 1 ms] --> M
    M --> H
    M --> R[GPIO: LED rojo]
    M --> W[CTIMER1: PWM LED blanco]
    M --> D[DAC0: tensión analógica]
    M --> L[I2C: LCD 16x2]
    M <--> U[UART: computador]
```

## Periféricos y recursos

| Periférico | Configuración y función |
|---|---|
| GPIO | TRIG del HC-SR04, LED rojo, SW2 activo bajo con pull-up e interrupción por ambos flancos |
| ADC1 | Canal 8, resolución alta de 16 bits, disparo por software cada 12 ms nominales, promedio de 8 muestras |
| DAC0 | 12 bits; código 0–3723 proporcional a distancia de 0–300 cm |
| CTIMER0 | Captura de ECHO por flancos; contador con resolución nominal de 1 µs |
| CTIMER1 | PWM de 1 kHz, MAT2 como salida y MAT3 como período |
| CTIMER2 | Interrupción periódica de 1 ms para organizar servicios |
| LPUART0 | 115200 baudios, 8N1, interrupciones y búferes circulares RX de 256 bytes y TX de 512 bytes |
| LPI2C0 | 100 kHz, transferencias no bloqueantes para temperatura y LCD |
| PWM | Regulación de intensidad del LED blanco, 0–100 % |

## Conexiones

| Componente | Señal | Pin MCU | Conector |
|---|---|---|---|
| HC-SR04 | TRIG | P3_1 | J1-6 |
| HC-SR04 | ECHO (divisor de tensión) | P1_14 | J1-16 |
| Potenciómetro | ADC1_A8 | P1_10 | J4-2 (A0) |
| LED rojo | GPIO | P3_31 | J1-10 |
| LED blanco | PWM | P3_12 | J1-15 |
| LCD | SDA | P0_16 | J2-18 |
| LCD | SCL | P0_17 | J2-20 |
| DAC | Salida analógica | P2_2 | J2-9 |
| Pulsador SW2 | GPIO | P1_7 | Integrado |
| UART | TX/RX | P0_2/P0_3 | MCU-Link |

Alimentar el HC-SR04 a 5 V, el potenciómetro a 3.3 V y el LCD a 3.3 V si es compatible. Mantener GND común y utilizar resistencias limitadoras para los LED. ECHO requiere un divisor de tensión; nunca aplicar 5 V directamente a las entradas del MCU. Verificar las etiquetas de la placa y la compatibilidad de los niveles I2C antes de energizar.

Consultar [conexiones físicas y precauciones](docs/conexiones.md).

## Funcionamiento

### Medición de distancia y temperatura

El firmware genera un pulso TRIG nominal de 12 µs cada 70 ms. CTIMER0 captura los flancos de subida y bajada de ECHO. La duración del pulso se convierte a distancia mediante:

$$d = \frac{v\,t}{2}, \qquad v = 331.3 + 0.606T$$

En esta ecuación, la distancia se expresa en metros si el tiempo está en segundos y la velocidad en m/s; T es la temperatura en °C. La implementación utiliza aritmética entera y reporta la distancia en milímetros. Se aceptan pulsos de 100 a 30 000 µs y se aplica un tiempo máximo de espera de 30 ms. La lectura térmica se realiza aproximadamente cada segundo, con respaldo de 20 °C si falla.

### ADC y alarma visual

El potenciómetro se conecta entre 3.3 V y GND; su cursor alimenta ADC1_A8. El firmware usa la referencia configurada por el SDK (`kLPADC_ReferenceVoltageAlt3`, cuando la característica está disponible) y el modo de resolución alta. Convierte el promedio de ocho muestras a un umbral entre 10 y 100 cm. La alarma se activa en AUTO cuando la medición es válida y la distancia es menor o igual al umbral. Una vez activa, permanece encendida mientras la distancia sea inferior al umbral más 5 cm. Por ejemplo, con límite de 30 cm se activa a 30 cm o menos y se desactiva al alcanzar 35 cm.

### PWM

CTIMER1 genera PWM a 1 kHz. En AUTO, el ciclo de trabajo disminuye linealmente al aumentar la distancia hasta llegar a cero a 100 cm. Para los extremos de 0 y 100 %, el firmware conmuta el pin a GPIO y aplica el nivel correspondiente.

| Distancia (relación teórica) | Ciclo de trabajo |
|---|---:|
| 0 cm | 100 % |
| 25 cm | 75 % |
| 50 cm | 50 % |
| 75 cm | 25 % |
| ≥100 cm | 0 % |

En MANUAL, el LED rojo permanece apagado y el usuario selecciona el brillo del LED blanco con `DUTY`. El valor manual inicial es 25 %.

### DAC

La salida P2_2 (J2-9) representa la distancia mediante el código digital del DAC, con saturación en 3723 a partir de 300 cm. Para una referencia nominal de 3.3 V, el extremo superior corresponde aproximadamente a 3.0 V ideales. Si no hay una medición válida, el código se establece en cero. El DAC puede continuar entregando una salida proporcional a la distancia válida durante PAUSA o FALLA. La salida fue comprobada físicamente con un multímetro en la validación definitiva; se verificó la variación de tensión con la distancia, sin transcribir valores numéricos no disponibles.

### I2C y pantalla LCD

| Dispositivo | Dirección |
|---|---|
| P3T1755 integrado | 0x48 |
| LCD (inicial) | 0x27 |
| LCD (alternativa) | 0x3F |

La pantalla de 16×2 presenta distancia (cm), temperatura (°C), modo y límite. Si la distancia no es válida, muestra `D:---`. El servicio I2C realiza transferencias no bloqueantes, controla su finalización y reintenta la inicialización del LCD ante errores.

Ejemplo ilustrativo:

```text
D: 29 cm T:31
AUTO LIM: 46
```

## Estados, temporización y fallas

| Estado | Comportamiento |
|---|---|
| AUTO | Alarma por umbral e histéresis; brillo proporcional a proximidad |
| MANUAL | LED rojo apagado; PWM ajustado por UART |
| PAUSA | Ambos LED apagados; continúan las mediciones, LCD, DAC y telemetría |
| FALLA | Ambos LED apagados; se siguen intentando mediciones y se mantiene el reporte de diagnóstico |

El sistema inicia en AUTO, con umbral provisional de 30 cm hasta completar el primer promedio ADC. La prioridad de estados es FALLA > PAUSA > MANUAL > AUTO. SW2 alterna pausa/reanudación con antirrebote de 30 ms y permite limpiar la condición de falla. Tras cinco mediciones inválidas consecutivas, FALLA queda enclavada hasta `RESET` o una pulsación válida de SW2. Una medición válida posterior no elimina por sí sola ese estado. `RESET` limpia falla y pausa, pero no modifica la selección AUTO/MANUAL; `MODE AUTO` selecciona explícitamente el modo automático.

El bucle principal ejecuta los servicios de distancia, ADC, pulsador, UART, salidas e I2C sin esperar comandos del usuario. Las interrupciones capturan eventos y mantienen la base temporal; el procesamiento de comandos ocurre fuera de ellas. Existe una espera breve de 12 µs para formar TRIG y las rutinas de inicialización/calibración del SDK.

## Comunicación UART

Configurar el monitor serial a 115200 baudios, 8 bits de datos, sin paridad, un bit de parada y terminación CR, LF o CRLF. En las pruebas se utilizó COM3 (el puerto puede variar según el computador).

| Comando | Función |
|---|---|
| `HELP` | Listar los comandos disponibles |
| `STATUS` | Solicitar un reporte inmediato |
| `START` | Quitar la pausa, sin eliminar FALLA |
| `STOP` | Pausar las alertas visuales |
| `RESET` | Limpiar falla, contador de fallos y pausa |
| `MODE AUTO` | Seleccionar control automático |
| `MODE MANUAL` | Seleccionar control manual del PWM |
| `DUTY n` | Ajustar el PWM manual, con n entero entre 0 y 100 |

Los comandos de control válidos responden `OK`; los inválidos, `ERR`. El receptor también detecta desbordamientos y responde `ERR OVERFLOW` al finalizar la línea descartada. Se emite telemetría cada 1000 ms.

**Ejemplo real del firmware definitivo:**

```text
t=108000;Dmm=291;VALID=1;THR=46;TEMPc100=3162;TEMP_OK=1;LCD=1;MODE=AUTO;ALARM=1;DAC=361
```

| Campo | Significado |
|---|---|
| t | Tiempo desde el arranque, en ms |
| Dmm | Última distancia calculada, en mm |
| VALID | 1 si la distancia es válida; 0 si no debe utilizarse Dmm |
| THR | Umbral en cm |
| TEMPc100 | Temperatura en centésimas de °C |
| TEMP_OK | Estado de lectura térmica |
| LCD | Estado de inicialización/comunicación del LCD |
| MODE | Estado actual |
| ALARM | Estado lógico del LED rojo |
| DAC | Código digital del DAC, no voltaje medido |

## Organización del repositorio

```text
ProyectofinalThaliaParqueo/
├── docs/
│   ├── conexiones.md
│   └── resultados.md
├── src/
│   ├── app.h
│   ├── hardware_init.c
│   ├── lpadc_polling.c
│   ├── park_i2c.h
│   ├── park_logic.h
│   ├── pin_mux.c
│   └── pin_mux.h
├── tests/
│   └── test_logic.c
├── .gitignore
├── CMakeLists.txt
├── prj.conf
└── README.md
```

`lpadc_polling.c` integra los periféricos y servicios; `hardware_init.c` inicializa el hardware y reloj; `pin_mux.c` configura los pines; `park_logic.h` concentra las funciones matemáticas; `park_i2c.h` implementa temperatura y LCD; `CMakeLists.txt` y `prj.conf` configuran la compilación y los componentes del SDK. Las pruebas de `tests/` se compilan independientemente del firmware.

## Compilación y programación

1. Instalar VS Code, MCUXpresso for VS Code, MCUXpresso SDK 26.9.0, Arm GNU Toolchain, CMake y LinkServer.
2. Clonar el repositorio mediante GitHub Desktop o ejecutar:

   ```bash
   git clone https://github.com/thaliaaminishapimentel/ProyectofinalThaliaParqueo.git
   cd ProyectofinalThaliaParqueo
   ```

3. En MCUXpresso for VS Code, elegir **Import Project** y seleccionar la carpeta del proyecto existente. Si la carpeta ya abierta impide importarla, cerrarla y repetir la importación desde la extensión.
4. Asociar el SDK y la placa `frdmmcxa156`; seleccionar Arm GNU Toolchain y perfil Debug. El archivo CMake reutiliza la configuración de placa del SDK `driver_examples/lpadc/polling` mediante `PROJECT_BOARD_PORT_PATH`. No es necesario importar un ejemplo nuevo.
5. Ejecutar **Build Project**. La compilación definitiva generó `parksense.elf` correctamente.
6. Conectar el USB al puerto MCU-Link J21 y programar mediante **Debug Project** / LinkServer. Si el depurador se detiene en `main()`, presionar F5 para continuar.
7. Abrir el monitor serial, seleccionar el puerto COM correspondiente y enviar `HELP`, `RESET`, `MODE AUTO` y `STATUS` con un objeto frente al sensor.

### Resultado real de compilación

La terminal registró 25/25 etapas de compilación, enlazado de `parksense.elf` y el mensaje `build finished successfully`.

| Región | Uso | Capacidad | Porcentaje |
|---|---:|---:|---:|
| m_interrupts | 420 B | 512 B | 82.03 % |
| m_text | 38 444 B | 1 048 064 B | 3.67 % |
| m_data | 4 728 B | 120 KB | 3.85 % |
| m_sramx0 | 0 B | 8 KB | 0.00 % |

## Pruebas unitarias

Ejecutar desde la raíz del repositorio con un compilador GCC de escritorio (no requiere placa):

```bash
gcc -std=c11 -Wall -Wextra -Werror -pedantic -Isrc tests/test_logic.c -o test_logic
./test_logic
```

En Windows con GCC, ejecutar `gcc -std=c11 -Wall -Wextra -Werror -pedantic -Isrc tests/test_logic.c -o test_logic.exe` y después `.\test_logic.exe` en PowerShell.

Resultado verificado con GCC 14.2.0 sobre las funciones y las aserciones publicadas:

```text
OK: 26 comprobaciones de ParkSense superadas.
```

| Categoría | Superadas |
|---|---:|
| Distancia y temperatura | 4/4 |
| Conversión ADC | 3/3 |
| PWM | 5/5 |
| Alarma e histéresis | 8/8 |
| DAC | 6/6 |
| **Total** | **26/26** |

## Validación física del firmware definitivo

El firmware reorganizado de este repositorio se compiló, se programó en la FRDM-MCXA156 y se sometió a las pruebas de integración. Durante la comprobación se detectó un problema de funcionamiento asociado a la placa, corregido durante el ensayo. Posteriormente se confirmó el funcionamiento de todos los componentes y se realizaron mediciones de tensión con el multímetro.

| Prueba funcional | Resultado |
|---|---|
| UART: HELP y STATUS | Aprobada |
| Estado general y telemetría | Aprobada |
| Sensor ultrasónico | Aprobada |
| Potenciómetro y ADC | Aprobada |
| LED rojo | Aprobada |
| Histéresis | Aprobada |
| PWM automático | Aprobada |
| PWM manual | Aprobada |
| STOP y START | Aprobada |
| Pulsador SW2 | Aprobada |
| Sensor de temperatura | Aprobada |
| Pantalla LCD | Aprobada |
| Salida DAC medida con multímetro | Aprobada |
| Comandos inválidos | Aprobada |
| Detección y recuperación de fallas | Aprobada |

Las 15 pruebas funcionales anteriores fueron confirmadas por la persona que realizó el montaje. Los registros UART conservados incluyen 14 reportes consecutivos con `VALID=1`, `MODE=AUTO`, `TEMP_OK=1` y `LCD=1` tras `RESET`, con distancias de 281 a 296 mm y umbral de 46 cm. Se observaron también cambios del ADC entre 10 y 100 cm, activación del modo FALLA y recuperación mediante `RESET`.

Las pruebas son funcionales, no una certificación metrológica. No se dispone de una tabla de valores numéricos medidos con el multímetro para incluirla en esta documentación; los códigos DAC de la telemetría no equivalen a voltajes medidos.

Consultar [resultados y validación final](docs/resultados.md) para los registros y el alcance de las pruebas.

## Conclusión

ParkSense integra los siete tipos de recursos solicitados en un único firmware: GPIO, ADC, DAC, TIMER, UART, I2C y PWM. El sistema permite detectar proximidad, configurar el umbral, visualizar información, controlar las alertas, entregar una salida analógica y diagnosticar errores. La compilación, programación, pruebas funcionales y comprobaciones matemáticas confirman su funcionamiento como prototipo académico. No es un sistema de seguridad automotriz certificado.

## Referencias

- [NXP FRDM-MCXA156](https://www.nxp.com/FRDM-MCXA156)
- [MCUXpresso SDK Examples](https://github.com/nxp-mcuxpresso/mcuxsdk-examples)
- [Documentación MCUXpresso SDK](https://mcuxpresso.nxp.com/)
- [Repositorio del segundo parcial](https://github.com/thaliaaminishapimentel/thaliaparcial2micro)
- [Repositorio del prototipo original](https://github.com/thaliaaminishapimentel/ParkSense-Testtttttttt)
