#include "scpi_commands.h"
#include "shared_state.h"
#include <Arduino.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// =============================================================================
// scpi_commands.cpp — define all SCPI commands here
//
// This is the ONLY file you need to edit to add new commands.
//
// ─── STEPS TO ADD A COMMAND ──────────────────────────────────────────────────
//
//  1. Write a static handler function below (see existing examples).
//     The function receives the full upper-cased command line and returns
//     a response string (or nullptr for no reply).
//
//  2. Add one row to g_scpiRegistry[] at the bottom of this file:
//       { "MY:COMMAND", myHandlerFn, "Short description for SYST:HELP?" },
//
//  That's all. The dispatcher in task_scpi.cpp picks it up automatically.
//
// ─── PARSING TIPS ────────────────────────────────────────────────────────────
//
//  Query vs set:  if (strchr(cmd, '?')) { /* query */ } else { /* set */ }
//  Get parameter: const char* p = cmd + strlen("MY:CMD"); while (*p==' ') p++;
//  Parse float:   float v = atof(p);
//  Parse int:     int n = atoi(p);
//
// =============================================================================

// Shared response buffer — only used inside handlers, never concurrently,
// because the SCPI task processes one command at a time.
static char s_buf[64];


// =============================================================================
// COMMAND HANDLERS
// =============================================================================

// -----------------------------------------------------------------------------
// *IDN? — Returns instrument identification string
// -----------------------------------------------------------------------------
static const char* handleIdn(const char* /*cmd*/) {
    return "MyOrg,ESP32-Template,SN001,FW1.0";
}

// -----------------------------------------------------------------------------
// *RST — Resets application state to power-on defaults
// -----------------------------------------------------------------------------
static const char* handleRst(const char* /*cmd*/) {
    StateLock lock;
    g_state.setpoint      = 0.0f;
    g_state.outputEnabled = false;
    g_state.systemOk      = true;
    strncpy(g_state.lastScpiError, "+0,\"No error\"",
            sizeof(g_state.lastScpiError));
    return nullptr; // no serial reply on set commands
}

// -----------------------------------------------------------------------------
// MEAS:VOLT? — Returns the current measurement value in volts
// -----------------------------------------------------------------------------
static const char* handleMeasVolt(const char* /*cmd*/) {
    float v;
    { StateLock lock; v = g_state.measurement; }
    snprintf(s_buf, sizeof(s_buf), "%.4f", v);
    return s_buf;
}

// -----------------------------------------------------------------------------
// SOUR:VOLT <value>   — Sets the output setpoint voltage
// SOUR:VOLT?          — Queries the current setpoint voltage
// -----------------------------------------------------------------------------
static const char* handleSourVolt(const char* cmd) {
    if (strchr(cmd, '?')) {
        // Query path
        float v;
        { StateLock lock; v = g_state.setpoint; }
        snprintf(s_buf, sizeof(s_buf), "%.4f", v);
        return s_buf;
    }
    // Set path — parse parameter after "SOUR:VOLT"
    const char* param = cmd + 9;
    while (*param == ' ') param++;
    float val = atof(param);
    if (val < 0.0f || val > 30.0f) {
        pushError(ErrorSeverity::WARNING, "SOUR:VOLT out of range (0-30 V)");
        return "-222,\"Data out of range\"";
    }
    { StateLock lock; g_state.setpoint = val; }
    return nullptr;
}

// -----------------------------------------------------------------------------
// OUTP:STAT ON|OFF|1|0   — Enables or disables the output
// OUTP:STAT?             — Queries output state (returns 1 or 0)
// -----------------------------------------------------------------------------
static const char* handleOutpStat(const char* cmd) {
    if (strchr(cmd, '?')) {
        bool en;
        { StateLock lock; en = g_state.outputEnabled; }
        return en ? "1" : "0";
    }
    const char* param = cmd + 9; // skip "OUTP:STAT"
    while (*param == ' ') param++;
    bool enable = (strncmp(param, "ON", 2) == 0 || param[0] == '1');
    { StateLock lock; g_state.outputEnabled = enable; }
    return nullptr;
}

// -----------------------------------------------------------------------------
// SYST:ERR? — Returns and clears the last SCPI error
// Format: <code>,"<message>"  e.g. +0,"No error"
// -----------------------------------------------------------------------------
static const char* handleSystErr(const char* /*cmd*/) {
    StateLock lock;
    strncpy(s_buf, g_state.lastScpiError, sizeof(s_buf) - 1);
    strncpy(g_state.lastScpiError, "+0,\"No error\"",
            sizeof(g_state.lastScpiError));
    return s_buf;
}

// -----------------------------------------------------------------------------
// SYST:HELP? — Lists all registered commands with descriptions
// Handled as a special case inside scpiDispatch() — this handler is a no-op.
// -----------------------------------------------------------------------------
static const char* handleSystHelp(const char* /*cmd*/) {
    return nullptr; // scpiDispatch() prints the full list itself
}

// -----------------------------------------------------------------------------
// MEM:FREE? — Returns current free heap in bytes
// -----------------------------------------------------------------------------
static const char* handleMemFree(const char* /*cmd*/) {
    uint32_t h;
    { StateLock lock; h = g_state.freeHeapBytes; }
    snprintf(s_buf, sizeof(s_buf), "%lu", (unsigned long)h);
    return s_buf;
}

// -----------------------------------------------------------------------------
// MEM:MIN? — Returns the minimum (low-water mark) free heap seen since boot
// -----------------------------------------------------------------------------
static const char* handleMemMin(const char* /*cmd*/) {
    uint32_t h;
    { StateLock lock; h = g_state.minHeapBytes; }
    snprintf(s_buf, sizeof(s_buf), "%lu", (unsigned long)h);
    return s_buf;
}

// -----------------------------------------------------------------------------
// TEST:ALL — Runs built-in self-test and reports pass/fail
// Add real hardware checks (ADC reads, I2C ACKs, etc.) inside this handler.
// -----------------------------------------------------------------------------
static const char* handleTestAll(const char* /*cmd*/) {
    bool pass = true;

    // Check 1: heap above critical threshold
    uint32_t heap;
    { StateLock lock; heap = g_state.freeHeapBytes; }
    if (heap < 4096) pass = false;

    // Check 2: system not already in fault
    bool ok;
    { StateLock lock; ok = g_state.systemOk; }
    if (!ok) pass = false;

    // Add more hardware checks here as your project grows:
    //   pass &= (analogRead(34) > 0);
    //   pass &= i2cDevicePresent(0x48);

    return pass ? "+0,\"Self-test passed\"" : "-330,\"Self-test failed\"";
}

// -----------------------------------------------------------------------------
// UPTIME? — Returns system uptime in milliseconds
// -----------------------------------------------------------------------------
static const char* handleUptime(const char* /*cmd*/) {
    uint32_t t;
    { StateLock lock; t = g_state.uptimeMs; }
    snprintf(s_buf, sizeof(s_buf), "%lu", (unsigned long)t);
    return s_buf;
}


// =============================================================================
// THE REGISTRY
//
// Add new command rows here. Format:
//   { "COMMAND:STRING", handlerFunction, "One-line description" },
//
// Rules:
//   - Command strings must be UPPER-CASE
//   - The table must end with the sentinel row: { nullptr, nullptr, nullptr }
//   - Order does not matter — the dispatcher walks the whole table
// =============================================================================
const ScpiCommand g_scpiRegistry[] = {
    { "*IDN",       handleIdn,      "Returns instrument identification"         },
    { "*RST",       handleRst,      "Reset all state to defaults"               },
    { "MEAS:VOLT",  handleMeasVolt, "Query measurement voltage (V)"             },
    { "SOUR:VOLT",  handleSourVolt, "Set/query output setpoint (V), range 0-30" },
    { "OUTP:STAT",  handleOutpStat, "Set/query output state: ON|OFF|1|0"        },
    { "SYST:ERR",   handleSystErr,  "Query and clear last error string"         },
    { "SYST:HELP",  handleSystHelp, "List all registered commands"              },
    { "MEM:FREE",   handleMemFree,  "Query current free heap (bytes)"           },
    { "MEM:MIN",    handleMemMin,   "Query minimum free heap since boot (bytes)"},
    { "TEST:ALL",   handleTestAll,  "Run built-in self-test, returns pass/fail" },
    { "UPTIME",     handleUptime,   "Query system uptime (ms)"                  },
    { nullptr,      nullptr,        nullptr                                      }, // sentinel — do not remove
};

// =============================================================================
// scpiCommandCount() and scpiDispatch() — infrastructure, do not edit
// =============================================================================

size_t scpiCommandCount() {
    size_t n = 0;
    while (g_scpiRegistry[n].command != nullptr) n++;
    return n;
}

void scpiDispatch(const char* cmd) {
    if (!cmd || cmd[0] == '\0') return;

    // Special case: SYST:HELP? prints the full registry listing
    if (strncmp(cmd, "SYST:HELP", 9) == 0) {
        Serial.println("Registered SCPI commands:");
        for (size_t i = 0; g_scpiRegistry[i].command; i++) {
            Serial.printf("  %-20s  %s\n",
                          g_scpiRegistry[i].command,
                          g_scpiRegistry[i].helpText);
        }
        return;
    }

    // Walk the registry — prefix match
    for (size_t i = 0; g_scpiRegistry[i].command; i++) {
        size_t cmdLen = strlen(g_scpiRegistry[i].command);
        if (strncmp(cmd, g_scpiRegistry[i].command, cmdLen) == 0) {
            // Ensure the match boundary is clean (space, '?', or end-of-string)
            char next = cmd[cmdLen];
            if (next == '\0' || next == ' ' || next == '?') {
                const char* response = g_scpiRegistry[i].handler(cmd);
                if (response) Serial.println(response);
                return;
            }
        }
    }

    // No match found
    Serial.println("-113,\"Undefined header\"");
    {
        StateLock lock;
        strncpy(g_state.lastScpiError, "-113,\"Undefined header\"",
                sizeof(g_state.lastScpiError));
    }
}
