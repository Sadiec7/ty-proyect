#pragma once

#include "Config.h"
#include <M5Unified.h>
#include <M5UnitENV.h>

/**
 * @class SensorsManager
 * @brief Gestiona la adquisición y acondicionamiento de todos los sensores del sistema.
 * 
 * Encapsula:
 * - IMU interno (M5Unified): función calibrateZero() con promedio de 20 muestras,
 *   filtro EMA 0.80/0.20 para vibraciones de cabina y cálculo de magnitud horizontal G.
 * - Sensor de Ángulo (Port B, GPIO 36): lectura analógica filtrada para regular el umbral G.
 * - Sensor ENV-III (Port A, I2C): lectura periódica (cada 2 s) de temperatura (°C),
 *   humedad (%) y altitud aproximada (m), manejando desconexiones con gracia sin bloquear.
 */
class SensorsManager {
public:
    SensorsManager();

    /**
     * @brief Inicializa los buses de comunicación y periféricos de sensores.
     */
    void begin();

    /**
     * @brief Actualiza las lecturas de los sensores en cada ciclo del loop.
     */
    void update();

    /**
     * @brief Realiza la calibración de cero inicial (tara) del acelerómetro,
     * promediando 20 muestras consecutivas para sustraer los offsets x0, y0, z0.
     */
    void calibrateZero();

    // ========================================================================
    // MÉTODOS DE CONSULTA (GETTERS)
    // ========================================================================

    // Componentes de aceleración filtrada en Gs
    float getAx() const { return filteredAx; }
    float getAy() const { return filteredAy; }
    float getAz() const { return filteredAz; }

    // Magnitud de aceleración horizontal combinada: sqrt(Ax^2 + Ay^2)
    float getCurrentG() const { return currentG; }

    // Umbral de sensibilidad G actual determinado por la perilla
    float getGThreshold() const { return gThreshold; }

    // Lectura normalizada de la perilla (0.0 a 1.0)
    float getKnobNormalized() const { return knobNormalized; }

    // Datos ambientales del ENV-III
    float getTemperature() const { return temperature; }
    float getHumidity() const { return humidity; }
    float getAltitude() const { return altitude; }
    bool isEnvAvailable() const { return envAvailable; }
    bool isShtFound() const { return shtFound; }
    bool isQmpFound() const { return qmpFound; }
    bool wasShtReadSuccessful() const { return shtReadSuccess; }
    bool wasQmpReadSuccessful() const { return qmpReadSuccess; }

private:
    void updateImu();
    void updateAngleSensor();
    void updateEnvSensors();

    // Offsets de calibración estática de la IMU
    float offsetX;
    float offsetY;
    float offsetZ;

    // Valores acondicionados tras filtro EMA
    float filteredAx;
    float filteredAy;
    float filteredAz;
    float currentG;

    // Potenciómetro de sensibilidad
    float smoothedKnobRaw;
    float knobNormalized;
    float gThreshold;

    // Dispositivos y estado del ENV-III
    SHT3X sht30;
    QMP6988 qmp6988;
    bool shtFound;
    bool qmpFound;
    bool envAvailable;
    bool shtReadSuccess;
    bool qmpReadSuccess;
    float temperature;
    float humidity;
    float altitude;
    uint32_t lastEnvReadTime;
};
