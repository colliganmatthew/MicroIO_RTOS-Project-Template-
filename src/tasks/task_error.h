#pragma once

// =============================================================================
// task_error.h — error handler task (Core 1, Priority 1)
//
// Consumes ErrorEvent items from g_errorQueue. Any task or ISR-safe helper
// can push events via pushError() in shared_state.h.
//
// Severity routing:
//   INFO     — print to serial only
//   WARNING  — print to serial, update lastScpiError
//   FAULT    — print, update lastScpiError, set systemOk = false
//   CRITICAL — FAULT actions + disable output + suspend self (halt)
// =============================================================================

// Starts the error handler task. Call once from setup().
void taskErrorStart();

// Self-test: pushes synthetic events and verifies they appear in the queue.
void taskErrorSelfTest();
