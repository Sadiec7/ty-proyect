#pragma once

#include <Arduino.h>

/**
 * @file Config.h
 * @brief Configuración centralizada del proyecto Corolla Eco-Coach.
 * 
 * Contiene todas las definiciones de hardware, pines, constantes de física,
 * tiempos, umbrales de detección y la paleta de colores temáticos inspirada
 * en el cuadro de instrumentos "Optitron" del Toyota Corolla 2016.
 */

// ============================================================================
// ASIGNACIÓN DE PINES Y PUERTOS DE HARDWARE
// ============================================================================

// Tira de 10 LEDs RGB integrados en la base M5GO
#define PIN_LED_DATA            15          // Pin de datos para FastLED (SK6812)
#define NUM_LEDS                10          // 10 LEDs en la base M5GO (5 a cada lado)

// Unit Angle (Potenciómetro de ajuste de sensibilidad G) en Port B
#define PIN_ANGLE_SENSOR        36          // GPIO 36 (ADC1_CH0, entrada analógica exclusiva)

// Unit ENV-III (Sensor de temperatura, humedad y presión) en Port A (I2C)
#define PORT_A_SDA              21          // I2C SDA
#define PORT_A_SCL              22          // I2C SCL
#define SHT30_I2C_ADDR          0x44        // Dirección I2C del sensor de humedad/temp SHT30
#define QMP6988_I2C_ADDR        0x70        // Dirección I2C del barómetro QMP6988 (Slave Address H)

// ============================================================================
// CONSTANTES DE FÍSICA Y FILTRADO (IMU Y SENSORES)
// ============================================================================

// Filtro EMA (Exponential Moving Average) para acelerómetro:
// new_filtered = (1 - ALPHA) * old_filtered + ALPHA * raw_value
// ALPHA = 0.20 significa un peso de 0.80 para lecturas pasadas y 0.20 para la actual.
#define EMA_ALPHA_ACCEL         0.20f       // Suavizado de vibraciones mecánicas del chasis
#define EMA_ALPHA_ANGLE         0.15f       // Suavizado para la perilla analógica de sensibilidad

// Rango de sensibilidad de fuerza G configurable mediante la perilla
#define G_THRESHOLD_MIN         0.25f       // Umbral mínimo (más estricto) en Gs
#define G_THRESHOLD_MAX         0.55f       // Umbral máximo (más tolerante) en Gs

// Porcentaje del umbral para clasificar conducción moderada vs eco
#define MODERATE_RATIO          0.65f       // 65% del umbral actual marca transición a MODERATE

// Calibración de cero inicial (Tara)
#define CALIBRATION_SAMPLES     20          // Número de muestras a promediar
#define CALIBRATION_DELAY_MS    15          // Pausa entre muestras durante la tara (ms)

// Detección de eventos bruscos (Harsh Events)
#define MIN_HARSH_EVENT_MS      200         // Duración mínima continua por encima del umbral (ms)
#define COOLDOWN_HARSH_EVENT_MS 3000        // Tiempo de espera obligatorio entre eventos registrados (ms)

// Penalizaciones y recuperación del Eco-Score (0 - 100%)
#define SCORE_INITIAL           100.0f      // Eco-Score inicial perfecto
#define SCORE_HARSH_PENALTY     5.0f        // Puntos deducidos por cada evento brusco confirmado
#define SCORE_RECOVERY_INTERVAL 15000       // Intervalo de manejo ECO para recuperar puntos (ms)
#define SCORE_RECOVERY_POINTS   0.5f        // Puntos recuperados por periodo continuo en ECO

// ============================================================================
// TIEMPOS DE OPERACIÓN Y REFREZCO
// ============================================================================

#define SPLASH_DURATION_MS      2500        // Duración de la pantalla de bienvenida Toyota (ms)
#define FRAME_DELAY_MS          40          // Periodo entre cuadros (~25 FPS sin parpadeo)
#define ENV_UPDATE_INTERVAL_MS  2000        // Lectura periódica del sensor ambiental (cada 2 s)
#define HOLD_RESET_TRIP_MS      2000        // Tiempo de pulsación prolongada de BtnC para reset (ms)
#define HOLD_POWER_OFF_MS       3000        // Tiempo de pulsación prolongada de BtnB para apagar
#define CLIMATE_MESSAGE_INTERVAL_MS (25UL * 60UL * 1000UL)
#define CLIMATE_MESSAGE_DURATION_MS 12000UL

// ============================================================================
// BRILLO Y PREFERENCIAS (NVS)
// ============================================================================

#define NVS_NAMESPACE           "ecocoach"  // Espacio de nombres para Preferences.h
#define KEY_NIGHT_MODE          "night_mode"// Llave NVS para modo Día/Noche
#define KEY_SOUND_ACTIVE        "sound_on"  // Llave NVS para estado del sonido
#define KEY_POWER_SAVE          "power_save"

// Niveles de brillo de la pantalla TFT (0 - 255)
#define SCREEN_BRIGHTNESS_DAY   220         // Brillo diurno óptimo
#define SCREEN_BRIGHTNESS_NIGHT 55          // Brillo nocturno tipo tablero Optitron atenuado
#define SCREEN_BRIGHTNESS_POWER_SAVE 25

// Niveles de brillo para los LEDs laterales (0 - 255)
#define LED_BRIGHTNESS_DAY      150         // Brillo diurno
#define LED_BRIGHTNESS_NIGHT    35          // Brillo nocturno suave

// ============================================================================
// TONOS DE AUDIO Y BOCINA (M5.Speaker)
// ============================================================================

#define BEEP_FREQ_CONFIRM_HZ    2400        // Tono agudo de confirmación (Tara / Acción)
#define BEEP_DURATION_SHORT_MS  60          // Duración pitido corto (ms)

#define BEEP_FREQ_CLICK_HZ      1800        // Tono sutil al cambiar de pantalla
#define BEEP_DURATION_CLICK_MS  25          // Duración click (ms)

#define BEEP_FREQ_HARSH_HZ      850         // Tono de advertencia ante manejo brusco
#define BEEP_DURATION_HARSH_MS  160         // Duración alerta (ms)

#define BEEP_FREQ_RESET_HZ      1200        // Tono de confirmación al resetear viaje
#define BEEP_DURATION_RESET_MS  300         // Duración pitido de reinicio (ms)

// ============================================================================
// PALETA DE COLORES TOYOTA COROLLA 2016 (OPTITRON COCKPIT THEME)
// ============================================================================

#define COLOR_BLACK             0x0000      // Fondo negro azabache
#define COLOR_WHITE             0xFFFF      // Blanco Optitron de alta legibilidad
#define COLOR_TOYOTA_RED        0xD800      // Rojo oficial Toyota / Agujas deportivas
#define COLOR_TOYOTA_SILVER     0xCE79      // Cromo satinado de molduras y biseles

// Colores del cuadro de instrumentos Optitron del Corolla 2016
#define COLOR_COROLLA_BG        0x0842      // Azul medianoche profundo (tablero Corolla)
#define COLOR_COROLLA_CARD      0x08E6      // Fondo de tarjeta digital MID
#define COLOR_COROLLA_BORDER    0x19AA      // Bordes de tarjetas Optitron
#define COLOR_COROLLA_ICE_BLUE  0x067F      // Azul Hielo (Ice Blue) retroiluminación Optitron
#define COLOR_COROLLA_CYAN_GLOW 0x5EBF      // Resplandor cian suave de relojes
#define COLOR_COROLLA_ECO_GREEN 0x0746      // Verde del indicador "ECO" oficial de Toyota
#define COLOR_COROLLA_AMBER     0xFDA0      // Ámbar de advertencia
#define COLOR_COROLLA_MUTED     0x7BCF      // Azul grisáceo para textos secundarios

// Mapeos generales de interfaz
#define COLOR_DARK_GRAY         COLOR_COROLLA_CARD
#define COLOR_CARD_BORDER       COLOR_COROLLA_BORDER
#define COLOR_LIGHT_GRAY        COLOR_COROLLA_MUTED
#define COLOR_ECO_GREEN         COLOR_COROLLA_ECO_GREEN
#define COLOR_MODERATE_YELLOW   COLOR_COROLLA_AMBER
#define COLOR_HARSH_RED         COLOR_TOYOTA_RED

#define COLOR_RADAR_BG          0x0083      // Interior del reloj analógico (azul muy oscuro)
#define COLOR_RADAR_RINGS       0x11E7      // Anillos concéntricos Optitron
#define COLOR_RADAR_AXIS        0x19EA      // Ejes y marcas radiales

// Dimensiones de pantalla
#define SCREEN_WIDTH            320
#define SCREEN_HEIGHT           240

// ============================================================================
// ENUMERACIONES DEL SISTEMA
// ============================================================================

/**
 * @brief Estados de conducción evaluados por el EcoTracker.
 */
enum EcoState {
    STATE_ECO,          // Conducción suave, dentro de límites de alta eficiencia
    STATE_MODERATE,     // Aceleración/frenado intermedio, próximo al límite
    STATE_HARSH         // Superación del límite configurado (evento brusco)
};

/**
 * @brief Pantallas navegables de la interfaz de usuario.
 */
enum AppScreen {
    SCREEN_RADAR = 0,           // Pantalla 1: Radar de Fuerzas G estilo Optitron
    SCREEN_TRIP_SUMMARY = 1,    // Pantalla 2: Resumen del viaje (MID Corolla) y ENV-III
    SCREEN_SETTINGS = 2,        // Pantalla 3: Ajustes de sonido, brillo y sensibilidad
    SCREEN_COUNT = 3            // Total de pantallas navegables
};
