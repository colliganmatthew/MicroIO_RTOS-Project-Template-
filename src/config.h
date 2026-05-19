#pragma once

// =============================================================================
// config.h — project-wide tunables
// Edit this file to adjust hardware pins, timings, and task parameters.
// =============================================================================

// OLED (I2C)
#define OLED_ADDRESS        0x3C
#define OLED_WIDTH          128
#define OLED_HEIGHT         64
#define OLED_RESET_PIN      -1      // -1 = share Arduino reset

// Serial
#define SERIAL_BAUD         115200
#define SERIAL_LINE_MAX     128     // max chars per SCPI command line

// Task refresh rates (ms)
#define DISPLAY_REFRESH_MS  200
#define MEMORY_CHECK_MS     2000
#define ERROR_CHECK_MS      1000

// Memory thresholds
#define HEAP_WARN_BYTES     20480   // warn below 20 KB free heap
#define HEAP_CRIT_BYTES     8192    // critical below 8 KB

// Task stack sizes (bytes) — increase if you see stack overflow panics
#define STACK_SERIAL        2048
#define STACK_SCPI          4096
#define STACK_DISPLAY       4096
#define STACK_ERROR         2048
#define STACK_MEMORY        2048

// Task core assignments
#define CORE_COMMS          0       // serial + SCPI + memory on Core 0
#define CORE_APP            1       // display + error on Core 1

// Task priorities (higher = more urgent; keep serial highest)
#define PRI_SERIAL          4
#define PRI_SCPI            3
#define PRI_DISPLAY         2
#define PRI_MEMORY          2
#define PRI_ERROR           1

// Build flag: set to 1 to enable self-test output on startup
#define RUN_SELF_TESTS      1
