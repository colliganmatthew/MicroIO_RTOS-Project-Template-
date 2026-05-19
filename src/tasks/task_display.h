#pragma once

// =============================================================================
// task_display.h — OLED display task (Core 1, Priority 2)
//
// Refreshes the SSD1306 OLED every DISPLAY_REFRESH_MS milliseconds.
// Snapshots shared state under a short mutex lock, then performs the
// slow I2C writes outside the lock to avoid blocking other tasks.
// =============================================================================

// Starts the OLED display task. Call once from setup().
void taskDisplayStart();

// Self-test: initialises the OLED and renders a startup splash screen.
// Must be called before taskDisplayStart() as it calls g_display.begin().
void taskDisplaySelfTest();
