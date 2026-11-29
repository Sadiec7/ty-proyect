#pragma once

#include "Config.h"
#include "ToyotaLogo.h"
#include "SensorsManager.h"
#include "EcoTracker.h"
#include "LedController.h"
#include <M5Unified.h>
#include <Preferences.h>

/**
 * @struct TrailPoint
 * @brief Almacena coordenadas de la estela de inercia para el Radar G.
 */
struct TrailPoint {
    int16_t x;
    int16_t y;
    bool valid;
};

/**
 * @class UIManager
 * @brief Gestiona la interfaz gráfica inspirada en el cuadro de instrumentos "Optitron" del Toyota Corolla 2016.
 * 
 * Implementa renderizado de alto rendimiento mediante M5Canvas (doble búfer sin parpadeo):
 * - Splash Screen (2.5 s): Emblema oficial Toyota generado a partir de su SVG vectorial,
 *   tipografía Corolla 2016 y barra de carga coordinada con los LEDs.
 * - Pantalla 1 (Radar G Optitron): Esfera de instrumentos con bisel Ice Blue, marcas radiales,
 *   estela inercial de los últimos 6 puntos de trayectoria con desvanecimiento, vector dinámico,
 *   velocímetro digital G y badge oficial ECO.
 * - Pantalla 2 (Drive Information / MID): Resumen con tiempo de viaje, Eco-Score, pico Max G,
 *   desglose direccional inteligente de eventos (Frenadas, Aceleraciones y Curvas) y telemetría ENV-III.
 * - Pantalla 3 (Ajustes): Sonido, brillo Día/Noche, ahorro, sensibilidad y apagado.
 * - Avisos ambientales al arranque y cada 25 minutos, con consejos variables del ENV-III.
 * - Cabecera Multi-Estado: Título, hora (RTC), estado de sonido, brillo y nivel gráfico de batería con icono.
 * - Persistencia NVS con Preferences.h para recordar brillo, sonido y ahorro de energía.
 */
class UIManager {
public:
    UIManager();

    /**
     * @brief Inicializa el sprite de pantalla y recupera preferencias desde NVS.
     */
    void begin();

    /**
     * @brief Presenta la pantalla de arranque durante 2.5 segundos junto con los LEDs.
     * @param leds Referencia al controlador de LEDs para sincronizar la animación.
     */
    void showSplashScreen(LedController& leds);

    /**
     * @brief Dibuja y refresca la pantalla activa a ~25 FPS.
     * @param sensors Referencia a datos de sensores.
     * @param tracker Referencia a métricas de viaje.
     */
    void update(const SensorsManager& sensors, const EcoTracker& tracker);

    /**
     * @brief Avanza a la siguiente pantalla (Radar -> Resumen -> Ajustes -> Radar).
     */
    void nextScreen();

    // ========================================================================
    // GETTERS Y SETTERS DE PREFERENCIAS Y ESTADO
    // ========================================================================

    AppScreen getCurrentScreen() const { return currentScreen; }
    void setScreen(AppScreen screen) { currentScreen = screen; }

    bool isNightMode() const { return nightMode; }
    void setNightMode(bool night);
    void toggleNightMode();

    bool isSoundEnabled() const { return soundEnabled; }
    void setSoundEnabled(bool sound);
    void toggleSound();
    bool isSoundActive() const { return soundEnabled && !powerSaveMode; }

    bool isPowerSaveMode() const { return powerSaveMode; }
    void setPowerSaveMode(bool enabled);
    void togglePowerSaveMode();

    void showClimateMessage(const SensorsManager& sensors);
    void showPowerOffScreen();

private:
    // Métodos de renderizado específicos por pantalla
    void renderHeader(const char* title);
    void renderFooter(const char* btnA, const char* btnB, const char* btnC);
    void renderRadarScreen(const SensorsManager& sensors, const EcoTracker& tracker);
    void renderTripSummaryScreen(const SensorsManager& sensors, const EcoTracker& tracker);
    void renderSettingsScreen(const SensorsManager& sensors, const EcoTracker& tracker);
    void renderClimateMessage();

    // Dibujo de diales y ornamentos estilo Corolla 2016
    void drawOptitronDialTicks(int cx, int cy, int rInner, int rOuter, uint16_t color);
    void drawBatteryIcon(int x, int y, int level, bool isCharging);
    void drawToyotaLogoSmall(int x, int y, int width, int height, uint16_t color);

    M5Canvas canvas;
    AppScreen currentScreen;
    Preferences prefs;

    bool nightMode;
    bool soundEnabled;
    uint32_t lastFrameTime;

    // Búfer circular para estela de inercia en Radar G (últimos 6 puntos)
    static constexpr uint8_t TRAIL_LENGTH = 6;
    TrailPoint trail[TRAIL_LENGTH];
    uint8_t trailHead;
    bool canvasReady;
    bool powerSaveMode;
    bool climateMessageActive;
    bool climateDataAvailable;
    uint32_t climateMessageExpires;
    float climateTemperature;
    float climateHumidity;
    float climateAltitude;
    const char* climateAdviceLine1;
    const char* climateAdviceLine2;
    const char* climateAdviceLine3;
    uint8_t lastAdviceCategory;
    uint8_t lastAdviceIndex;
};
