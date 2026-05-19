#include "task_display.h"
#include "../shared_state.h"
#include "../config.h"
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// =============================================================================
// g_display — defined here, declared extern in main.cpp
// Having it here keeps all display code in one place.
// =============================================================================
Adafruit_SSD1306 g_display(OLED_WIDTH, OLED_HEIGHT, &Wire, OLED_RESET_PIN);

// =============================================================================
// taskOledDisplay — the task function
//
// Pattern:
//   1. Lock shared state briefly — copy out the values we need
//   2. Release the lock
//   3. Do all the slow rendering work (I2C transfers) without the lock held
//
// This keeps the mutex contention window tiny even though I2C can take ~2 ms.
// =============================================================================
static void taskOledDisplay(void* /*pv*/) {
    Serial.println("[Display] Task started");

    for (;;) {
        // ── 1. Snapshot shared state (lock held for ~microseconds) ────────────
        float    meas, setp;
        bool     output, sysOk;
        uint32_t heap;
        {
            StateLock lock;
            meas   = g_state.measurement;
            setp   = g_state.setpoint;
            output = g_state.outputEnabled;
            sysOk  = g_state.systemOk;
            heap   = g_state.freeHeapBytes;
        } // lock released here

        // ── 2. Render to the display buffer (no lock needed) ─────────────────
        g_display.clearDisplay();
        g_display.setTextSize(1);
        g_display.setTextColor(SSD1306_WHITE);

        // Row 0: system status and free heap
        g_display.setCursor(0, 0);
        g_display.printf("%-6s  Heap:%5luB",
                         sysOk ? "OK" : "FAULT",
                         (unsigned long)heap);

        // Divider line
        g_display.drawLine(0, 10, OLED_WIDTH - 1, 10, SSD1306_WHITE);

        // Row 1: current measurement
        g_display.setCursor(0, 14);
        g_display.printf("Meas : %8.3f V", meas);

        // Row 2: setpoint
        g_display.setCursor(0, 26);
        g_display.printf("Setp : %8.3f V", setp);

        // Row 3: output enable state
        g_display.setCursor(0, 38);
        g_display.printf("Out  : %s", output ? "ENABLED " : "DISABLED");

        // Row 4: fault banner (only visible when systemOk is false)
        if (!sysOk) {
            g_display.setCursor(0, 52);
            g_display.print(">>> SYSTEM FAULT <<<");
        }

        // ── 3. Push buffer to display over I2C ────────────────────────────────
        g_display.display();

        vTaskDelay(pdMS_TO_TICKS(DISPLAY_REFRESH_MS));
    }
}

void taskDisplayStart() {
    xTaskCreatePinnedToCore(
        taskOledDisplay,
        "OledDisplay",
        STACK_DISPLAY,
        nullptr,
        PRI_DISPLAY,
        nullptr,
        CORE_APP    // Core 1 — application side
    );
}

// =============================================================================
// taskDisplaySelfTest
//
// Calls g_display.begin() and renders a splash screen to confirm the OLED
// is wired correctly. If begin() fails, an error is pushed to the error queue
// and the project continues without a display.
// =============================================================================
void taskDisplaySelfTest() {
    Serial.print("[TEST][Display] OLED init (0x");
    Serial.print(OLED_ADDRESS, HEX);
    Serial.print(")... ");

    if (g_display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
        Serial.println("PASS");

        // Render splash screen
        g_display.clearDisplay();
        g_display.setTextSize(1);
        g_display.setTextColor(SSD1306_WHITE);
        g_display.setCursor(0,  0); g_display.println("ESP32 FreeRTOS");
        g_display.setCursor(0, 12); g_display.println("Template v1.0");
        g_display.setCursor(0, 24); g_display.println("-------------------");
        g_display.setCursor(0, 36); g_display.println("Self-test running");
        g_display.display();
        delay(1500); // hold splash for 1.5 s

        g_display.clearDisplay();
        g_display.display();
        Serial.println("[TEST][Display] Splash rendered: PASS");

    } else {
        Serial.println("FAIL");
        Serial.println("[TEST][Display] Check wiring and OLED_ADDRESS in config.h");
        pushError(ErrorSeverity::FAULT, "OLED init failed");
    }
}
