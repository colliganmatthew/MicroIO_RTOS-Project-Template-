#pragma once
#include <stddef.h>

// =============================================================================
// scpi_commands.h — SCPI command registry interface
//
// The SCPI task (task_scpi.cpp) calls scpiDispatch() with a raw command string.
// It knows nothing about individual commands — all routing happens via the
// g_scpiRegistry table defined in scpi_commands.cpp.
//
// ─── HOW TO ADD A NEW COMMAND ────────────────────────────────────────────────
//
//   1. Open scpi_commands.cpp
//   2. Write a handler function matching the ScpiHandler typedef below
//   3. Add one row to g_scpiRegistry[]
//
//   No changes to any other file are required.
//
// ─── HANDLER SIGNATURE ───────────────────────────────────────────────────────
//
//   typedef const char* (*ScpiHandler)(const char* cmd);
//
//   cmd     — full trimmed, upper-cased command string, e.g. "SOUR:VOLT 3.3"
//   returns — response string sent back over serial, or nullptr for no reply
//
// ─── MATCHING RULES ──────────────────────────────────────────────────────────
//
//   The dispatcher does a prefix match.
//   "SOUR:VOLT" matches both "SOUR:VOLT?" and "SOUR:VOLT 3.3".
//   Your handler receives the full string so it can distinguish the two.
//
// ─── RESPONSE CONVENTIONS (IEEE 488.2) ───────────────────────────────────────
//
//   Query response  →  return the value string, e.g. "3.300"
//   Set success     →  return nullptr (no serial reply) or "+0"
//   Error           →  call pushError() then return an error code string
//
// =============================================================================

// Signature every command handler must match
typedef const char* (*ScpiHandler)(const char* cmd);

// A single registry entry
struct ScpiCommand {
    const char* command;   // prefix to match (upper-case), e.g. "SOUR:VOLT"
    ScpiHandler handler;   // function called when this command is matched
    const char* helpText;  // one-line description shown by SYST:HELP?
};

// The registry table — defined in scpi_commands.cpp, terminated by {nullptr,...}
extern const ScpiCommand g_scpiRegistry[];

// Dispatches cmd against g_scpiRegistry and writes any response to Serial.
// Called exclusively by task_scpi.cpp — do not call from other tasks.
void scpiDispatch(const char* cmd);

// Returns the number of registered commands (excludes the sentinel row)
size_t scpiCommandCount();
