#pragma once

// =============================================================================
// task_scpi.h — SCPI handler task (Core 0, Priority 3)
//
// Blocks on g_serialQueue waiting for command lines assembled by the serial
// task. Each line is passed to scpiDispatch() in scpi_commands.cpp, which
// prefix-matches it against the command registry and calls the handler.
//
// This task is intentionally generic — it knows nothing about individual
// commands. All command logic lives in scpi_commands.cpp.
// =============================================================================

// Starts the SCPI handler task. Call once from setup().
void taskScpiStart();

// Self-test: exercises several commands directly against scpiDispatch(),
// then verifies the resulting shared state changes are correct.
void taskScpiSelfTest();
