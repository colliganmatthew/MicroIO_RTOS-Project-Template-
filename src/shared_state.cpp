#include "shared_state.h"
#include "config.h"

// Definitions of the globals declared in shared_state.h
SystemState       g_state;
SemaphoreHandle_t g_stateMutex;
QueueHandle_t     g_serialQueue;
QueueHandle_t     g_errorQueue;

void sharedStateInit() {
    g_stateMutex  = xSemaphoreCreateMutex();
    g_serialQueue = xQueueCreate(8,  SERIAL_LINE_MAX); // up to 8 command slots
    g_errorQueue  = xQueueCreate(16, sizeof(ErrorEvent)); // up to 16 error slots

    // Halt here on allocation failure — these are non-negotiable
    configASSERT(g_stateMutex);
    configASSERT(g_serialQueue);
    configASSERT(g_errorQueue);
}
