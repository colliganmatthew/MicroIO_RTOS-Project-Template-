# ESP32 FreeRTOS Template

A reusable PlatformIO project template for ESP32 applications using a custom
FreeRTOS multi-task architecture with mutex-protected shared state.

## Features

- Five pre-built tasks distributed across both ESP32 cores
- Generic SCPI command dispatcher — add new commands in one file only
- Mutex-protected shared state with RAII guard (`StateLock`)
- Error event queue with severity routing (INFO → CRITICAL)
- Memory watchdog with configurable thresholds
- Self-tests for every subsystem, run at startup

## Project structure

```
src/
├── main.cpp               Entry point — init and task launch
├── config.h               All tunables: pins, timings, stack sizes
├── shared_state.h/.cpp    Shared data struct, mutex, queues
├── scpi_commands.h        Registry interface (read-only)
├── scpi_commands.cpp      ← ADD NEW SCPI COMMANDS HERE
└── tasks/
    ├── task_serial        UART reader → queue (Core 0, Pri 4)
    ├── task_scpi          Command dispatcher (Core 0, Pri 3)
    ├── task_memory        Heap watchdog (Core 0, Pri 2)
    ├── task_display       OLED refresh (Core 1, Pri 2)
    └── task_error         Error queue consumer (Core 1, Pri 1)
```

## Adding a SCPI command

Open `src/scpi_commands.cpp` and:

1. Write a handler function:
```cpp
static const char* handleMyCmd(const char* cmd) {
    if (strchr(cmd, '?')) {
        // query
        return "some_value";
    }
    // set — parse parameter
    const char* p = cmd + strlen("MY:CMD");
    while (*p == ' ') p++;
    float val = atof(p);
    { StateLock lock; g_state.setpoint = val; }
    return nullptr;
}
```

2. Add a row to `g_scpiRegistry[]`:
```cpp
{ "MY:CMD", handleMyCmd, "Description shown by SYST:HELP?" },
```

No other files need to change.

## Built-in SCPI commands

| Command        | Description                              |
|----------------|------------------------------------------|
| `*IDN?`        | Returns instrument identification        |
| `*RST`         | Reset all state to defaults              |
| `MEAS:VOLT?`   | Query measurement voltage                |
| `SOUR:VOLT`    | Set/query output setpoint (0–30 V)       |
| `OUTP:STAT`    | Set/query output state: ON\|OFF          |
| `SYST:ERR?`    | Query and clear last error               |
| `SYST:HELP?`   | List all registered commands             |
| `MEM:FREE?`    | Query current free heap (bytes)          |
| `MEM:MIN?`     | Query minimum free heap since boot       |
| `TEST:ALL`     | Run built-in self-test                   |
| `UPTIME?`      | Query system uptime (ms)                 |

## Configuration

Edit `src/config.h` to change:
- OLED I2C address and dimensions
- Serial baud rate and line buffer size
- Task stack sizes and priorities
- Heap warning/critical thresholds
- Enable/disable startup self-tests (`RUN_SELF_TESTS`)

## Dependencies

```ini
lib_deps =
    adafruit/Adafruit SSD1306
    adafruit/Adafruit GFX Library
```

## Hardware

- ESP32 development board
- SSD1306 OLED (128×64, I2C on GPIO 21/22)
