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
 * - Preferences (NVS) para persistencia de ajustes (Día/Noche y Sonido).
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

// ============================================================================
// CONFIGURACIÓN INICIAL (SETUP)
// ============================================================================
void setup() {
    // 1. Inicialización de la plataforma unificada M5Stack (pantalla, speaker, IMU)
    auto cfg = M5.config();
    M5.begin(cfg);
    M5.Speaker.begin();

    // Configurar tiempo para las acciones de pulsación larga (2 segundos)
    M5.BtnA.setHoldThresh(HOLD_RESET_TRIP_MS);
    M5.BtnC.setHoldThresh(HOLD_RESET_TRIP_MS);

    // 2. Inicialización de los subsistemas del proyecto
    leds.begin();
    ui.begin();
    leds.setBrightnessMode(ui.isNightMode()); // Sincronizar brillo de LEDs con NVS
    sensors.begin();
    tracker.begin();

    // 3. Presentar Splash Screen oficial Toyota durante 2.5 segundos con animación LED
    ui.showSplashScreen(leds);

    // 4. Auto-cero inicial del acelerómetro (establece el reposo en el tablero del vehículo)
    sensors.calibrateZero();

    // Confirmación sonora de arranque si el sonido está habilitado
    if (ui.isSoundEnabled()) {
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

    // [BtnA]:
    // - En pantallas normales (Radar / Resumen): Calibración de cero (Tara) + pitido.
    // - En pantalla de Ajustes: Alterna el sonido de alerta ON/OFF.
    if (M5.BtnA.wasHold()) {
        ui.toggleSound();
        if (ui.isSoundEnabled()) {
            M5.Speaker.tone(BEEP_FREQ_CONFIRM_HZ, BEEP_DURATION_SHORT_MS);
        }
    } else if (M5.BtnA.wasClicked()) {
        if (ui.getCurrentScreen() == SCREEN_SETTINGS) {
            ui.toggleSound();
            if (ui.isSoundEnabled()) {
                M5.Speaker.tone(BEEP_FREQ_CONFIRM_HZ, BEEP_DURATION_SHORT_MS);
            }
        } else {
            sensors.calibrateZero();
            if (ui.isSoundEnabled()) {
                M5.Speaker.tone(BEEP_FREQ_CONFIRM_HZ, BEEP_DURATION_SHORT_MS);
            }
        }
    }

    // [BtnB]:
    // Cambia secuencialmente de pantalla: Radar -> Resumen -> Ajustes -> Radar
    if (M5.BtnB.wasClicked()) {
        ui.nextScreen();
        if (ui.isSoundEnabled()) {
            M5.Speaker.tone(BEEP_FREQ_CLICK_HZ, BEEP_DURATION_CLICK_MS);
        }
    }

    // [BtnC]:
    // - Mantener presionado por 2 segundos: Reinicia estadísticas del viaje (resetTrip()).
    // - Clic corto: Alterna el Modo de Brillo Día / Noche (pantalla y LEDs).
    if (M5.BtnC.wasHold()) {
        tracker.resetTrip();
        if (ui.isSoundEnabled()) {
            M5.Speaker.tone(BEEP_FREQ_RESET_HZ, BEEP_DURATION_RESET_MS);
        }
    } else if (M5.BtnC.wasClicked()) {
        ui.toggleNightMode();
        leds.setBrightnessMode(ui.isNightMode());
        if (ui.isSoundEnabled()) {
            M5.Speaker.tone(BEEP_FREQ_CLICK_HZ, BEEP_DURATION_CLICK_MS);
        }
    }

    // ------------------------------------------------------------------------
    // ADQUISICIÓN Y EVALUACIÓN DINÁMICA (CON DESGLOSE VECTORIAL)
    // ------------------------------------------------------------------------
    sensors.update();
    tracker.update(sensors.getCurrentG(), sensors.getGThreshold(), sensors.getAx(), sensors.getAy());

    // Alerta sonora inmediata ante nuevo evento brusco registrado (si el sonido está activo)
    if (tracker.consumeNewHarshEvent() && ui.isSoundEnabled()) {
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
