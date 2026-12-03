
# ParkSense - Sistema de asistencia de estacionamiento

## Descripción

ParkSense es un prototipo de asistencia de estacionamiento
desarrollado en lenguaje C para la placa FRDM-MCXA156.

El sistema detecta la proximidad de obstáculos mediante
un sensor ultrasónico HC-SR04, procesa la distancia
medida y proporciona alertas visuales al usuario.

Incorpora un umbral de proximidad ajustable mediante
un potenciómetro, compensación por temperatura,
una pantalla LCD, comunicación serial y una salida
analógica proporcional a la distancia.

Este repositorio contiene la integración y documentación
definitiva de un prototipo previamente probado en hardware.

## Objetivo general

Desarrollar un sistema embebido de asistencia de
estacionamiento mediante la integración de los periféricos
del microcontrolador FRDM-MCXA156.

## Objetivos específicos

- Medir la distancia de obstáculos mediante un sensor ultrasónico.
- Configurar el umbral de proximidad mediante una entrada analógica.
- Implementar alertas visuales mediante GPIO y PWM.
- Compensar el cálculo de distancia según la temperatura.
- Visualizar información mediante una pantalla LCD I2C.
- Implementar comunicación UART mediante interrupciones.
- Generar una salida analógica proporcional a la distancia.
- Implementar estados de funcionamiento y detección de fallas.
- Verificar las funciones matemáticas mediante pruebas unitarias.

## Tecnologías utilizadas

| Tecnología | Descripción |
|---|---|
| Microcontrolador | FRDM-MCXA156 |
| Lenguaje | C |
| SDK | MCUXpresso SDK 26.9.0 |
| IDE | Visual Studio Code |
| Extensión | MCUXpresso for VS Code |
| Compilador | Arm GNU Toolchain |
| Sistema de compilación | CMake |
| Programador | MCU-Link / LinkServer |
| Control de versiones | Git y GitHub |

## Componentes utilizados

- FRDM-MCXA156.
- Sensor ultrasónico HC-SR04.
- Potenciómetro de 5 kΩ.
- Pantalla LCD 16x2 con módulo I2C.
- Sensor de temperatura P3T1755 integrado.
- LED rojo de alarma.
- LED blanco controlado por PWM.
- Resistencias.
- Protoboard.
- Cables de conexión.
- Cable USB.
- Multímetro.

## Arquitectura del sistema

```mermaid
flowchart TD
    A[Sensor HC-SR04] --> B[CTIMER0]
    C[Potenciómetro] --> D[ADC1]
    E[Sensor P3T1755] --> F[LPI2C0]
    G[Pulsador SW2] --> H[GPIO]
    B --> I[FRDM-MCXA156]
    D --> I
    F --> I
    H --> I
    J[CTIMER2 - Base de tiempo] --> I
    I --> K[GPIO - LED rojo]
    I --> L[CTIMER1 - PWM LED blanco]
    I --> M[DAC0 - Salida analógica]
    I --> N[LPI2C0 - Pantalla LCD]
    I <--> O[LPUART0 - Computador]
```

## Periféricos implementados

| Periférico | Función |
|---|---|
| GPIO | Control del LED rojo, señal TRIG y pulsador SW2 |
| ADC1 | Lectura del potenciómetro |
| DAC0 | Salida analógica proporcional a la distancia |
| CTIMER0 | Captura de la señal ECHO |
| CTIMER1 | Generación de PWM |
| CTIMER2 | Base de tiempo de 1 ms |
| LPUART0 | Comunicación serial mediante interrupciones |
| LPI2C0 | Comunicación con el sensor de temperatura y LCD |
| PWM | Regulación de intensidad del LED blanco |

## Asignación de pines

| Componente | Señal | Pin MCU | Conector |
|---|---|---|---|
| HC-SR04 | TRIG | P3_1 | J1-6 |
| HC-SR04 | ECHO | P1_14 | J1-16 |
| Potenciómetro | ADC1_A8 | P1_10 | J4-2 |
| LED rojo | GPIO | P3_31 | J1-10 |
| LED blanco | PWM | P3_12 | J1-15 |
| LCD | SDA | P0_16 | J2-18 |
| LCD | SCL | P0_17 | J2-20 |
| DAC | Salida analógica | P2_2 | J2-9 |
| Pulsador SW2 | GPIO | P1_7 | Integrado |
| UART | TX/RX | P0_2/P0_3 | MCU-Link |

Consultar la documentación completa de las conexiones:

[Conexiones físicas](docs/conexiones.md)

## Funcionamiento del sistema

### Medición de distancia

El sensor HC-SR04 genera una señal ECHO cuya duración
depende del tiempo de vuelo de la onda ultrasónica.

CTIMER0 captura los flancos ascendente y descendente
de la señal con resolución nominal de 1 microsegundo.

La distancia se calcula mediante:

$$d = \frac{v \cdot t}{2}$$

Donde:

- d: distancia al obstáculo.
- v: velocidad del sonido.
- t: tiempo de vuelo de la onda ultrasónica.

La velocidad del sonido se compensa utilizando
la temperatura medida por el sensor P3T1755:

$$v = 331.3 + 0.606T$$

La velocidad se expresa en metros por segundo
y la temperatura en grados Celsius.

### Configuración del ADC

El ADC1 realiza la lectura del potenciómetro
mediante el canal analógico 8.

Se utiliza un promedio de ocho muestras y un
intervalo nominal de muestreo de 12 ms.

El umbral de activación se establece entre
10 y 100 centímetros.

### Alarma visual

El LED rojo se activa cuando la distancia
es igual o inferior al umbral configurado.

La alarma utiliza una histéresis de 5 centímetros.

Por ejemplo, con un umbral de 30 cm:

- La alarma se activa a 30 cm o menos.
- Permanece activa por debajo de 35 cm.
- Se desactiva al alcanzar 35 cm.

### Control PWM

El LED blanco modifica su intensidad de acuerdo
con la proximidad del obstáculo.

| Distancia | Ciclo de trabajo automático |
|---|---:|
| 0 cm | 100 % |
| 25 cm | 75 % |
| 50 cm | 50 % |
| 75 cm | 25 % |
| 100 cm o más | 0 % |

La frecuencia PWM es de 1000 Hz.

Los valores anteriores corresponden a la relación
matemática implementada en el firmware.

### Salida DAC

El DAC0 genera una salida analógica proporcional
a la distancia medida.

- Resolución: 12 bits.
- Código digital utilizado: 0 a 3723.
- Intervalo representado: 0 a 300 cm.
- Saturación: 3723 para distancias iguales
  o superiores a 300 cm.

El comportamiento de la salida analógica
se comprobó cualitativamente mediante un multímetro.

### Comunicación I2C

El sistema utiliza LPI2C0 a 100 kHz.

| Dispositivo | Dirección I2C |
|---|---|
| Sensor P3T1755 | 0x48 |
| LCD, dirección inicial | 0x27 |
| LCD, dirección alternativa | 0x3F |

La temperatura se utiliza para compensar
el cálculo de distancia.

En ausencia de una lectura válida se utiliza
una temperatura de respaldo de 20 °C.

### Pantalla LCD

La pantalla muestra la distancia, temperatura,
modo de funcionamiento y umbral.

Ejemplo ilustrativo:

```
D:  6 cm T:33
AUTO LIM: 22
```

## Estados de funcionamiento

| Estado | Descripción |
|---|---|
| AUTO | Control automático de las alertas según distancia |
| MANUAL | Control del PWM mediante comandos UART |
| PAUSA | Alertas visuales desactivadas |
| FALLA | Protección ante mediciones inválidas consecutivas |

Durante la pausa se mantienen las mediciones
y el procesamiento de información.

El pulsador SW2 permite alternar entre pausa
y funcionamiento, utilizando interrupciones GPIO
y antirrebote por software de 30 ms.

La condición de falla tiene prioridad sobre
los demás estados.

## Detección de fallas

El firmware implementa los siguientes mecanismos:

- Tiempo máximo de espera de ECHO de 30 ms.
- Intervalo nominal entre mediciones de 70 ms.
- Validación de la duración del pulso recibido.
- Activación del estado FALLA después de cinco
  mediciones inválidas consecutivas.
- Desactivación de las alertas visuales en FALLA.
- Recuperación mediante SW2 o el comando RESET.
- Validación de comandos UART.
- Detección de desbordamiento del búfer de recepción.

## Comunicación UART

Configuración:

| Parámetro | Valor |
|---|---|
| Periférico | LPUART0 |
| Velocidad | 115200 baudios |
| Bits de datos | 8 |
| Paridad | Ninguna |
| Bits de parada | 1 |
| Búfer RX | 256 bytes |
| Búfer TX | 512 bytes |
| Periodo de telemetría | 1000 ms |

La transmisión y recepción utilizan interrupciones
y búferes circulares.

### Comandos disponibles

| Comando | Función |
|---|---|
| HELP | Mostrar comandos disponibles |
| STATUS | Solicitar telemetría |
| START | Reanudar el funcionamiento |
| STOP | Pausar las alertas visuales |
| RESET | Limpiar la condición de falla y pausa |
| MODE AUTO | Seleccionar modo automático |
| MODE MANUAL | Seleccionar modo manual |
| DUTY 0 | Establecer PWM al 0 % |
| DUTY 50 | Establecer PWM al 50 % |
| DUTY 100 | Establecer PWM al 100 % |

El comando DUTY admite valores enteros entre
0 y 100 y requiere el modo MANUAL.

Los comandos válidos de control generan OK.
Los comandos inválidos generan ERR.

### Formato de telemetría

Ejemplo ilustrativo:

```
t=1000;Dmm=481;VALID=1;THR=37;TEMPc100=3306;TEMP_OK=1;LCD=1;MODE=AUTO;ALARM=0;DAC=597
```

| Campo | Descripción |
|---|---|
| t | Tiempo transcurrido en milisegundos |
| Dmm | Distancia en milímetros |
| VALID | Validez de la medición |
| THR | Umbral en centímetros |
| TEMPc100 | Temperatura en centésimas de grado Celsius |
| TEMP_OK | Estado de lectura del sensor de temperatura |
| LCD | Estado de comunicación con la pantalla |
| MODE | Modo de funcionamiento |
| ALARM | Estado del LED rojo |
| DAC | Código digital de salida del DAC |

## Organización del repositorio

```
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

## Descripción de archivos

| Archivo | Función |
|---|---|
| lpadc_polling.c | Firmware principal e integración de periféricos |
| hardware_init.c | Inicialización del hardware |
| pin_mux.c | Configuración de pines |
| pin_mux.h | Declaraciones de configuración de pines |
| app.h | Encabezado de la aplicación |
| park_logic.h | Funciones matemáticas y lógica de control |
| park_i2c.h | Comunicación I2C, temperatura y LCD |
| test_logic.c | Pruebas unitarias |
| CMakeLists.txt | Configuración de compilación |
| prj.conf | Dependencias y configuración del SDK |
| conexiones.md | Documentación de conexiones físicas |
| resultados.md | Documentación de pruebas y resultados |

## Instrucciones de compilación

### Requisitos

- Visual Studio Code.
- MCUXpresso for VS Code.
- MCUXpresso SDK 26.9.0.
- Arm GNU Toolchain.
- LinkServer.
- CMake.
- Git.

### Clonar el repositorio

```bash
git clone https://github.com/thaliaaminishapimentel/ProyectofinalThaliaParqueo.git
cd ProyectofinalThaliaParqueo
```

También puede clonarse mediante GitHub Desktop.

### Configurar el proyecto

1. Abrir la carpeta del repositorio en Visual Studio Code.
2. Agregar el proyecto existente desde MCUXpresso for VS Code.
3. Asociar el MCUXpresso SDK correspondiente.
4. Seleccionar la placa frdmmcxa156.
5. Seleccionar Arm GNU Toolchain.
6. Configurar el perfil Debug.
7. Ejecutar Build Project.

El proyecto reutiliza la configuración de placa
del SDK correspondiente a lpadc/polling mediante
PROJECT_BOARD_PORT_PATH.

No es necesario importar otro ejemplo para sustituir
el código de este repositorio.

### Programación del microcontrolador

1. Conectar la placa mediante el puerto USB MCU-Link J21.
2. Seleccionar la configuración de depuración.
3. Programar el firmware utilizando LinkServer.
4. Reanudar la ejecución si se detiene en main.
5. Abrir el monitor serial.
6. Configurar el puerto COM correspondiente a 115200, 8N1.
7. Enviar HELP o STATUS.

El nombre del archivo ejecutable depende de la
configuración de compilación utilizada.

## Pruebas unitarias

Las funciones matemáticas pueden verificarse en un
computador con GCC, sin conectar el microcontrolador.

Desde la raíz del repositorio:

```bash
gcc -std=c11 -Wall -Wextra -Werror -pedantic -Isrc tests/test_logic.c -o test_logic
```

Ejecutar en Linux:

```bash
./test_logic
```

En Windows, si dispone de GCC:

```powershell
.\test_logic.exe
```

Resultado obtenido:

```
OK: 26 comprobaciones de ParkSense superadas.
```

| Categoría | Comprobaciones | Superadas |
|---|---:|---:|
| Distancia y temperatura | 4 | 4 |
| ADC | 3 | 3 |
| PWM | 5 | 5 |
| Alarma e histéresis | 8 | 8 |
| DAC | 6 | 6 |
| Total | 26 | 26 |

Las pruebas unitarias se ejecutaron con GCC 14.2.0.

## Resultados de las pruebas físicas

Durante el desarrollo del prototipo original se
comprobó el funcionamiento de los principales
periféricos de la FRDM-MCXA156.

| Prueba funcional | Resultado |
|---|---|
| Compilación del prototipo original | Aprobado |
| Programación del prototipo original | Aprobado |
| Comunicación UART | Aprobado |
| Sensor ultrasónico | Aprobado |
| ADC y potenciómetro | Aprobado |
| LED rojo | Aprobado |
| LED blanco y PWM | Aprobado |
| Sensor de temperatura | Aprobado |
| Pantalla LCD | Aprobado |
| Salida DAC | Aprobado |
| Pulsador SW2 | Aprobado |
| Comandos seriales | Aprobado |

### Alcance de la validación

Las 12 comprobaciones funcionales corresponden
al prototipo original probado físicamente.

Las 26 comprobaciones unitarias corresponden
a las funciones matemáticas del repositorio definitivo.

La compilación ARM y programación de la versión
reorganizada requieren una verificación independiente.

No se realizó una calibración metrológica de la
distancia ni se registraron valores exactos
de tensión del DAC.

Consultar:

[Resultados y validación](docs/resultados.md)

## Precauciones eléctricas

- Desconectar la alimentación antes de modificar el montaje.
- Mantener todas las tierras en común.
- No aplicar 5 V directamente a los pines del microcontrolador.
- Utilizar un divisor de tensión para la señal ECHO.
- Utilizar resistencias limitadoras de corriente en los LED.
- Verificar la compatibilidad eléctrica del módulo LCD.
- No conectar pull-ups de 5 V directamente al bus I2C.
- Comprobar la polaridad de todos los componentes.

## Conclusión

ParkSense integra los periféricos GPIO, ADC, DAC,
TIMER, UART, I2C y PWM en una aplicación de
asistencia de estacionamiento.

El proyecto combina adquisición de señales,
procesamiento de información, temporización,
comunicación serial, generación de alertas visuales
y una interfaz de visualización.

Las pruebas funcionales del prototipo original
y las comprobaciones matemáticas realizadas
demuestran la viabilidad del sistema como
proyecto académico de sistemas embebidos.

ParkSense no constituye un sistema automotriz
de seguridad certificado.

## Referencias

- [NXP Semiconductors](https://www.nxp.com/)
- [MCUXpresso SDK Examples](https://github.com/nxp-mcuxpresso/mcuxsdk-examples)
- [Documentación MCUXpresso SDK](https://mcuxpresso.nxp.com/)
- [Repositorio del segundo parcial](https://github.com/thaliaaminishapimentel/thaliaparcial2micro)
- [Repositorio del prototipo original](https://github.com/thaliaaminishapimentel/ParkSense-Testtttttttt)
