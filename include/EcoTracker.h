#pragma once

#include "Config.h"

/**
 * @class EcoTracker
 * @brief Evalúa el desempeño dinámico del conductor y registra estadísticas de viaje.
 * 
 * Responsabilidades:
 * - Clasifica en tiempo real el estado de conducción: ECO, MODERATE, HARSH.
 * - Detecta y contabiliza eventos bruscos (frenadas, aceleraciones o giros violentos)
 *   exigiendo un mínimo de 200 ms continuos por encima del umbral y respetando un
 *   cooldown de 3000 ms entre eventos para no duplicar un mismo incidente.
 * - Desglose Direccional Inteligente: Clasifica el evento en Frenada (-Ay),
 *   Aceleración (+Ay) o Curva/Viraje brusco (|Ax| > |Ay|).
 * - Calcula y actualiza el Eco-Score (0 a 100%), registrando penalizaciones y
 *   recuperación gradual por manejo eficiente sostenido.
 * - Registra la aceleración máxima observada (Max G) y el tiempo total del viaje.
 * - Proporciona el método resetTrip() para reiniciar todas las métricas del viaje.
 */
class EcoTracker {
public:
    EcoTracker();

    /**
     * @brief Inicializa los contadores y temporizadores del viaje.
     */
    void begin();

    /**
     * @brief Actualiza la lógica de evaluación con las lecturas vectoriales actuales.
     * @param currentG Magnitud horizontal de aceleración actual en Gs.
     * @param gThreshold Umbral límite de aceleración configurado con la perilla.
     * @param ax Componente lateral de aceleración en Gs.
     * @param ay Componente longitudinal de aceleración en Gs.
     */
    void update(float currentG, float gThreshold, float ax, float ay);

    /**
     * @brief Reinicia todos los datos estadísticos del viaje (tiempo, score, eventos, Max G).
     */
    void resetTrip();

    // ========================================================================
    // GETTERS
    // ========================================================================

    EcoState getState() const { return currentState; }
    uint32_t getHarshEventCount() const { return harshEventCount; }
    uint32_t getHarshBrakeCount() const { return harshBrakeCount; }
    uint32_t getHarshAccelCount() const { return harshAccelCount; }
    uint32_t getHarshTurnCount()  const { return harshTurnCount; }

    float getMaxG() const { return maxG; }
    float getEcoScore() const { return ecoScore; }
    uint32_t getTripSeconds() const;

    /**
     * @brief Consulta y limpia la bandera de nuevo evento brusco registrado.
     * Útil para detonar alertas sonoras o visuales puntuales.
     */
    bool consumeNewHarshEvent();

private:
    EcoState currentState;
    uint32_t harshEventCount;
    uint32_t harshBrakeCount; // Frenadas violentas (-Ay)
    uint32_t harshAccelCount; // Aceleraciones agresivas (+Ay)
    uint32_t harshTurnCount;  // Curvas/volantazos bruscos (|Ax| > |Ay|)

    float maxG;
    float ecoScore;

    // Control de tiempo del viaje
    uint32_t tripStartTime;

    // Detección de eventos bruscos (ventana mínima y enfriamiento)
    bool isHarshCandidate;
    uint32_t harshCandidateStartTime;
    uint32_t lastHarshEventTime;
    bool newHarshEventFlag;

    // Recuperación de puntuación por manejo eficiente
    uint32_t lastEcoRecoveryTime;
};
