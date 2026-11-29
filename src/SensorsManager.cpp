#include "SensorsManager.h"
#include <Wire.h>
#include <math.h>

/**
 * @file SensorsManager.cpp
 * @brief Implementación del gestor de sensores para el Corolla Eco-Coach.
 */

SensorsManager::SensorsManager()
    : offsetX(0.0f),
      offsetY(0.0f),
      offsetZ(0.0f),
      filteredAx(0.0f),
      filteredAy(0.0f),
      filteredAz(0.0f),
      currentG(0.0f),
      smoothedKnobRaw(2048.0f),
      knobNormalized(0.5f),
      gThreshold(0.40f),
      shtFound(false),
      qmpFound(false),
      envAvailable(false),
      shtReadSuccess(false),
      qmpReadSuccess(false),
      temperature(0.0f),
      humidity(0.0f),
      altitude(0.0f),
      lastEnvReadTime(0) {}

void SensorsManager::begin() {
    // Configuración del pin analógico de la perilla (Port B - GPIO 36)
    pinMode(PIN_ANGLE_SENSOR, INPUT);
    analogSetAttenuation(ADC_11db); // Rango completo de 0 a 3.3V (0 a 4095)

    // Inicializar bus I2C para Port A (SDA=21, SCL=22)
    Wire.begin(PORT_A_SDA, PORT_A_SCL, 400000U);
    Wire.setTimeOut(50); // Timeout breve para garantizar que nunca se trabe el CPU

    shtFound = sht30.begin(&Wire);
    qmpFound = qmp6988.begin(&Wire, QMP6988_I2C_ADDR);

    envAvailable = (shtFound && qmpFound);

    // Lectura inicial del potenciómetro
    float rawPot = (float)analogRead(PIN_ANGLE_SENSOR);
    smoothedKnobRaw = rawPot;
    knobNormalized = constrain(rawPot / 4095.0f, 0.0f, 1.0f);
    gThreshold = G_THRESHOLD_MIN + knobNormalized * (G_THRESHOLD_MAX - G_THRESHOLD_MIN);
}

void SensorsManager::calibrateZero() {
    float sumX = 0.0f;
    float sumY = 0.0f;
    float sumZ = 0.0f;

    // Promediar 20 lecturas para establecer el plano de reposo estático
    for (int i = 0; i < CALIBRATION_SAMPLES; i++) {
        float ax = 0.0f, ay = 0.0f, az = 0.0f;
        M5.Imu.getAccel(&ax, &ay, &az);
        sumX += ax;
        sumY += ay;
        sumZ += az;
        delay(CALIBRATION_DELAY_MS);
    }

    offsetX = sumX / (float)CALIBRATION_SAMPLES;
    offsetY = sumY / (float)CALIBRATION_SAMPLES;
    offsetZ = sumZ / (float)CALIBRATION_SAMPLES;

    // Reiniciar los estados internos del filtro para evitar transitorios
    filteredAx = 0.0f;
    filteredAy = 0.0f;
    filteredAz = 0.0f;
    currentG = 0.0f;
}

void SensorsManager::update() {
    updateImu();
    updateAngleSensor();
    updateEnvSensors();
}

void SensorsManager::updateImu() {
    float rawAx = 0.0f, rawAy = 0.0f, rawAz = 0.0f;

    if (M5.Imu.getAccel(&rawAx, &rawAy, &rawAz)) {
        // Sustracción de offset de calibración
        float zeroedAx = rawAx - offsetX;
        float zeroedAy = rawAy - offsetY;
        float zeroedAz = rawAz - offsetZ;

        // Filtro EMA para eliminar vibraciones mecánicas del motor y del asfalto:
        // filtered = (1 - alpha) * filtered + alpha * nuevo_valor
        filteredAx = (1.0f - EMA_ALPHA_ACCEL) * filteredAx + EMA_ALPHA_ACCEL * zeroedAx;
        filteredAy = (1.0f - EMA_ALPHA_ACCEL) * filteredAy + EMA_ALPHA_ACCEL * zeroedAy;
        filteredAz = (1.0f - EMA_ALPHA_ACCEL) * filteredAz + EMA_ALPHA_ACCEL * zeroedAz;

        // Magnitud horizontal de aceleración (aceleraciones longitudinales y laterales)
        currentG = sqrtf(filteredAx * filteredAx + filteredAy * filteredAy);
    }
}

void SensorsManager::updateAngleSensor() {
    float rawKnob = (float)analogRead(PIN_ANGLE_SENSOR);

    // Suavizado EMA del potenciómetro para evitar ruido eléctrico en la entrada analógica
    smoothedKnobRaw = (1.0f - EMA_ALPHA_ANGLE) * smoothedKnobRaw + EMA_ALPHA_ANGLE * rawKnob;
    
    // Normalizar a rango 0.0 - 1.0
    knobNormalized = constrain(smoothedKnobRaw / 4095.0f, 0.0f, 1.0f);

    // Mapear linealmente al rango de sensibilidad [0.25G - 0.55G]
    gThreshold = G_THRESHOLD_MIN + knobNormalized * (G_THRESHOLD_MAX - G_THRESHOLD_MIN);
}

void SensorsManager::updateEnvSensors() {
    uint32_t now = millis();

    // Verificación de intervalo periódico (cada 2 segundos)
    if (now - lastEnvReadTime < ENV_UPDATE_INTERVAL_MS) {
        return;
    }
    lastEnvReadTime = now;

    // Si los sensores no estaban presentes, se hace una comprobación rápida y no bloqueante
    if (!shtFound || !qmpFound) {
        if (!shtFound) {
            shtFound = sht30.begin(&Wire);
        }
        if (!qmpFound) {
            qmpFound = qmp6988.begin(&Wire, QMP6988_I2C_ADDR);
        }
    }

    // Lectura de temperatura y humedad (SHT30)
    shtReadSuccess = shtFound && sht30.update();
    if (shtReadSuccess) {
        temperature = sht30.cTemp;
        humidity = sht30.humidity;
    }

    // Lectura de altitud barométrica (QMP6988)
    qmpReadSuccess = qmpFound && qmp6988.update();
    if (qmpReadSuccess) {
        altitude = qmp6988.altitude;
    }

    envAvailable = shtReadSuccess && qmpReadSuccess;
}
