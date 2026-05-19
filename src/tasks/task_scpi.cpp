#include "task_scpi.h"
#include "../shared_state.h"
#include "../scpi_commands.h"
#include "../config.h"
#include <Arduino.h>
#include <string.h>

// =============================================================================
// taskScpiHandler — the task function
//
// Sits idle until g_serialQueue delivers a line, then dispatches it.
// portMAX_DELAY means this task consumes zero CPU while waiting.
// =============================================================================
static void taskScpiHandler(void* /*pv*/) {
    char line[SERIAL_LINE_MAX];

    Serial.printf("[SCPI] Task started — %u commands registered\n",
                  (unsigned)scpiCommandCount());

    for (;;) {
        // Block indefinitely until a complete command line arrives
        if (xQueueReceive(g_serialQueue, line, portMAX_DELAY) == pdTRUE) {
            scpiDispatch(line);
        }
    }
}

void taskScpiStart() {
    xTaskCreatePinnedToCore(
        taskScpiHandler,  // task function
        "ScpiHandler",    // task name
        STACK_SCPI,       // larger stack: JSON/string ops need headroom
        nullptr,
        PRI_SCPI,
        nullptr,
        CORE_COMMS        // same core as serial task
    );
}

// =============================================================================
// taskScpiSelfTest
//
// Calls scpiDispatch() synchronously (bypassing the queue) so tests complete
// during setup() before the scheduler is fully running.
// Validates state changes rather than captured Serial output.
// =============================================================================
void taskScpiSelfTest() {
    Serial.println("[TEST][SCPI] Running dispatch tests...");
    int pass = 0, fail = 0;

    // Helper lambda to check a condition and report
    auto check = [&](const char* label, bool condition) {
        Serial.printf("[TEST][SCPI]   %-30s %s\n",
                      label, condition ? "PASS" : "FAIL");
        condition ? pass++ : fail++;
    };

    // Test 1: *IDN? returns a non-empty response (verified via Serial output)
    Serial.print("[TEST][SCPI]   *IDN?                          -> ");
    scpiDispatch("*IDN?");

    // Test 2: SOUR:VOLT set then query
    scpiDispatch("SOUR:VOLT 7.5");
    {
        float v; { StateLock lock; v = g_state.setpoint; }
        check("SOUR:VOLT 7.5 -> setpoint==7.5", (v > 7.49f && v < 7.51f));
    }

    // Test 3: OUTP:STAT ON
    scpiDispatch("OUTP:STAT ON");
    {
        bool en; { StateLock lock; en = g_state.outputEnabled; }
        check("OUTP:STAT ON -> outputEnabled==true", en);
    }

    // Test 4: OUTP:STAT OFF
    scpiDispatch("OUTP:STAT OFF");
    {
        bool en; { StateLock lock; en = g_state.outputEnabled; }
        check("OUTP:STAT OFF -> outputEnabled==false", !en);
    }

    // Test 5: *RST clears setpoint and output
    scpiDispatch("SOUR:VOLT 5.0");
    scpiDispatch("OUTP:STAT ON");
    scpiDispatch("*RST");
    {
        float v; bool en;
        { StateLock lock; v = g_state.setpoint; en = g_state.outputEnabled; }
        check("*RST -> setpoint==0", v == 0.0f);
        check("*RST -> outputEnabled==false", !en);
    }

    // Test 6: Unknown command sets error string
    scpiDispatch("FAKE:CMD?");
    {
        char err[64];
        { StateLock lock; strncpy(err, g_state.lastScpiError, sizeof(err)); }
        check("Unknown cmd -> lastScpiError contains -113",
              strstr(err, "-113") != nullptr);
    }

    Serial.printf("[TEST][SCPI] %d passed, %d failed\n\n", pass, fail);
}
