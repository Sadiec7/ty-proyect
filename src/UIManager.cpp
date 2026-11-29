#include "UIManager.h"
#include <stdio.h>
#include <math.h>

/**
 * @file UIManager.cpp
 * @brief Implementación de la interfaz gráfica inspirada en el Toyota Corolla 2016.
 * Incluye estela inercial de radar, estado de batería, reloj RTC y desglose direccional.
 */

UIManager::UIManager()
    : canvas(&M5.Display),
      currentScreen(SCREEN_RADAR),
      nightMode(false),
      soundEnabled(true),
      lastFrameTime(0),
      trailHead(0),
      canvasReady(false) {
    for (int i = 0; i < TRAIL_LENGTH; i++) {
        trail[i] = { 0, 0, false };
    }
}

void UIManager::begin() {
    // Inicializar NVS y recuperar preferencias del usuario
    prefs.begin(NVS_NAMESPACE, false);
    nightMode = prefs.getBool(KEY_NIGHT_MODE, false);
    soundEnabled = prefs.getBool(KEY_SOUND_ACTIVE, true);

    // Ajustar brillo inicial de pantalla según preferencia guardada
    M5.Display.setBrightness(nightMode ? SCREEN_BRIGHTNESS_NIGHT : SCREEN_BRIGHTNESS_DAY);

    // Use internal RAM first because some M5Stack Go revisions have no PSRAM.
    canvas.setPsram(false);
    canvas.setColorDepth(16);
    canvasReady = canvas.createSprite(SCREEN_WIDTH, SCREEN_HEIGHT) != nullptr;
    if (!canvasReady) {
        canvas.setColorDepth(8);
        canvasReady = canvas.createSprite(SCREEN_WIDTH, SCREEN_HEIGHT) != nullptr;
    }

    if (!canvasReady) {
        M5.Display.fillScreen(COLOR_BLACK);
        M5.Display.setTextDatum(middle_center);
        M5.Display.setTextColor(COLOR_TOYOTA_RED, COLOR_BLACK);
        M5.Display.drawString("DISPLAY BUFFER ERROR", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
        return;
    }

    canvas.setTextWrap(false);

    // Inicializar estela de inercia
    for (int i = 0; i < TRAIL_LENGTH; i++) {
        trail[i] = { 0, 0, false };
    }
    trailHead = 0;
}

void UIManager::setNightMode(bool night) {
    nightMode = night;
    prefs.putBool(KEY_NIGHT_MODE, nightMode);
    M5.Display.setBrightness(nightMode ? SCREEN_BRIGHTNESS_NIGHT : SCREEN_BRIGHTNESS_DAY);
}

void UIManager::toggleNightMode() {
    setNightMode(!nightMode);
}

void UIManager::setSoundEnabled(bool sound) {
    soundEnabled = sound;
    prefs.putBool(KEY_SOUND_ACTIVE, soundEnabled);
}

void UIManager::toggleSound() {
    setSoundEnabled(!soundEnabled);
}

void UIManager::nextScreen() {
    int next = (int)currentScreen + 1;
    if (next >= SCREEN_COUNT) {
        next = 0;
    }
    currentScreen = (AppScreen)next;
}

void UIManager::drawOptitronDialTicks(int cx, int cy, int rInner, int rOuter, uint16_t color) {
    // Dibuja 12 marcas radiales principales simulando los relojes Optitron del Corolla 2016
    for (int deg = 0; deg < 360; deg += 30) {
        float rad = deg * (float)M_PI / 180.0f;
        int x1 = cx + (int)(rInner * cosf(rad));
        int y1 = cy + (int)(rInner * sinf(rad));
        int x2 = cx + (int)(rOuter * cosf(rad));
        int y2 = cy + (int)(rOuter * sinf(rad));
        canvas.drawLine(x1, y1, x2, y2, color);
    }
}

void UIManager::drawBatteryIcon(int x, int y, int level, bool isCharging) {
    // Contorno del cuerpo de la batería (15x8 px)
    canvas.drawRect(x, y, 15, 8, COLOR_WHITE);
    // Terminal positivo (+) de la batería
    canvas.drawFastVLine(x + 15, y + 2, 4, COLOR_WHITE);

    // Nivel interior de carga (0 a 100% mapeado a 11 px)
    int fillW = constrain((int)((level / 100.0f) * 11.0f), 0, 11);
    uint16_t bCol = (level > 40) ? COLOR_COROLLA_ECO_GREEN :
                    (level > 20) ? COLOR_COROLLA_AMBER : COLOR_TOYOTA_RED;

    if (fillW > 0) {
        canvas.fillRect(x + 2, y + 2, fillW, 4, bCol);
    }

    // Indicador visual de carga conectada
    if (isCharging) {
        canvas.drawPixel(x + 7, y - 1, COLOR_COROLLA_ICE_BLUE);
        canvas.drawFastVLine(x + 7, y + 2, 4, COLOR_WHITE);
    }
}

void UIManager::showSplashScreen(LedController& leds) {
    if (!canvasReady) {
        return;
    }

    uint32_t startTime = millis();

    while ((millis() - startTime) < SPLASH_DURATION_MS) {
        float progress = (float)(millis() - startTime) / (float)SPLASH_DURATION_MS;

        // Actualizar animación de barrido de LEDs en rojo y blanco Toyota
        leds.renderBootSweep(progress);

        // Fondo negro profundo
        canvas.fillScreen(COLOR_BLACK);

        // 1. Emblema oficial Toyota vectorial (SVG rasterizado en Flash PROGMEM)
        int logoX = (SCREEN_WIDTH - TOYOTA_LOGO_WIDTH) / 2; // 96
        int logoY = 18;

        // Sombra de relieve en azul medianoche
        canvas.drawBitmap(logoX + 1, logoY + 1, toyota_logo_bitmap, TOYOTA_LOGO_WIDTH, TOYOTA_LOGO_HEIGHT, COLOR_COROLLA_BORDER);
        // Emblema principal en Rojo Toyota Oficial
        canvas.drawBitmap(logoX, logoY, toyota_logo_bitmap, TOYOTA_LOGO_WIDTH, TOYOTA_LOGO_HEIGHT, COLOR_TOYOTA_RED);

        // 2. Tipografía oficial Toyota y Corolla 2016
        canvas.setTextDatum(middle_center);
        canvas.setTextColor(COLOR_WHITE, COLOR_BLACK);
        canvas.setTextSize(3);
        canvas.drawString("TOYOTA", 160, 124);

        canvas.setTextSize(2);
        canvas.setTextColor(COLOR_WHITE, COLOR_BLACK);
        canvas.drawString("COROLLA 2016", 160, 152);

        canvas.setTextSize(1);
        canvas.setTextColor(COLOR_COROLLA_ICE_BLUE, COLOR_BLACK);
        canvas.drawString("OPTITRON ECO-COACH TELEMETRY", 160, 176);

        canvas.setTextColor(COLOR_COROLLA_MUTED, COLOR_BLACK);
        canvas.drawString("INICIANDO SISTEMAS...", 160, 195);

        // 3. Barra de carga estilo medidor digital Optitron (Ice Blue)
        int barW = 200;
        int barH = 5;
        int barX = (SCREEN_WIDTH - barW) / 2;
        int barY = 212;
        canvas.drawRect(barX, barY, barW, barH, COLOR_COROLLA_BORDER);
        int fillW = (int)((barW - 2) * progress);
        if (fillW > 0) {
            canvas.fillRect(barX + 1, barY + 1, fillW, barH - 2, COLOR_COROLLA_ICE_BLUE);
        }

        canvas.pushSprite(0, 0);
        delay(20);
    }

    leds.clear();
}

void UIManager::renderHeader(const char* title) {
    // Barra superior estilo pantalla MID del Corolla 2016 (0 a 22 px de alto)
    canvas.fillRect(0, 0, SCREEN_WIDTH, 22, COLOR_COROLLA_CARD);
    canvas.drawFastHLine(0, 22, SCREEN_WIDTH, COLOR_COROLLA_ICE_BLUE);

    // [Izquierda]: Título y submódulo (X: 8 a 138)
    canvas.setTextDatum(middle_left);
    canvas.setTextColor(COLOR_COROLLA_ICE_BLUE, COLOR_COROLLA_CARD);
    canvas.setTextSize(1);
    canvas.drawString("COROLLA", 8, 11);

    canvas.setTextColor(COLOR_WHITE, COLOR_COROLLA_CARD);
    canvas.drawString("//", 58, 11);
    canvas.drawString(title, 72, 11);

    // [Centro]: Reloj horario digital del auto (RTC) (X: 145 a 175)
    auto rtcTime = M5.Rtc.getTime();
    char timeBuf[10];
    snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", rtcTime.hours, rtcTime.minutes);
    canvas.setTextDatum(middle_center);
    canvas.setTextColor(COLOR_WHITE, COLOR_COROLLA_CARD);
    canvas.drawString(timeBuf, 160, 11);

    // [Derecha]: Indicadores de estado y Nivel de Batería con Icono (X: 185 a 312)
    canvas.setTextDatum(middle_right);
    char statusBuf[24];
    snprintf(statusBuf, sizeof(statusBuf), "%s %s",
             soundEnabled ? "SND" : "SIL",
             nightMode ? "NOC" : "DIA");
    canvas.setTextColor(COLOR_COROLLA_ICE_BLUE, COLOR_COROLLA_CARD);
    canvas.drawString(statusBuf, 248, 11);

    // Lectura de batería real de M5Unified
    int battLevel = M5.Power.getBatteryLevel();
    if (battLevel < 0) battLevel = 0;
    if (battLevel > 100) battLevel = 100;
    bool isCharging = M5.Power.isCharging();

    char battText[8];
    snprintf(battText, sizeof(battText), "%d%%", battLevel);
    canvas.setTextColor(COLOR_COROLLA_MUTED, COLOR_COROLLA_CARD);
    canvas.drawString(battText, 292, 11);

    // Icono gráfico de batería en X=296, Y=7
    drawBatteryIcon(296, 7, battLevel, isCharging);
}

void UIManager::renderFooter(const char* btnA, const char* btnB, const char* btnC) {
    // Barra inferior con leyendas de botones tipo consola Toyota (222 a 240 px)
    int footerY = 222;
    canvas.fillRect(0, footerY, SCREEN_WIDTH, 18, COLOR_COROLLA_CARD);
    canvas.drawFastHLine(0, footerY, SCREEN_WIDTH, COLOR_COROLLA_BORDER);

    canvas.setTextDatum(middle_center);
    canvas.setTextSize(1);

    // Botón A (Izquierda)
    canvas.setTextColor(COLOR_COROLLA_ICE_BLUE, COLOR_COROLLA_CARD);
    canvas.drawString("[A]", 24, footerY + 9);
    canvas.setTextColor(COLOR_WHITE, COLOR_COROLLA_CARD);
    canvas.drawString(btnA, 62, footerY + 9);

    // Botón B (Centro)
    canvas.setTextColor(COLOR_COROLLA_ICE_BLUE, COLOR_COROLLA_CARD);
    canvas.drawString("[B]", 130, footerY + 9);
    canvas.setTextColor(COLOR_WHITE, COLOR_COROLLA_CARD);
    canvas.drawString(btnB, 168, footerY + 9);

    // Botón C (Derecha)
    canvas.setTextColor(COLOR_COROLLA_ICE_BLUE, COLOR_COROLLA_CARD);
    canvas.drawString("[C]", 238, footerY + 9);
    canvas.setTextColor(COLOR_WHITE, COLOR_COROLLA_CARD);
    canvas.drawString(btnC, 278, footerY + 9);
}

void UIManager::update(const SensorsManager& sensors, const EcoTracker& tracker) {
    if (!canvasReady) {
        return;
    }

    uint32_t now = millis();
    // Limitar refresco a ~25 FPS (cada 40 ms) para optimizar ciclos y evitar sobregiro de CPU
    if ((now - lastFrameTime) < FRAME_DELAY_MS) {
        return;
    }
    lastFrameTime = now;

    canvas.fillScreen(COLOR_COROLLA_BG);

    switch (currentScreen) {
        case SCREEN_RADAR:
            renderRadarScreen(sensors, tracker);
            break;
        case SCREEN_TRIP_SUMMARY:
            renderTripSummaryScreen(sensors, tracker);
            break;
        case SCREEN_SETTINGS:
            renderSettingsScreen(sensors, tracker);
            break;
        default:
            renderRadarScreen(sensors, tracker);
            break;
    }

    // Transferir sprite sin parpadeo al panel TFT
    canvas.pushSprite(0, 0);
}

void UIManager::renderRadarScreen(const SensorsManager& sensors, const EcoTracker& tracker) {
    renderHeader("RADAR G");

    // ========================================================================
    // DIAL CIRCULAR OPTITRON (LADO IZQUIERDO)
    // ========================================================================
    int radarCenterX = 88;
    int radarCenterY = 114;
    int radarMaxR = 58; // Radio correspondiente a 0.60 Gs
    float scale = (float)radarMaxR / 0.60f; // Píxeles por cada G

    // Fondo del dial circular (azul muy oscuro)
    canvas.fillCircle(radarCenterX, radarCenterY, radarMaxR, COLOR_RADAR_BG);

    // Anillo exterior y marcas radiales estilo velocímetro Optitron del Corolla 2016
    canvas.drawCircle(radarCenterX, radarCenterY, radarMaxR, COLOR_COROLLA_ICE_BLUE);
    canvas.drawCircle(radarCenterX, radarCenterY, radarMaxR + 1, COLOR_COROLLA_BORDER);
    drawOptitronDialTicks(radarCenterX, radarCenterY, radarMaxR - 5, radarMaxR, COLOR_COROLLA_ICE_BLUE);

    // Círculos concéntricos de referencia: 0.20G y 0.40G
    canvas.drawCircle(radarCenterX, radarCenterY, (int)(0.20f * scale), COLOR_RADAR_RINGS);
    canvas.drawCircle(radarCenterX, radarCenterY, (int)(0.40f * scale), COLOR_RADAR_RINGS);

    // Anillo rojo que representa el umbral dinámico actual fijado por la perilla
    int limitRadius = (int)(sensors.getGThreshold() * scale);
    if (limitRadius > radarMaxR) limitRadius = radarMaxR;
    canvas.drawCircle(radarCenterX, radarCenterY, limitRadius, COLOR_TOYOTA_RED);

    // Ejes cartesianos cruzados con marcas centrales
    canvas.drawFastHLine(radarCenterX - radarMaxR + 6, radarCenterY, (radarMaxR - 6) * 2, COLOR_RADAR_AXIS);
    canvas.drawFastVLine(radarCenterX, radarCenterY - radarMaxR + 6, (radarMaxR - 6) * 2, COLOR_RADAR_AXIS);

    // Cálculo y proyección del vector móvil en tiempo real (Ax y Ay)
    float dotDx = sensors.getAx() * scale;
    float dotDy = -sensors.getAy() * scale; // Invertir eje Y para orientación vehicular natural

    // Limitar posición dentro del círculo de radar
    float dotDist = sqrtf(dotDx * dotDx + dotDy * dotDy);
    if (dotDist > (float)(radarMaxR - 5)) {
        float factor = (float)(radarMaxR - 5) / dotDist;
        dotDx *= factor;
        dotDy *= factor;
    }

    int dotX = radarCenterX + (int)dotDx;
    int dotY = radarCenterY + (int)dotDy;

    // Actualizar búfer circular de la estela de inercia (Trail / Heatmap)
    trail[trailHead] = { (int16_t)dotX, (int16_t)dotY, true };
    trailHead = (trailHead + 1) % TRAIL_LENGTH;

    // Dibujar los últimos 6 puntos de la estela con desvanecimiento gradual
    for (int i = 0; i < TRAIL_LENGTH; i++) {
        int idx = (trailHead + i) % TRAIL_LENGTH;
        if (trail[idx].valid) {
            // Radio de 1 a 3 px y tonalidad degradada hacia el pasado
            int trRadius = 1 + (i / 2);
            uint16_t trCol = (i < 2) ? COLOR_COROLLA_BORDER :
                             (i < 4) ? COLOR_COROLLA_CYAN_GLOW : COLOR_COROLLA_ICE_BLUE;
            canvas.fillCircle(trail[idx].x, trail[idx].y, trRadius, trCol);
        }
    }

    // Determinar color del punto activo según estado dinámico
    uint16_t dotColor = COLOR_COROLLA_ECO_GREEN;
    if (tracker.getState() == STATE_MODERATE) {
        dotColor = COLOR_COROLLA_AMBER;
    } else if (tracker.getState() == STATE_HARSH) {
        dotColor = COLOR_TOYOTA_RED;
    }

    // Dibujar punto móvil principal con halo exterior estilo Optitron
    canvas.drawCircle(dotX, dotY, 6, COLOR_WHITE);
    canvas.fillCircle(dotX, dotY, 4, dotColor);

    // ========================================================================
    // PANEL DIGITAL MID (LADO DERECHO)
    // ========================================================================
    int panelX = 166;
    int panelY = 28;
    int panelW = 146;
    int panelH = 150;

    canvas.fillRoundRect(panelX, panelY, panelW, panelH, 6, COLOR_COROLLA_CARD);
    canvas.drawRoundRect(panelX, panelY, panelW, panelH, 6, COLOR_COROLLA_BORDER);
    canvas.drawFastHLine(panelX + 8, panelY, panelW - 16, COLOR_COROLLA_ICE_BLUE);

    // Lectura digital grande de G actual
    canvas.setTextDatum(top_left);
    canvas.setTextColor(COLOR_COROLLA_MUTED, COLOR_COROLLA_CARD);
    canvas.setTextSize(1);
    canvas.drawString("FUERZA G (LAT/LON)", panelX + 10, panelY + 10);

    char valBuf[16];
    snprintf(valBuf, sizeof(valBuf), "%.2f", sensors.getCurrentG());
    canvas.setTextColor(COLOR_WHITE, COLOR_COROLLA_CARD);
    canvas.setTextSize(3);
    canvas.drawString(valBuf, panelX + 12, panelY + 26);

    canvas.setTextSize(1);
    canvas.setTextColor(COLOR_COROLLA_ICE_BLUE, COLOR_COROLLA_CARD);
    canvas.drawString("G", panelX + 104, panelY + 38);

    // Indicador oficial "ECO" del cuadro Corolla 2016
    int badgeY = panelY + 62;
    uint16_t badgeColor = COLOR_COROLLA_ECO_GREEN;
    const char* badgeText = "ECO DRIVE";

    if (tracker.getState() == STATE_MODERATE) {
        badgeColor = COLOR_COROLLA_AMBER;
        badgeText = "MODERADO";
    } else if (tracker.getState() == STATE_HARSH) {
        badgeColor = COLOR_TOYOTA_RED;
        badgeText = "!BRUSCO!";
    }

    canvas.fillRoundRect(panelX + 12, badgeY, panelW - 24, 20, 4, badgeColor);
    canvas.setTextDatum(middle_center);
    canvas.setTextColor(COLOR_BLACK, badgeColor);
    canvas.drawString(badgeText, panelX + (panelW / 2), badgeY + 10);

    // Valores de umbral y pico
    canvas.setTextDatum(top_left);
    canvas.setTextColor(COLOR_COROLLA_MUTED, COLOR_COROLLA_CARD);
    canvas.drawString("Limite:", panelX + 12, panelY + 92);
    snprintf(valBuf, sizeof(valBuf), "%.2f G", sensors.getGThreshold());
    canvas.setTextColor(COLOR_TOYOTA_RED, COLOR_COROLLA_CARD);
    canvas.drawString(valBuf, panelX + 68, panelY + 92);

    canvas.setTextColor(COLOR_COROLLA_MUTED, COLOR_COROLLA_CARD);
    canvas.drawString("Pico G:", panelX + 12, panelY + 112);
    snprintf(valBuf, sizeof(valBuf), "%.2f G", tracker.getMaxG());
    canvas.setTextColor(COLOR_WHITE, COLOR_COROLLA_CARD);
    canvas.drawString(valBuf, panelX + 68, panelY + 112);

    // ========================================================================
    // BARRA INFERIOR DE ECO DRIVE LEVEL
    // ========================================================================
    int scoreBarX = 10;
    int scoreBarY = 186;
    int scoreBarW = 300;
    int scoreBarH = 26;

    canvas.fillRoundRect(scoreBarX, scoreBarY, scoreBarW, scoreBarH, 4, COLOR_COROLLA_CARD);
    canvas.drawRoundRect(scoreBarX, scoreBarY, scoreBarW, scoreBarH, 4, COLOR_COROLLA_BORDER);

    canvas.setTextDatum(middle_left);
    canvas.setTextColor(COLOR_COROLLA_ICE_BLUE, COLOR_COROLLA_CARD);
    canvas.drawString("ECO LEVEL:", scoreBarX + 10, scoreBarY + 13);

    char scoreStr[16];
    snprintf(scoreStr, sizeof(scoreStr), "%3.0f%%", tracker.getEcoScore());
    uint16_t scoreColor = COLOR_COROLLA_ECO_GREEN;
    if (tracker.getEcoScore() < 60.0f) {
        scoreColor = COLOR_TOYOTA_RED;
    } else if (tracker.getEcoScore() < 80.0f) {
        scoreColor = COLOR_COROLLA_AMBER;
    }
    canvas.setTextColor(scoreColor, COLOR_COROLLA_CARD);
    canvas.drawString(scoreStr, scoreBarX + 80, scoreBarY + 13);

    // Barra gráfica de progreso horizontal estilo Corolla Optitron
    int progressX = scoreBarX + 125;
    int progressY = scoreBarY + 7;
    int progressW = 165;
    int progressH = 12;

    canvas.drawRect(progressX, progressY, progressW, progressH, COLOR_COROLLA_BORDER);
    int fillW = (int)((tracker.getEcoScore() / 100.0f) * (progressW - 2));
    if (fillW < 0) fillW = 0;
    if (fillW > (progressW - 2)) fillW = progressW - 2;
    canvas.fillRect(progressX + 1, progressY + 1, fillW, progressH - 2, scoreColor);

    renderFooter("TARA/MUTE", "PANTALLA", "MODO");
}

void UIManager::renderTripSummaryScreen(const SensorsManager& sensors, const EcoTracker& tracker) {
    renderHeader("DRIVE INFO");

    // Grid 2x2 de tarjetas estadísticas al estilo de la pantalla MID del Corolla 2016
    int cardW = 145;
    int cardH = 54;
    int row1Y = 28;
    int row2Y = 88;
    int col1X = 10;
    int col2X = 165;

    char buf[32];

    // ------------------------------------------------------------------------
    // Tarjeta 1: Tiempo de viaje (00:00:00)
    // ------------------------------------------------------------------------
    canvas.fillRoundRect(col1X, row1Y, cardW, cardH, 5, COLOR_COROLLA_CARD);
    canvas.drawRoundRect(col1X, row1Y, cardW, cardH, 5, COLOR_COROLLA_BORDER);
    canvas.drawFastHLine(col1X + 8, row1Y, cardW - 16, COLOR_COROLLA_ICE_BLUE);
    canvas.setTextDatum(top_left);
    canvas.setTextColor(COLOR_COROLLA_MUTED, COLOR_COROLLA_CARD);
    canvas.drawString("TIEMPO DE VIAJE", col1X + 10, row1Y + 8);
    uint32_t sec = tracker.getTripSeconds();
    uint32_t h = sec / 3600;
    uint32_t m = (sec % 3600) / 60;
    uint32_t s = sec % 60;
    snprintf(buf, sizeof(buf), "%02u:%02u:%02u", h, m, s);
    canvas.setTextColor(COLOR_WHITE, COLOR_COROLLA_CARD);
    canvas.setTextSize(2);
    canvas.drawString(buf, col1X + 10, row1Y + 26);
    canvas.setTextSize(1);

    // ------------------------------------------------------------------------
    // Tarjeta 2: Eco-Score global
    // ------------------------------------------------------------------------
    canvas.fillRoundRect(col2X, row1Y, cardW, cardH, 5, COLOR_COROLLA_CARD);
    canvas.drawRoundRect(col2X, row1Y, cardW, cardH, 5, COLOR_COROLLA_BORDER);
    canvas.drawFastHLine(col2X + 8, row1Y, cardW - 16, COLOR_COROLLA_ICE_BLUE);
    canvas.setTextColor(COLOR_COROLLA_MUTED, COLOR_COROLLA_CARD);
    canvas.drawString("ECO-SCORE GLOBAL", col2X + 10, row1Y + 8);
    snprintf(buf, sizeof(buf), "%3.0f %%", tracker.getEcoScore());
    uint16_t scColor = (tracker.getEcoScore() >= 80.0f) ? COLOR_COROLLA_ECO_GREEN :
                       (tracker.getEcoScore() >= 60.0f) ? COLOR_COROLLA_AMBER : COLOR_TOYOTA_RED;
    canvas.setTextColor(scColor, COLOR_COROLLA_CARD);
    canvas.setTextSize(2);
    canvas.drawString(buf, col2X + 10, row1Y + 26);
    canvas.setTextSize(1);

    // ------------------------------------------------------------------------
    // Tarjeta 3: Eventos bruscos con DESGLOSE DIRECCIONAL (Frenada/Aceleración/Curva)
    // ------------------------------------------------------------------------
    canvas.fillRoundRect(col1X, row2Y, cardW, cardH, 5, COLOR_COROLLA_CARD);
    canvas.drawRoundRect(col1X, row2Y, cardW, cardH, 5, COLOR_COROLLA_BORDER);
    canvas.drawFastHLine(col1X + 8, row2Y, cardW - 16, COLOR_COROLLA_ICE_BLUE);
    canvas.setTextDatum(top_left);
    canvas.setTextColor(COLOR_COROLLA_MUTED, COLOR_COROLLA_CARD);
    canvas.drawString("EVENTOS BRUSCOS", col1X + 10, row2Y + 8);

    // Conteo total a la izquierda
    snprintf(buf, sizeof(buf), "%u", tracker.getHarshEventCount());
    uint16_t evColor = (tracker.getHarshEventCount() == 0) ? COLOR_WHITE : COLOR_TOYOTA_RED;
    canvas.setTextColor(evColor, COLOR_COROLLA_CARD);
    canvas.setTextSize(2);
    canvas.drawString(buf, col1X + 12, row2Y + 26);
    canvas.setTextSize(1);

    // Desglose direccional inteligente a la derecha de la tarjeta
    char brkBuf[16], accBuf[16], trnBuf[16];
    snprintf(brkBuf, sizeof(brkBuf), "Fren:%u", tracker.getHarshBrakeCount());
    snprintf(accBuf, sizeof(accBuf), "Acel:%u", tracker.getHarshAccelCount());
    snprintf(trnBuf, sizeof(trnBuf), "Giro:%u", tracker.getHarshTurnCount());

    canvas.setTextColor((tracker.getHarshBrakeCount() > 0) ? COLOR_TOYOTA_RED : COLOR_COROLLA_MUTED, COLOR_COROLLA_CARD);
    canvas.drawString(brkBuf, col1X + 68, row2Y + 22);

    canvas.setTextColor((tracker.getHarshAccelCount() > 0) ? COLOR_COROLLA_AMBER : COLOR_COROLLA_MUTED, COLOR_COROLLA_CARD);
    canvas.drawString(accBuf, col1X + 68, row2Y + 33);

    canvas.setTextColor((tracker.getHarshTurnCount() > 0) ? COLOR_COROLLA_ICE_BLUE : COLOR_COROLLA_MUTED, COLOR_COROLLA_CARD);
    canvas.drawString(trnBuf, col1X + 68, row2Y + 44);

    // ------------------------------------------------------------------------
    // Tarjeta 4: Máxima G registrada
    // ------------------------------------------------------------------------
    canvas.fillRoundRect(col2X, row2Y, cardW, cardH, 5, COLOR_COROLLA_CARD);
    canvas.drawRoundRect(col2X, row2Y, cardW, cardH, 5, COLOR_COROLLA_BORDER);
    canvas.drawFastHLine(col2X + 8, row2Y, cardW - 16, COLOR_COROLLA_ICE_BLUE);
    canvas.setTextColor(COLOR_COROLLA_MUTED, COLOR_COROLLA_CARD);
    canvas.drawString("PICO MAX G", col2X + 10, row2Y + 8);
    snprintf(buf, sizeof(buf), "%.2f G", tracker.getMaxG());
    canvas.setTextColor(COLOR_WHITE, COLOR_COROLLA_CARD);
    canvas.setTextSize(2);
    canvas.drawString(buf, col2X + 10, row2Y + 26);
    canvas.setTextSize(1);

    // ========================================================================
    // TARJETA AMBIENTAL (UNIT ENV-III)
    // ========================================================================
    int envX = 10;
    int envY = 148;
    int envW = 300;
    int envH = 66;

    canvas.fillRoundRect(envX, envY, envW, envH, 5, COLOR_COROLLA_CARD);
    canvas.drawRoundRect(envX, envY, envW, envH, 5, COLOR_COROLLA_BORDER);
    canvas.drawFastHLine(envX + 8, envY, envW - 16, COLOR_COROLLA_ICE_BLUE);

    canvas.setTextDatum(top_left);
    canvas.setTextColor(COLOR_COROLLA_ICE_BLUE, COLOR_COROLLA_CARD);
    canvas.drawString("CLIMA DE CABINA & ALTITUD (ENV-III)", envX + 10, envY + 8);

    if (sensors.isEnvAvailable()) {
        char tempStr[16], humStr[16], altStr[16];
        snprintf(tempStr, sizeof(tempStr), "%.1f C", sensors.getTemperature());
        snprintf(humStr, sizeof(humStr), "%.0f %%", sensors.getHumidity());
        snprintf(altStr, sizeof(altStr), "%.0f m", sensors.getAltitude());

        // Columna 1: Temperatura
        canvas.setTextColor(COLOR_COROLLA_MUTED, COLOR_COROLLA_CARD);
        canvas.drawString("Temp:", envX + 10, envY + 26);
        canvas.setTextColor(COLOR_WHITE, COLOR_COROLLA_CARD);
        canvas.drawString(tempStr, envX + 10, envY + 44);

        // Columna 2: Humedad
        canvas.setTextColor(COLOR_COROLLA_MUTED, COLOR_COROLLA_CARD);
        canvas.drawString("Humedad:", envX + 105, envY + 26);
        canvas.setTextColor(COLOR_WHITE, COLOR_COROLLA_CARD);
        canvas.drawString(humStr, envX + 105, envY + 44);

        // Columna 3: Altitud
        canvas.setTextColor(COLOR_COROLLA_MUTED, COLOR_COROLLA_CARD);
        canvas.drawString("Altitud:", envX + 205, envY + 26);
        canvas.setTextColor(COLOR_WHITE, COLOR_COROLLA_CARD);
        canvas.drawString(altStr, envX + 205, envY + 44);
    } else {
        // Sensor no disponible: muestra '--' elegantemente sin trabar
        canvas.setTextColor(COLOR_COROLLA_MUTED, COLOR_COROLLA_CARD);
        canvas.drawString("Temp:", envX + 10, envY + 26);
        canvas.setTextColor(COLOR_WHITE, COLOR_COROLLA_CARD);
        canvas.drawString("-- C", envX + 10, envY + 44);

        canvas.setTextColor(COLOR_COROLLA_MUTED, COLOR_COROLLA_CARD);
        canvas.drawString("Humedad:", envX + 105, envY + 26);
        canvas.setTextColor(COLOR_WHITE, COLOR_COROLLA_CARD);
        canvas.drawString("-- %", envX + 105, envY + 44);

        canvas.setTextColor(COLOR_COROLLA_MUTED, COLOR_COROLLA_CARD);
        canvas.drawString("Altitud:", envX + 205, envY + 26);
        canvas.setTextColor(COLOR_WHITE, COLOR_COROLLA_CARD);
        canvas.drawString("-- m", envX + 205, envY + 44);

        const char* shtStatus = !sensors.isShtFound() ? "NO" :
                                sensors.wasShtReadSuccessful() ? "OK" : "ERR";
        const char* qmpStatus = !sensors.isQmpFound() ? "NO" :
                                sensors.wasQmpReadSuccessful() ? "OK" : "ERR";
        char statusBuf[32];
        snprintf(statusBuf, sizeof(statusBuf), "SHT30:%s  QMP6988:%s", shtStatus, qmpStatus);
        canvas.setTextColor(COLOR_COROLLA_AMBER, COLOR_COROLLA_CARD);
        canvas.drawString(statusBuf, envX + 10, envY + 56);
    }

    renderFooter("TARA/MUTE", "PANTALLA", "RESET (2s)");
}

void UIManager::renderSettingsScreen(const SensorsManager& sensors, const EcoTracker& tracker) {
    (void)tracker;
    renderHeader("AJUSTES MID");

    int cardX = 10;
    int cardW = 300;

    // Fila 1: Sonido de alerta
    int row1Y = 28;
    int row1H = 42;
    canvas.fillRoundRect(cardX, row1Y, cardW, row1H, 5, COLOR_COROLLA_CARD);
    canvas.drawRoundRect(cardX, row1Y, cardW, row1H, 5, COLOR_COROLLA_BORDER);

    canvas.setTextDatum(middle_left);
    canvas.setTextColor(COLOR_WHITE, COLOR_COROLLA_CARD);
    canvas.drawString("Sonido de Alerta Dinamica", cardX + 12, row1Y + 14);
    canvas.setTextColor(COLOR_COROLLA_MUTED, COLOR_COROLLA_CARD);
    canvas.drawString("Pulsar [Btn A] para alternar", cardX + 12, row1Y + 30);

    canvas.setTextDatum(middle_right);
    if (soundEnabled) {
        canvas.setTextColor(COLOR_COROLLA_ECO_GREEN, COLOR_COROLLA_CARD);
        canvas.drawString("[ ACTIVADO ]", cardX + cardW - 12, row1Y + 21);
    } else {
        canvas.setTextColor(COLOR_COROLLA_MUTED, COLOR_COROLLA_CARD);
        canvas.drawString("[ SILENCIO ]", cardX + cardW - 12, row1Y + 21);
    }

    // Fila 2: Modo Día/Noche
    int row2Y = 74;
    int row2H = 42;
    canvas.fillRoundRect(cardX, row2Y, cardW, row2H, 5, COLOR_COROLLA_CARD);
    canvas.drawRoundRect(cardX, row2Y, cardW, row2H, 5, COLOR_COROLLA_BORDER);

    canvas.setTextDatum(middle_left);
    canvas.setTextColor(COLOR_WHITE, COLOR_COROLLA_CARD);
    canvas.drawString("Retroiluminacion Optitron", cardX + 12, row2Y + 14);
    canvas.setTextColor(COLOR_COROLLA_MUTED, COLOR_COROLLA_CARD);
    canvas.drawString("Pulsar [Btn C] para alternar", cardX + 12, row2Y + 30);

    canvas.setTextDatum(middle_right);
    if (nightMode) {
        canvas.setTextColor(COLOR_COROLLA_AMBER, COLOR_COROLLA_CARD);
        canvas.drawString("[ NOCHE ]", cardX + cardW - 12, row2Y + 21);
    } else {
        canvas.setTextColor(COLOR_COROLLA_ICE_BLUE, COLOR_COROLLA_CARD);
        canvas.drawString("[ DIA ]", cardX + cardW - 12, row2Y + 21);
    }

    // Fila 3: Calibración de Sensibilidad G (Perilla Port B)
    int row3Y = 120;
    int row3H = 48;
    canvas.fillRoundRect(cardX, row3Y, cardW, row3H, 5, COLOR_COROLLA_CARD);
    canvas.drawRoundRect(cardX, row3Y, cardW, row3H, 5, COLOR_COROLLA_BORDER);

    canvas.setTextDatum(top_left);
    canvas.setTextColor(COLOR_WHITE, COLOR_COROLLA_CARD);
    canvas.drawString("Sensibilidad G (Perilla Port B)", cardX + 12, row3Y + 8);

    char threshBuf[28];
    snprintf(threshBuf, sizeof(threshBuf), "%.2f G  (Rango: 0.25 - 0.55)", sensors.getGThreshold());
    canvas.setTextColor(COLOR_COROLLA_ICE_BLUE, COLOR_COROLLA_CARD);
    canvas.drawString(threshBuf, cardX + 12, row3Y + 24);

    // Barra deslizante de la perilla
    int sliderX = cardX + 12;
    int sliderY = row3Y + 38;
    int sliderW = cardW - 24;
    int sliderH = 4;
    canvas.drawRect(sliderX, sliderY, sliderW, sliderH, COLOR_COROLLA_BORDER);
    int sliderPos = (int)(sensors.getKnobNormalized() * (sliderW - 4));
    canvas.fillRect(sliderX + 2, sliderY + 1, sliderPos, sliderH - 2, COLOR_COROLLA_ICE_BLUE);

    // Fila 4: Reinicio de Viaje
    int row4Y = 172;
    int row4H = 42;
    canvas.fillRoundRect(cardX, row4Y, cardW, row4H, 5, COLOR_COROLLA_CARD);
    canvas.drawRoundRect(cardX, row4Y, cardW, row4H, 5, COLOR_COROLLA_BORDER);

    canvas.setTextDatum(middle_left);
    canvas.setTextColor(COLOR_WHITE, COLOR_COROLLA_CARD);
    canvas.drawString("Reiniciar Estadisticas", cardX + 12, row4Y + 14);
    canvas.setTextColor(COLOR_COROLLA_MUTED, COLOR_COROLLA_CARD);
    canvas.drawString("Mantener presionado [Btn C] por 2s", cardX + 12, row4Y + 30);

    canvas.setTextDatum(middle_right);
    canvas.setTextColor(COLOR_TOYOTA_RED, COLOR_COROLLA_CARD);
    canvas.drawString("[ HOLD 2S ]", cardX + cardW - 12, row4Y + 21);

    renderFooter("SONIDO", "PANTALLA", "BRILLO");
}
