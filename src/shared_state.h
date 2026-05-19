#pragma once
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/queue.h>
#include <stdint.h>
#include <string.h>
#include "config.h"

// =============================================================================
// shared_state.h — central data store shared between all tasks
//
// Rules:
//   1. Never read or write SystemState fields directly — always use StateLock.
//   2. Hold the lock for the minimum time needed (copy out, release, then work).
//   3. Never take the lock from an ISR — use a queue or semaphore signal instead.
// =============================================================================

// Severity levels for the error queue
enum class ErrorSeverity : uint8_t {
    INFO     = 0,
    WARNING  = 1,
    FAULT    = 2,
    CRITICAL = 3,
};

// A single error event pushed onto the error queue
struct ErrorEvent {
    ErrorSeverity severity;
    char          message[64];
};

// =============================================================================
// The main shared data structure
// =============================================================================
struct SystemState {
    // General status
    bool     systemOk      = true;
    uint32_t uptimeMs      = 0;

    // Memory
    uint32_t freeHeapBytes = 0;
    uint32_t minHeapBytes  = UINT32_MAX; // low-water mark

    // User-facing application values — replace with your own fields
    float    measurement   = 0.0f;
    float    setpoint      = 0.0f;
    bool     outputEnabled = false;

    // Last SCPI error string (IEEE 488.2 style)
    char     lastScpiError[64] = "+0,\"No error\"";
};

// =============================================================================
// Globals — defined in shared_state.cpp
// =============================================================================
extern SystemState       g_state;
extern SemaphoreHandle_t g_stateMutex;
extern QueueHandle_t     g_serialQueue;  // raw lines  -> SCPI parser task
extern QueueHandle_t     g_errorQueue;   // ErrorEvent -> error handler task

// Call once in setup() before starting any tasks
void sharedStateInit();

// =============================================================================
// RAII mutex guard
//
// Usage:
//   {
//       StateLock lock;        // mutex taken here
//       g_state.setpoint = v;  // safe read/write
//   }                          // mutex released automatically on scope exit
// =============================================================================
struct StateLock {
    StateLock()  { xSemaphoreTake(g_stateMutex, portMAX_DELAY); }
    ~StateLock() { xSemaphoreGive(g_stateMutex); }
};

// =============================================================================
// Helper: push an error event from any task
// Non-blocking — drops the event silently if the error queue is full.
// =============================================================================
inline void pushError(ErrorSeverity sev, const char* msg) {
    ErrorEvent ev;
    ev.severity = sev;
    strncpy(ev.message, msg, sizeof(ev.message) - 1);
    ev.message[sizeof(ev.message) - 1] = '\0';
    xQueueSend(g_errorQueue, &ev, 0);
}
