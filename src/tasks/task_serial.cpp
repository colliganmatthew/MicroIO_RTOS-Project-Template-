#include "task_serial.h"
#include "../shared_state.h"
#include "../config.h"
#include <Arduino.h>

// =============================================================================
// taskSerialComms — the task function (static: not visible outside this file)
//
// Polls Serial every 5 ms. Accumulates characters into a line buffer.
// On newline or carriage-return, pushes the completed line to g_serialQueue.
// The SCPI handler task blocks on that queue waiting for lines.
// =============================================================================
static void taskSerialComms(void* /*pv*/) {
    char line[SERIAL_LINE_MAX];
    int  pos = 0;

    Serial.println("[Serial] Task started");

    for (;;) {
        // Drain all available characters in this poll cycle
        while (Serial.available()) {
            char c = (char)Serial.read();

            if (c == '\n' || c == '\r') {
                // End-of-line: push the accumulated line to the queue
                if (pos > 0) {
                    line[pos] = '\0';
                    // Non-blocking send: if the queue is full the command is
                    // dropped and a warning is pushed to the error queue.
                    if (xQueueSend(g_serialQueue, line, 0) != pdTRUE) {
                        pushError(ErrorSeverity::WARNING,
                                  "Serial queue full — command dropped");
                    }
                    pos = 0;
                }
            } else if (pos < SERIAL_LINE_MAX - 1) {
                // Upper-case on ingestion for case-insensitive SCPI matching
                line[pos++] = (char)toupper((unsigned char)c);
            }
            // Characters beyond SERIAL_LINE_MAX are silently discarded
        }

        vTaskDelay(pdMS_TO_TICKS(5)); // 5 ms poll — keeps CPU usage very low
    }
}

void taskSerialStart() {
    xTaskCreatePinnedToCore(
        taskSerialComms,  // task function
        "SerialComms",    // task name (visible in FreeRTOS stats)
        STACK_SERIAL,     // stack size in bytes
        nullptr,          // parameter passed to task function
        PRI_SERIAL,       // priority (highest of all tasks)
        nullptr,          // task handle — not needed here
        CORE_COMMS        // pin to Core 0 alongside WiFi/network stack
    );
}

// =============================================================================
// taskSerialSelfTest
//
// Pushes a synthetic "*IDN?" line directly into g_serialQueue and immediately
// reads it back, verifying the queue round-trip works before tasks are running.
// =============================================================================
void taskSerialSelfTest() {
    Serial.printf("[TEST][Serial] Baud: %d  LineMax: %d  QueueSlots: 8\n",
                  SERIAL_BAUD, SERIAL_LINE_MAX);

    const char* synthetic = "*IDN?";
    char        readback[SERIAL_LINE_MAX];

    if (xQueueSend(g_serialQueue, synthetic, pdMS_TO_TICKS(100)) == pdTRUE) {
        // Drain it back immediately so it doesn't trigger a real SCPI response
        if (xQueueReceive(g_serialQueue, readback, pdMS_TO_TICKS(100)) == pdTRUE) {
            bool match = (strncmp(readback, synthetic, SERIAL_LINE_MAX) == 0);
            Serial.printf("[TEST][Serial] Queue round-trip: %s\n",
                          match ? "PASS" : "FAIL (content mismatch)");
        } else {
            Serial.println("[TEST][Serial] Queue read: FAIL");
        }
    } else {
        Serial.println("[TEST][Serial] Queue write: FAIL");
    }
}
