#include "LedController.h"
#include <math.h>

/**
 * @file LedController.cpp
 * @brief Implementación del controlador de iluminación perimétrica de la base M5GO.
 */

LedController::LedController()
    : nightModeActive(false),
      lastPulseTime(0),
      pulsePhase(false),
      powerSaveMode(false) {
    for (int i = 0; i < NUM_LEDS; i++) {
        leds[i] = CRGB::Black;
    }
}

void LedController::begin() {
    // Configuración de la tira SK6812 en pin 15 con orden de color GRB
    FastLED.addLeds<SK6812, PIN_LED_DATA, GRB>(leds, NUM_LEDS);
    setBrightnessMode(false); // Iniciar por defecto en modo Día
    clear();
}

void LedController::setBrightnessMode(bool isNight) {
    nightModeActive = isNight;
    uint8_t brightness = isNight ? LED_BRIGHTNESS_NIGHT : LED_BRIGHTNESS_DAY;
    FastLED.setBrightness(powerSaveMode ? 0 : brightness);
    FastLED.show();
}

void LedController::setPowerSaveMode(bool enabled) {
    powerSaveMode = enabled;
    setBrightnessMode(nightModeActive);
    if (powerSaveMode) {
        clear();
    }
}

void LedController::clear() {
    for (int i = 0; i < NUM_LEDS; i++) {
        leds[i] = CRGB::Black;
    }
    FastLED.show();
}

void LedController::renderBootSweep(float progress) {
    if (powerSaveMode) {
        return;
    }

    // Animación de barrido oscilante (ping-pong) estilizada en colores Toyota (Rojo y Blanco)
    // Se recorre la tira adelante y atrás 3 veces durante la pantalla de arranque
    float wave = (sinf(progress * 3.0f * 2.0f * (float)M_PI - (float)M_PI_2) + 1.0f) * 0.5f;
    float centerPos = wave * (NUM_LEDS - 1);

    for (int i = 0; i < NUM_LEDS; i++) {
        float dist = fabsf((float)i - centerPos);

        if (dist < 0.8f) {
            // Núcleo del destello: Blanco puro de alto brillo
            leds[i] = CRGB::White;
        } else if (dist < 2.0f) {
            // Estela inmediata: Rojo Toyota intenso
            leds[i] = CRGB(220, 15, 25);
        } else if (dist < 3.2f) {
            // Desvanecimiento: Rojo profundo tenue
            leds[i] = CRGB(60, 2, 5);
        } else {
            // Fondo apagado
            leds[i] = CRGB::Black;
        }
    }
    FastLED.show();
}

void LedController::update(EcoState state, float currentG, float gThreshold) {
    if (powerSaveMode) {
        return;
    }

    uint32_t now = millis();

    switch (state) {
        case STATE_ECO: {
            // Modo ECO: Verde dinámico proporcional al esfuerzo dinámico
            // Los LEDs se distribuyen simétricamente (5 a la izquierda: 0..4, 5 a la derecha: 5..9)
            float ecoMaxG = gThreshold * MODERATE_RATIO;
            float ratio = (ecoMaxG > 0.001f) ? (currentG / ecoMaxG) : 0.0f;
            ratio = constrain(ratio, 0.0f, 1.0f);

            int litPerSide = 1 + (int)(ratio * 4.0f); // Entre 1 y 5 LEDs encendidos por lado

            for (int i = 0; i < 5; i++) {
                CRGB col = (i < litPerSide) ? CRGB(0, 210, 35) : CRGB(0, 18, 4);
                leds[i] = col;       // Lado izquierdo (0 a 4)
                leds[9 - i] = col;   // Lado derecho espejo (9 hacia 5)
            }
            break;
        }

        case STATE_MODERATE: {
            // Modo MODERADO: Ámbar / Amarillo de precaución
            // Avisa visualmente al conductor que se aproxima al límite fijado
            CRGB yellowColor = CRGB(255, 175, 0);
            for (int i = 0; i < NUM_LEDS; i++) {
                leds[i] = yellowColor;
            }
            break;
        }

        case STATE_HARSH: {
            // Modo HARSH: Alerta perimétrica con destello estroboscópico en Rojo
            // Destello rápido cada 100 ms para captar atención por visión periférica
            if (now - lastPulseTime >= 100) {
                lastPulseTime = now;
                pulsePhase = !pulsePhase;
            }

            CRGB redHarsh = pulsePhase ? CRGB(255, 0, 0) : CRGB(70, 0, 0);
            for (int i = 0; i < NUM_LEDS; i++) {
                leds[i] = redHarsh;
            }
            break;
        }
    }

    FastLED.show();
}
