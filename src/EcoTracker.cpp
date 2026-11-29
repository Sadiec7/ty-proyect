#include "EcoTracker.h"
#include <Arduino.h>
#include <math.h>

/**
 * @file EcoTracker.cpp
 * @brief Implementación del calculador de eficiencia y eventos dinámicos con desglose direccional.
 */

EcoTracker::EcoTracker()
    : currentState(STATE_ECO),
      harshEventCount(0),
      harshBrakeCount(0),
      harshAccelCount(0),
      harshTurnCount(0),
      maxG(0.0f),
      ecoScore(SCORE_INITIAL),
      tripStartTime(0),
      isHarshCandidate(false),
      harshCandidateStartTime(0),
      lastHarshEventTime(0),
      newHarshEventFlag(false),
      lastEcoRecoveryTime(0) {}

void EcoTracker::begin() {
    resetTrip();
}

void EcoTracker::resetTrip() {
    tripStartTime = millis();
    harshEventCount = 0;
    harshBrakeCount = 0;
    harshAccelCount = 0;
    harshTurnCount = 0;
    maxG = 0.0f;
    ecoScore = SCORE_INITIAL;
    currentState = STATE_ECO;
    isHarshCandidate = false;
    harshCandidateStartTime = 0;
    lastHarshEventTime = 0;
    newHarshEventFlag = false;
    lastEcoRecoveryTime = millis();
}

void EcoTracker::update(float currentG, float gThreshold, float ax, float ay) {
    uint32_t now = millis();

    // Actualización de aceleración máxima registrada en el viaje
    if (currentG > maxG) {
        maxG = currentG;
    }

    // ------------------------------------------------------------------------
    // CLASIFICACIÓN DE ESTADO DINÁMICO
    // ------------------------------------------------------------------------
    float moderateBoundary = gThreshold * MODERATE_RATIO;

    if (currentG < moderateBoundary) {
        currentState = STATE_ECO;
    } else if (currentG < gThreshold) {
        currentState = STATE_MODERATE;
    } else {
        currentState = STATE_HARSH;
    }

    // ------------------------------------------------------------------------
    // DETECCIÓN DE EVENTOS BRUSCOS (HARSH EVENTS) Y DESGLOSE DIRECCIONAL
    // Criterio: Superar gThreshold durante al menos MIN_HARSH_EVENT_MS (200 ms)
    // respetando un COOLDOWN_HARSH_EVENT_MS (3000 ms) desde el último evento.
    // ------------------------------------------------------------------------
    if (currentG >= gThreshold) {
        if (!isHarshCandidate) {
            // Inicia la ventana de validación continua
            isHarshCandidate = true;
            harshCandidateStartTime = now;
        } else {
            // Monitoreo continuo; verificar si se alcanzaron los 200 ms
            if ((now - harshCandidateStartTime) >= MIN_HARSH_EVENT_MS) {
                // Verificar si ha expirado el periodo de enfriamiento (cooldown de 3s)
                if ((now - lastHarshEventTime) >= COOLDOWN_HARSH_EVENT_MS) {
                    harshEventCount++;
                    lastHarshEventTime = now;
                    newHarshEventFlag = true;

                    // Desglose Direccional Inteligente:
                    // Si la aceleración lateral |ax| predomina sobre |ay|, es curva/volantazo brusco.
                    // Si predomina la longitudinal |ay|:
                    // ay < 0 indica desaceleración brusca (frenada violenta).
                    // ay > 0 indica aceleración longitudinal agresiva.
                    if (fabsf(ax) > fabsf(ay)) {
                        harshTurnCount++;
                    } else {
                        if (ay < 0.0f) {
                            harshBrakeCount++;
                        } else {
                            harshAccelCount++;
                        }
                    }

                    // Deducir puntos del Eco-Score
                    ecoScore -= SCORE_HARSH_PENALTY;
                    if (ecoScore < 0.0f) {
                        ecoScore = 0.0f;
                    }
                }
                // Reiniciar candidato para exigir un nuevo ciclo si la aceleración baja y sube
                isHarshCandidate = false;
            }
        }
    } else {
        // La aceleración cayó por debajo del límite antes de cumplir los 200 ms
        isHarshCandidate = false;
    }

    // ------------------------------------------------------------------------
    // RECUPERACIÓN PROGRESIVA DE ECO-SCORE
    // Manejo eficiente sostenido en rango ECO devuelve gradualmente puntos
    // ------------------------------------------------------------------------
    if (currentState == STATE_ECO) {
        if ((now - lastEcoRecoveryTime) >= SCORE_RECOVERY_INTERVAL) {
            if (ecoScore < SCORE_INITIAL) {
                ecoScore += SCORE_RECOVERY_POINTS;
                if (ecoScore > SCORE_INITIAL) {
                    ecoScore = SCORE_INITIAL;
                }
            }
            lastEcoRecoveryTime = now;
        }
    } else {
        // Si no estamos en ECO, se reinicia el temporizador de recuperación
        lastEcoRecoveryTime = now;
    }
}

uint32_t EcoTracker::getTripSeconds() const {
    if (tripStartTime == 0) return 0;
    return (millis() - tripStartTime) / 1000UL;
}

bool EcoTracker::consumeNewHarshEvent() {
    if (newHarshEventFlag) {
        newHarshEventFlag = false;
        return true;
    }
    return false;
}
