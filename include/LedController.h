#pragma once

#include "Config.h"
#define FASTLED_INTERNAL // Suprime mensajes y avisos de compilación de FastLED
#include <FastLED.h>

/**
 * @class LedController
 * @brief Controla la barra de 10 LEDs RGB integrados en la base del M5GO.
 * 
 * Funcionalidades:
 * - Comunicación mediante FastLED con chipsets SK6812 en pin 15 y orden GRB.
 * - Modo Semáforo dinámico:
 *     * ECO: Iluminación verde suave proporcional a la aceleración.
 *     * MODERATE: Ámbar / amarillo de advertencia.
 *     * HARSH: Rojo intenso pulsante para alerta perimétrica visual.
 * - Conmutación de brillo Día/Noche para no deslumbrar de noche en la cabina.
 * - Animación fluida de barrido rojo/blanco durante el splash screen de bienvenida.
 */
class LedController {
public:
    LedController();

    /**
     * @brief Inicializa FastLED y apaga los LEDs.
     */
    void begin();

    /**
     * @brief Ajusta el brillo maestro según el modo día o noche.
     * @param isNight true para brillo nocturno atenuado, false para brillo diurno.
     */
    void setBrightnessMode(bool isNight);
    void setPowerSaveMode(bool enabled);

    /**
     * @brief Actualiza el patrón de LEDs en función del estado de conducción y magnitud G.
     * @param state Estado actual (ECO, MODERATE, HARSH).
     * @param currentG Magnitud horizontal de aceleración en Gs.
     * @param gThreshold Umbral límite fijado por la perilla.
     */
    void update(EcoState state, float currentG, float gThreshold);

    /**
     * @brief Dibuja un cuadro de la animación de barrido rojo/blanco para el arranque.
     * @param progress Valor normalizado de 0.0 a 1.0 que indica el avance del arranque.
     */
    void renderBootSweep(float progress);

    /**
     * @brief Apaga todos los LEDs.
     */
    void clear();

private:
    CRGB leds[NUM_LEDS];
    bool nightModeActive;
    uint32_t lastPulseTime;
    bool pulsePhase;
    bool powerSaveMode;
};
