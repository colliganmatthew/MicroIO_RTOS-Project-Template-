#include <Arduino.h>
#include <Wire.h>
#include "config.h"
#include "shared_state.h"
#include "tasks/task_serial.h"
#include "tasks/task_scpi.h"
#include "tasks/task_display.h"
#include "tasks/task_error.h"
#include "tasks/task_memory.h"

// g_display is defined in task_display.cpp — declared extern so main can pass
// it to g_display.begin() during the self-test before the task starts.
extern Adafruit_SSD1306 g_display;

// =============================================================================
// setup()
//
// Execution order:
//   1. Serial + I2C hardware init
//   2. sharedStateInit() — creates mutex and queues
//   3. Optional self-tests (RUN_SELF_TESTS in config.h)
//   4. Start all FreeRTOS tasks
//
// After setup() returns, loop() runs as a low-priority FreeRTOS task.
// All real work happens in the pinned tasks.
// =============================================================================
void setup() {
    Serial.begin(SERIAL_BAUD);
    delay(300); // small delay lets the serial monitor connect before output

    Serial.println("\n========================================");
    Serial.println(" ESP32 FreeRTOS Template");
    Serial.println(" Customize: src/scpi_commands.cpp");
    Serial.println(" Config:    src/config.h");
    Serial.println("========================================\n");

    // Initialise I2C bus (default SDA=21, SCL=22 on most ESP32 boards)
    Wire.begin();

    // Create mutex and queues — must happen before any task or test that
    // touches shared state or calls pushError()
    sharedStateInit();

    // ── Self-tests ─────────────────────────────────────────────────────────
    // Each test exercises its subsystem synchronously and prints PASS/FAIL.
    // taskDisplaySelfTest() also calls g_display.begin(), so it must run
    // before taskDisplayStart().
    // Disable all tests by setting RUN_SELF_TESTS 0 in config.h.
#if RUN_SELF_TESTS
    Serial.println("=== Self-tests ===");
    taskDisplaySelfTest();  // init OLED + splash screen
    taskSerialSelfTest();   // queue round-trip
    taskScpiSelfTest();     // command dispatch + state assertions
    taskMemorySelfTest();   // heap stats report
    taskErrorSelfTest();    // error queue push/drain
    Serial.println("=== Self-tests complete ===\n");
#else
    // When tests are disabled, still need to initialise the display
    if (!g_display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
        Serial.println("[Main] WARNING: OLED not found — display task will run without hardware");
        pushError(ErrorSeverity::WARNING, "OLED not found at startup");
    }
#endif

    // ── Start FreeRTOS tasks ───────────────────────────────────────────────
    // Core 0 — comms
    taskSerialStart();   // priority 4: reads UART, assembles lines
    taskScpiStart();     // priority 3: dispatches commands from queue
    taskMemoryStart();   // priority 2: heap watchdog

    // Core 1 — application
    taskDisplayStart();  // priority 2: OLED refresh
    taskErrorStart();    // priority 1: error queue consumer

    Serial.println("[Main] All tasks started");
    Serial.println("[Main] Send SCPI commands over serial. Try: SYST:HELP?\n");
}

// =============================================================================
// loop()
//
// Intentionally empty — all work is done in pinned FreeRTOS tasks.
// The 1-second delay yields CPU to the idle task, which handles watchdog
// feeding and other housekeeping.
// =============================================================================
void loop() {
    vTaskDelay(pdMS_TO_TICKS(1000));
}
