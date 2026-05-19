#pragma once

// =============================================================================
// task_serial.h — serial comms task (Core 0, Priority 4)
//
// Reads UART characters from Serial, assembles complete lines, and pushes
// them onto g_serialQueue for the SCPI handler task to consume.
//
// Characters are upper-cased on ingestion so SCPI matching is case-insensitive.
// Lines longer than SERIAL_LINE_MAX are silently truncated.
// =============================================================================

// Starts the serial comms task. Call once from setup().
void taskSerialStart();

// Self-test: verifies the serial queue is operational by pushing and
// retrieving a synthetic command line.
void taskSerialSelfTest();
