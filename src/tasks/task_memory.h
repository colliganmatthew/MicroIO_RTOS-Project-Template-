#pragma once

// =============================================================================
// task_memory.h — memory monitor task (Core 0, Priority 2)
//
// Polls the ESP32 heap every MEMORY_CHECK_MS milliseconds.
// Updates g_state.freeHeapBytes and g_state.minHeapBytes.
// Pushes WARNING events at HEAP_WARN_BYTES and CRITICAL events at
// HEAP_CRIT_BYTES — both thresholds are configured in config.h.
//
// A brief summary is printed to serial every 10 checks (~20 seconds at
// the default 2000 ms interval).
// =============================================================================

// Starts the memory monitor task. Call once from setup().
void taskMemoryStart();

// Self-test: reads current heap stats and reports them to serial.
void taskMemorySelfTest();
