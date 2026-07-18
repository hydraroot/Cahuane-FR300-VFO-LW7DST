# Cahuane FR300 VFO — LW7DST 21/07/2023

VFO / generador de RF digital para radio de HF, basado en **Arduino Nano** y el generador de frecuencia **Si5351**, con pantalla **OLED SH1106** (I2C) y sintonía por **encoder rotativo**.

Basado en el proyecto original *"10kHz to 120MHz VFO/RF Generator with Si5351 and Arduino Nano"* adaptado por LW7DST — Cahuane FR300 VFO, 2023, Argentina.

## Hardware utilizado

- Arduino Nano
- Módulo generador Si5351 (I2C)
- Pantalla OLED SH1106 128x64 (I2C)
- Encoder rotativo (con pulsador para cambio de paso)
- Selector 1-2-3 del mismo Cahuane FR300 para seleccionar las bandas (80m, 40m, 20m)
- Circuito del S-meter (2 entradas analógicas, para dos rangos de ganancia TX-MIC/RX-S-METER)

## Librerías necesarias

Copiar las carpetas de las librerias, dentro de la carpeta libraries de su arduino

## Carpeta build
Si no se quiere modificar el codigo y solo necesita programar el arduino nano, en la carpeta build esta el
archivo cahuane_final_copy.ino.with_bootloader.bin listo para subir al arduino nano

## Conexiones (pinout)

### Bus I2C — Display OLED SH1106 y Si5351

Ambos módulos comparten el mismo bus I2C del Nano.

| Arduino Nano | Señal | Conectar a |
|---|---|---|
| A4 | SDA | SDA del OLED **y** SDA del Si5351 |
| A5 | SCL | SCL del OLED **y** SCL del Si5351 |
| 5V | VCC | VCC del OLED y VCC del Si5351 |
| GND | GND | GND del OLED y GND del Si5351 |


> Dirección I2C del display configurada en el código: `0x3C`.

### Encoder rotativo (sintonía de frecuencia)

| Arduino Nano | Función |
|---|---|
| D2 | Encoder — pin A (interrupción) |
| D3 | Encoder — pin B (interrupción) |
| GND | Común del encoder |

Ambos pines configurados como `INPUT_PULLUP`. La lectura se hace por interrupción por cambio de pin (`PCINT18`/`PCINT19`), sin necesidad de polling en el `loop()`.

### Pulsador de paso de sintonía (step)

| Arduino Nano | Función |
|---|---|
| A0 (`tunestep`) | Botón que cambia el paso: 1Hz → 10Hz → 100Hz → 1KHz → 5KHz → 10KHz → 100KHz → 1MHz |

Configurado como `INPUT_PULLUP` → el botón debe conectar el pin a **GND** al presionarlo. Es común que este pulsador sea el mismo del eje del encoder.

### Selector de banda posiciones 1-2-3

| Arduino Nano | Banda | Rango que fuerza al presionar |
|---|---|---|
| A1 | 80m | 3.535 – 3.900 MHz |
| A2 | 40m | 6.800 – 7.900 MHz |
| A3 | 20m | 13.500 – 14.900 MHz |

Todos configurados como `INPUT_PULLUP` → Selector conecta el pin a **GND** al mover 1-2-3.

> 📻 **Sobre los límites de banda:** los rangos de arriba son los **límites de sintonía** (hasta dónde te deja mover el VFO al girar el encoder), no lo que muestra el display como "BAND". El display solo etiqueta la banda (80M/40M/20M) cuando la frecuencia cae **dentro del segmento real de radioaficionados**:
> - **80M** en pantalla: 3.635 – 3.800 MHz
> - **40M** en pantalla: 7.000 – 7.300 MHz
> - **20M** en pantalla: 14.000 – 14.350 MHz
>
> La diferencia entre el límite de sintonía y el segmento de radioaficionados es a propósito: se dejó un margen extra para poder escuchar un poco más allá de la banda (por ejemplo, emisoras o tráfico fuera del segmento de aficionados), aunque en ese tramo el display no muestre ninguna etiqueta de banda.



### S-Metro / Medidor de RF (entradas analógicas)

| Arduino Nano | Función | Origen de la señal |
|---|---|---|
| A7 (`adc`) | S-meter en **recepción (RX)** | Se toma de la etapa de FI (frecuencia intermedia) del receptor |
| A6 (`adc2`) | Medidor de **transmisión (TX)** | Se toma de la señal del micrófono |

El código lee primero `A6` (TX/micrófono); si el valor es menor a 90 (es decir, no hay señal de micrófono presente, o sea que el equipo está en RX), usa la lectura de `A7` (S-metro de FI) en su lugar. De esta forma, la misma barra gráfica del display funciona como **S-metro en recepción** y como **medidor de modulación en transmisión**, según el estado del equipo (RX/TX), sin necesidad de un pin adicional que indique el modo.

`S_GAIN` / `S_GAIN2` ajustan la sensibilidad de cada entrada analógica:

`S_GAIN` / `S_GAIN2` ajustan la sensibilidad de la entrada analógica del S-metro:
- 101 = 500mV
- 202 = 1V
- 303 = 1.5V
- 404 = 2V
- 505 = 2.5V
- 1010 = 5V (máx)

### Salida de RF (Si5351 → etapa de RF)

- El Si5351 se configura para usar únicamente **CLK0** como salida activa, con corriente de excitación de 8mA.
- **CLK1** y **CLK2** quedan deshabilitados por software.
- La salida CLK0 del módulo Si5351 se conecta a la etapa mezcladora/RF del transceptor (fuera del alcance del Nano).

## Resumen visual de pines del Nano

```
                     ┌─────────────┐
        Encoder A ── │ D2       D13│
        Encoder B ── │ D3       3V3│
                     │          REF│
                     │           A7│── S-Meter RX (desde FI)
                     │           A6│── Meter TX (desde micrófono)
                     │           A5│── I2C SCL (OLED + Si5351)
                     │           A4│── I2C SDA (OLED + Si5351)
Boton paso (step) ── │ A0        A3│── Banda 20m
     Banda 80m    ── │ A1        A2│── Banda 40m
                     └─────────────┘
```

## Notas de funcionamiento

- **IF (frecuencia intermedia):** fija en `-2000` (2 kHz), se suma/resta a la frecuencia mostrada antes de pasarla al Si5351. Ajustable según el diseño del receptor/transceptor.
- **Calibración del cristal (`XT_CAL_F`):** en `0`. Si el módulo Si5351 tiene desviación de frecuencia, se ajusta acá (aumentar el valor baja la frecuencia real y viceversa).
- **Frecuencia inicial (`FREQ_INIT`):** `0` Hz al arrancar.
- **Rango general de sintonía libre (sin banda seleccionada):** 1 MHz a 15.05 MHz aproximadamente.
- El display muestra la etiqueta de banda (80M/40M/20M) únicamente dentro del segmento de radioaficionados correspondiente; fuera de esos rangos (pero dentro del límite permitido por cada botón) no se muestra ninguna etiqueta, aunque el VFO sigue generando señal.


GRAN PARTE DE ESTE README FUE HECHO CON IA PUEDE HABER INCONSISTENCIAS

ESTARE CUANDO TENGA TIEMPO SUBIENDO INFO QUE SIRVA PARA HACER ALGUNAS CONEXIONES

73' de LW7DST

