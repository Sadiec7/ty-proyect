# Corolla Eco-Coach · Optitron Telemetry

<p align="center">
  <img src="assets/toyota_logo_card.svg" width="180" alt="Toyota Corolla Eco-Coach Logo" />
</p>

<p align="center">
  <strong>Toyota Corolla 2016 · Eco-Coach</strong>
</p>

<h3 align="center">
  Sistema Embebido de Telemetria Dinamica y Evaluacion de Conduccion Eficiente
</h3>

<p align="center">
  Desarrollado para <strong>M5Stack M5GO V2.7 (ESP32)</strong> · Cuadro de Instrumentos Optitron
</p>

<p align="center">
  <a href="https://isocpp.org/"><img src="https://img.shields.io/badge/Language-C%2B%2B17-00599C?style=flat-square" alt="Language C++17"></a>
  <a href="https://platformio.org/"><img src="https://img.shields.io/badge/Platform-PlatformIO-F68212?style=flat-square" alt="PlatformIO"></a>
  <a href="https://m5stack.com/"><img src="https://img.shields.io/badge/Hardware-M5Stack%20M5GO-EB0A1E?style=flat-square" alt="Hardware M5Stack M5GO"></a>
  <a href="#"><img src="https://img.shields.io/badge/Vehicle-Toyota%20Corolla%202016-D00010?style=flat-square" alt="Vehicle Toyota Corolla 2016"></a>
  <a href="#"><img src="https://img.shields.io/badge/Cockpit-Optitron%20Ice%20Blue-00C8F8?style=flat-square" alt="Cockpit Optitron"></a>
  <a href="#"><img src="https://img.shields.io/badge/Display-320x240%20%40%2025FPS-1A2A44?style=flat-square" alt="Display 320x240"></a>
</p>

---

Sistema embebido de telemetria vehicular y entrenamiento de conduccion eficiente (Eco-Driving) inspirado en el cuadro de instrumentos Optitron del Toyota Corolla 2016, implementado en C++ sobre la plataforma M5Stack M5GO V2.7 (ESP32) utilizando PlatformIO y el framework Arduino.

El sistema monitoriza aceleraciones longitudinales y laterales, evalua habitos de manejo en tiempo real mediante un algoritmo de puntuacion (Eco-Score), detecta y clasifica eventos bruscos por direccion, supervisa el clima de la cabina y ofrece retroalimentacion visual y auditiva sincronizada.

---

## Caracteristicas Principales

- Pantalla de inicio con el logotipo vectorial oficial de Toyota (SVG rasterizado de alta definicion) y barrido luminoso en la base.
- Interfaz grafica de 320x240 pixeles a ~25 FPS sin parpadeo mediante doble bufer en sprite (M5Canvas).
- Estetica Optitron Corolla 2016 con retroiluminacion en color Azul Hielo (Ice Blue), azul medianoche y el indicador oficial verde ECO.
- Radar G en tiempo real con estela inercial de trayectoria (ultimos 6 puntos con desvanecimiento gradual).
- Desglose direccional inteligente de eventos bruscos:
  - Frenadas violentas (-Ay).
  - Aceleraciones agresivas (+Ay).
  - Curvas o volantazos bruscos (|Ax| > |Ay|).
- Filtro digital EMA (0.80 historico / 0.20 actual) para amortiguar vibraciones mecanicas del chasis y asfalto.
- Calibracion estatica de cero (tara) mediante promedio de 20 muestras.
- Algoritmo de evaluacion Eco-Score (0 a 100%) con penalizacion por maniobras violentas y recuperacion por conduccion suave sostenida.
- Monitoreo ambiental de cabina con sensor Unit ENV-III (temperatura, humedad y altitud barometrica) con manejo no bloqueante si el sensor no esta conectado.
- Ajuste dinamico de sensibilidad G mediante perilla analogica en rango configurable de 0.25 G a 0.55 G.
- Semaforo perimetral de 10 LEDs RGB (SK6812) con transicion verde/ambar/rojo estroboscopico.
- Persistencia de configuraciones (Modo Dia/Noche y Sonido ON/OFF) en memoria flash no volatil (NVS) mediante Preferences.h.
- Indicador grafico de bateria con porcentaje real y reloj digital en la barra de estado.

---

## Requisitos de Hardware

1. M5Stack M5GO V2.7 (Modulo Core ESP32 con pantalla TFT 320x240, altavoz interno, IMU de 6 ejes, 3 botones fisicos y base con 10 LEDs RGB SK6812).
2. Unit ENV-III (Sensor de temperatura/humedad SHT30 y barometro QMP6988).
3. Unit Angle (Potenciometro rotativo analogico de 10k).
4. Cable USB Tipo C con soporte de datos.

### Asignacion de Puertos y Pines

- Tira LED RGB de Base: GPIO 15 (SK6812, orden de color GRB, 10 LEDs).
- Unit Angle (Perilla): Port B (GPIO 36, entrada analogica ADC1_CH0).
- Unit ENV-III (Ambiente): Port A (I2C: SDA en GPIO 21, SCL en GPIO 22).
- Pantalla, IMU, Altavoz y Botones: Gestionados internamente por la libreria M5Unified.

---

## Requisitos de Software

- Python 3.8 o superior instalado en el sistema.
- PlatformIO Core (CLI) o PlatformIO IDE para VSCode.
- Controladores del conversor USB-UART (CP210x o CH9102 segun la revision del M5Stack).

---

## Estructura del Proyecto

```
.
|-- .gitignore                  # Exclusion de artefactos de compilacion y temporales
|-- platformio.ini              # Configuracion de entorno, plataforma y dependencias
|-- assets/
|   `-- toyota_logo_card.svg    # Emblema oficial en tarjeta grafica para documentacion
|-- include/
|   |-- Config.h                # Constantes de hardware, fisica, tiempos y colores
|   |-- EcoTracker.h            # Evaluador de dinamica, score y clasificacion direccional
|   |-- LedController.h         # Controlador de LEDs RGB laterales (FastLED)
|   |-- SensorsManager.h        # Gestor de IMU, filtro EMA, perilla y ENV-III
|   |-- ToyotaLogo.h            # Bitmap monocromo en Flash PROGMEM derivado del SVG
|   |-- toyota_logo.svg         # Archivo vectorial SVG original de la marca
|   `-- UIManager.h             # Motor grafico, radar con estela y pantallas MID
`-- src/
    |-- EcoTracker.cpp          # Implementacion de logica de eventos y score
    |-- LedController.cpp       # Implementacion de semaforo y animaciones LED
    |-- main.cpp                # Bucle principal, control de botones y orquestacion
    |-- SensorsManager.cpp      # Adquisicion no bloqueante y acondicionamiento
    `-- UIManager.cpp           # Renderizado de interfaz en M5Canvas
```

---

## Guia de Compilacion y Ejecucion

### 1. Clonar o acceder al directorio del proyecto

Abra una terminal en la raiz del repositorio:

```bash
cd ty-prototipe
```

### 2. Compilar el proyecto

Ejecute el comando de compilacion para verificar el codigo y descargar las dependencias necesarias:

```bash
python -m platformio run
```

### 3. Cargar el firmware en el M5Stack

Conecte el dispositivo mediante el cable USB-C y ejecute:

```bash
python -m platformio run --target upload
```

PlatformIO detectara automaticamente el puerto serie (por ejemplo, COM5 en Windows o /dev/ttyUSB0 en Linux) y flasheara el binario.

### 4. Monitorear la salida serie (Opcional)

Para visualizar mensajes de arranque y depuracion a 115200 baudios:

```bash
python -m platformio run --target monitor
```

Para salir del monitor serie, presione `Ctrl + ]`.

---

## Controles y Navegacion

El sistema se controla mediante los tres botones frontales del M5Stack y la perilla analogica:

### Boton A (Izquierda)
- En Pantalla de Radar y Resumen: Ejecuta la calibracion estatica de reposo (Tara) y emite un tono corto de confirmacion.
- En Pantalla de Ajustes: Alterna el sonido de alerta dinamica entre ACTIVADO y SILENCIO.

### Boton B (Centro)
- Cambia secuencialmente de pantalla:
  1. Radar Optitron G (Telemetria vectorial en tiempo real).
  2. Drive Info (Resumen estadistico de viaje y clima de cabina).
  3. Ajustes MID (Configuracion del sistema).

### Boton C (Derecha)
- Pulsacion corta: Alterna el modo de brillo entre DIA (alto brillo) y NOCHE (retroiluminacion atenuada). El cambio afecta tanto a la pantalla TFT como a la tira de LEDs laterales y se guarda en NVS.
- Mantener presionado por 2 segundos: Reinicia las estadisticas acumuladas del viaje (tiempo transcurrido, eventos bruscos, Max G y Eco-Score) con un pitido largo de confirmacion.

### Perilla Unit Angle (Port B)
- Al girar la perilla se ajusta en tiempo real el umbral limite de fuerza G admisible entre 0.25 G (modo estricto) y 0.55 G (modo permisivo). El cambio se refleja visualmente en el anillo rojo del radar y en la barra de ajustes.

---

## Licencia

Este proyecto fue desarrollado con fines educativos y de telemetria automotriz para la comunidad de desarrollo embebido. El emblema y los distintivos de marca pertenecen a Toyota Motor Corporation.
