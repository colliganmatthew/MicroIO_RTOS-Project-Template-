#include "task_error.h"
#include "../shared_state.h"
#include "../config.h"
#include <Arduino.h>

// =============================================================================
// severityLabel — maps ErrorSeverity to a short display string
// =============================================================================
static const char* severityLabel(ErrorSeverity s) {
    switch (s) {
        case ErrorSeverity::INFO:     return "INFO";
        case ErrorSeverity::WARNING:  return "WARN";
        case ErrorSeverity::FAULT:    return "FAULT";
        case ErrorSeverity::CRITICAL: return "CRIT";
        default:                      return "????";
    }
}

// =============================================================================
// taskErrorHandler — the task function
//
// Blocks on g_errorQueue for up to ERROR_CHECK_MS ms. If an event arrives,
// acts on it. Whether or not an event arrived, performs a lightweight periodic
// health check (updates uptime) before blocking again.
// =============================================================================
static void taskErrorHandler(void* /*pv*/) {
    ErrorEvent ev;
    Serial.println("[Error] Task started");

    for (;;) {
        if (xQueueReceive(g_errorQueue, &ev,
                          pdMS_TO_TICKS(ERROR_CHECK_MS)) == pdTRUE) {

            // Always print to serial so all errors are visible in the monitor
            Serial.printf("[ERROR][%s] %s\n",
                          severityLabel(ev.severity), ev.message);

            // WARNING and above: update the SCPI error register
            if (ev.severity >= ErrorSeverity::WARNING) {
                StateLock lock;
                strncpy(g_state.lastScpiError, ev.message,
                        sizeof(g_state.lastScpiError) - 1);
            }

            // FAULT and above: set the system fault flag
            if (ev.severity >= ErrorSeverity::FAULT) {
                StateLock lock;
                g_state.systemOk = false;
            }

            // CRITICAL: disable output and halt this task
            // In a real system you might trigger a hardware watchdog reset here.
            if (ev.severity == ErrorSeverity::CRITICAL) {
                {
                    StateLock lock;
                    g_state.outputEnabled = false;
                }
                Serial.println("[ERROR] CRITICAL fault — output disabled. System halted.");
                vTaskSuspend(nullptr); // halt until external reset
            }
        }

        // Periodic health update (runs every ERROR_CHECK_MS even with no errors)
        {
            StateLock lock;
            g_state.uptimeMs = millis();
        }
    }
}

void taskErrorStart() {
    xTaskCreatePinnedToCore(
        taskErrorHandler,
        "ErrorHandler",
        STACK_ERROR,
        nullptr,
        PRI_ERROR,    // lowest priority — runs in background
        nullptr,
        CORE_APP
    );
}

// =============================================================================
// taskErrorSelfTest
//
// Pushes two synthetic events onto the queue, counts them, then drains the
// queue so they don't affect the running system.
// =============================================================================
void taskErrorSelfTest() {
    Serial.println("[TEST][Error] Pushing synthetic events...");

    pushError(ErrorSeverity::INFO,    "Self-test info event");
    pushError(ErrorSeverity::WARNING, "Self-test warning event");

    UBaseType_t depth = uxQueueMessagesWaiting(g_errorQueue);
    bool pass = (depth >= 2);
    Serial.printf("[TEST][Error] Queue depth after 2 pushes: %u — %s\n",
                  (unsigned)depth, pass ? "PASS" : "FAIL");

    // Drain all test events so they don't pollute the live system
    ErrorEvent ev;
    while (xQueueReceive(g_errorQueue, &ev, 0) == pdTRUE) {}
    Serial.println("[TEST][Error] Queue drained");
}
