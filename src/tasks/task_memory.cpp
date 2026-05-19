#include "task_memory.h"
#include "../shared_state.h"
#include "../config.h"
#include <Arduino.h>
#include <esp_heap_caps.h>

// =============================================================================
// taskMemoryMonitor — the task function
// =============================================================================
static void taskMemoryMonitor(void* /*pv*/) {
    Serial.println("[Memory] Task started");
    uint8_t tick = 0; // counter for periodic serial summary

    for (;;) {
        // Read heap stats from the ESP-IDF heap API
        uint32_t freeHeap = (uint32_t)esp_get_free_heap_size();
        uint32_t minHeap  = (uint32_t)esp_get_minimum_free_heap_size();

        // Update shared state (short lock — just two assignments)
        {
            StateLock lock;
            g_state.freeHeapBytes = freeHeap;
            // Maintain our own low-water mark in shared state
            if (freeHeap < g_state.minHeapBytes)
                g_state.minHeapBytes = freeHeap;
        }

        // Threshold checks — push to error queue rather than printing directly
        // so the error task handles severity routing and fault flagging.
        if (freeHeap < HEAP_CRIT_BYTES) {
            char msg[64];
            snprintf(msg, sizeof(msg),
                     "Heap critical: %lu B free", (unsigned long)freeHeap);
            pushError(ErrorSeverity::CRITICAL, msg);

        } else if (freeHeap < HEAP_WARN_BYTES) {
            char msg[64];
            snprintf(msg, sizeof(msg),
                     "Heap low: %lu B free", (unsigned long)freeHeap);
            pushError(ErrorSeverity::WARNING, msg);
        }

        // Print a brief summary every 10 checks to avoid flooding serial
        if (++tick >= 10) {
            tick = 0;
            Serial.printf("[Memory] Free: %7lu B  Min ever: %7lu B\n",
                          (unsigned long)freeHeap,
                          (unsigned long)minHeap);
        }

        vTaskDelay(pdMS_TO_TICKS(MEMORY_CHECK_MS));
    }
}

void taskMemoryStart() {
    xTaskCreatePinnedToCore(
        taskMemoryMonitor,
        "MemoryMon",
        STACK_MEMORY,
        nullptr,
        PRI_MEMORY,
        nullptr,
        CORE_COMMS    // Core 0 alongside serial and SCPI
    );
}

// =============================================================================
// taskMemorySelfTest
//
// Reads and reports heap stats synchronously during setup().
// Does not push any error events — purely informational.
// =============================================================================
void taskMemorySelfTest() {
    uint32_t freeHeap = (uint32_t)esp_get_free_heap_size();
    uint32_t minHeap  = (uint32_t)esp_get_minimum_free_heap_size();

    Serial.printf("[TEST][Memory] Free heap        : %lu B\n",
                  (unsigned long)freeHeap);
    Serial.printf("[TEST][Memory] Min heap (IDF)   : %lu B\n",
                  (unsigned long)minHeap);
    Serial.printf("[TEST][Memory] Warn threshold   : %d B\n", HEAP_WARN_BYTES);
    Serial.printf("[TEST][Memory] Critical thresh  : %d B\n", HEAP_CRIT_BYTES);

    if (freeHeap > HEAP_WARN_BYTES) {
        Serial.println("[TEST][Memory] Heap health      : PASS");
    } else if (freeHeap > HEAP_CRIT_BYTES) {
        Serial.println("[TEST][Memory] Heap health      : WARN (below warning threshold)");
    } else {
        Serial.println("[TEST][Memory] Heap health      : FAIL (below critical threshold)");
    }
}
