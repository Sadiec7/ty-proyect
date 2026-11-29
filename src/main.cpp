/**
 * @file main.cpp
 * @brief Proyecto Corolla Eco-Coach para M5Stack M5GO V2.7 (ESP32).
 * 
 * Sistema de telemetría y entrenamiento de conducción eficiente (Eco-Driving)
 * para Toyota Corolla, utilizando:
 * - M5Unified para pantalla, botones, bocina e IMU.
 * - FastLED para los 10 LEDs RGB integrados en la base M5GO (SK6812 en pin 15).
 * - M5UnitENV para Unit ENV-III en Port A (I2C: SDA=21, SCL=22).
 * - Entrada analógica para Unit Angle (Port B, GPIO 36) para regular sensibilidad G.
 * - Preferences (NVS) para persistencia de ajustes (Día/Noche, Sonido y Ahorro).
 */

#include <Arduino.h>
#include <M5Unified.h>

#include "Config.h"
#include "SensorsManager.h"
#include "EcoTracker.h"
#include "LedController.h"
#include "UIManager.h"

// ============================================================================
// INSTANCIAS DE MÓDULOS DEL SISTEMA
// ============================================================================
SensorsManager sensors;
EcoTracker    tracker;
LedController  leds;
UIManager      ui;
uint32_t lastClimateAnnouncementTime = 0;

// ============================================================================
// CONFIGURACIÓN INICIAL (SETUP)
// ============================================================================
void setup() {
    // 1. Inicialización de la plataforma unificada M5Stack (pantalla, speaker, IMU)
    auto cfg = M5.config();
    M5.begin(cfg);
    M5.Speaker.begin();

    // Configurar tiempos para las acciones de pulsación larga.
    M5.BtnA.setHoldThresh(HOLD_RESET_TRIP_MS);
    M5.BtnC.setHoldThresh(HOLD_RESET_TRIP_MS);
    M5.BtnB.setHoldThresh(HOLD_POWER_OFF_MS);

    // 2. Inicialización de los subsistemas del proyecto
    leds.begin();
    ui.begin();
    leds.setBrightnessMode(ui.isNightMode()); // Sincronizar brillo de LEDs con NVS
    leds.setPowerSaveMode(ui.isPowerSaveMode());
    sensors.begin();
    tracker.begin();

    // 3. Presentar Splash Screen oficial Toyota durante 2.5 segundos con animación LED
    ui.showSplashScreen(leds);

    // 4. Auto-cero inicial del acelerómetro (establece el reposo en el tablero del vehículo)
    sensors.calibrateZero();
    sensors.update();
    ui.showClimateMessage(sensors);
    lastClimateAnnouncementTime = millis();

    // Confirmación sonora de arranque si el sonido está habilitado
    if (ui.isSoundActive()) {
        M5.Speaker.tone(BEEP_FREQ_CONFIRM_HZ, BEEP_DURATION_SHORT_MS);
    }
}

// ============================================================================
// BUCLE PRINCIPAL (LOOP)
// ============================================================================
void loop() {
    // 1. Actualizar el estado de la botonera en M5Unified
    M5.update();

    // ------------------------------------------------------------------------
    // CONTROL DE ENTRADAS DEL CONDUCTOR (BOTONES A, B, C)
    // ------------------------------------------------------------------------

    // [BtnA]: mantener 2s alterna ahorro; un toque calibra o alterna sonido en Ajustes.
    if (M5.BtnA.wasHold()) {
        ui.togglePowerSaveMode();
        leds.setPowerSaveMode(ui.isPowerSaveMode());
        if (ui.isSoundActive()) {
            M5.Speaker.tone(BEEP_FREQ_CONFIRM_HZ, BEEP_DURATION_SHORT_MS);
        }
    } else if (M5.BtnA.wasClicked()) {
        if (ui.getCurrentScreen() == SCREEN_SETTINGS) {
            ui.toggleSound();
            if (ui.isSoundActive()) {
                M5.Speaker.tone(BEEP_FREQ_CONFIRM_HZ, BEEP_DURATION_SHORT_MS);
            }
        } else {
            sensors.calibrateZero();
            if (ui.isSoundActive()) {
                M5.Speaker.tone(BEEP_FREQ_CONFIRM_HZ, BEEP_DURATION_SHORT_MS);
            }
        }
    }

    // [BtnB]:
    // Mantener 3s en Ajustes apaga la placa; un toque cambia de pantalla.
    if (M5.BtnB.wasHold() && ui.getCurrentScreen() == SCREEN_SETTINGS) {
        ui.showPowerOffScreen();
        M5.Speaker.stop();
        leds.clear();
        delay(700);
        M5.Power.powerOff();
        while (true) {
            delay(1000);
        }
    } else if (M5.BtnB.wasClicked()) {
        ui.nextScreen();
        if (ui.isSoundActive()) {
            M5.Speaker.tone(BEEP_FREQ_CLICK_HZ, BEEP_DURATION_CLICK_MS);
        }
    }

    // [BtnC]:
    // - Mantener presionado por 2 segundos: Reinicia estadísticas del viaje (resetTrip()).
    // - Clic corto: Alterna el Modo de Brillo Día / Noche (pantalla y LEDs).
    if (M5.BtnC.wasHold()) {
        tracker.resetTrip();
        if (ui.isSoundActive()) {
            M5.Speaker.tone(BEEP_FREQ_RESET_HZ, BEEP_DURATION_RESET_MS);
        }
    } else if (M5.BtnC.wasClicked()) {
        ui.toggleNightMode();
        leds.setBrightnessMode(ui.isNightMode());
        if (ui.isSoundActive()) {
            M5.Speaker.tone(BEEP_FREQ_CLICK_HZ, BEEP_DURATION_CLICK_MS);
        }
    }

    // ------------------------------------------------------------------------
    // ADQUISICIÓN Y EVALUACIÓN DINÁMICA (CON DESGLOSE VECTORIAL)
    // ------------------------------------------------------------------------
    sensors.update();
    tracker.update(sensors.getCurrentG(), sensors.getGThreshold(), sensors.getAx(), sensors.getAy());
    uint32_t now = millis();
    if (now - lastClimateAnnouncementTime >= CLIMATE_MESSAGE_INTERVAL_MS) {
        ui.showClimateMessage(sensors);
        lastClimateAnnouncementTime = now;
    }

    // Alerta sonora inmediata ante nuevo evento brusco registrado (si el sonido está activo)
    if (tracker.consumeNewHarshEvent() && ui.isSoundActive()) {
        M5.Speaker.tone(BEEP_FREQ_HARSH_HZ, BEEP_DURATION_HARSH_MS);
    }

    // ------------------------------------------------------------------------
    // SALIDAS VISUALES: LEDS PERIMÉTRICOS Y PANTALLA TFT
    // ------------------------------------------------------------------------
    leds.update(tracker.getState(), sensors.getCurrentG(), sensors.getGThreshold());
    ui.update(sensors, tracker);

    // Ceder brevemente tiempo de CPU al planificador FreeRTOS
    delay(2);
}
