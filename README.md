# STM32 Automotive Battery Management & Fault Monitor

A deterministic Finite State Machine (FSM) firmware prototype built on the **STM32 Nucleo-C031C6** in Embedded C to monitor battery pack health, detect electrical/thermal anomalies, and enforce hardware load-cutoff protection.

🔗 **Live Interactive Simulation:** [Run on Wokwi](https://wokwi.com/projects/482227586272505857)

## System Architecture & Features
- **Multi-Channel ADC Acquisition:** Continuously samples pack voltage (`A0`), load current (`A1`), and cell temperature (`A4`) using fixed-point integer scaling (millivolts, milliamps, tenths of °C) to fit within the 32 KB Flash constraint of the STM32C031C6 without floating-point overhead.
- **Deterministic 4-State FSM:** Transitions cleanly across `INIT`, `NORMAL`, `WARNING`, and `FAULT_SHUTDOWN` states.
- **Latched Fault Protection:** Immediately de-energizes the load relay (`D5`) on critical fault conditions (`V < 10.5V`, `I > 25.0A`, or `T > 60.0°C`) and locks the system until safe conditions are restored and a manual active-LOW reset (`D6`) is triggered.
- **Non-Blocking UART Telemetry:** Streams real-time sensor readings and state transitions at `115200 bps` every `500 ms` using `millis()` scheduling.

## Pinout Configuration
| Pin | Signal | Function |
| :--- | :--- | :--- |
| `A0` | `PIN_VOLT_ADC` | Simulated Pack Voltage (`0 – 15.0V`) |
| `A1` | `PIN_CURR_ADC` | Simulated Load Current (`0 – 30.0A`) |
| `A4` | `PIN_TEMP_ADC` | Simulated Cell Temperature (`0 – 80.0°C`) |
| `D2` | `LED_NORMAL` | System Healthy Indicator (Green) |
| `D3` | `LED_WARNING` | Threshold Warning Indicator (Yellow) |
| `D4` | `LED_FAULT` | Critical Fault Lockout Indicator (Red) |
| `D5` | `RELAY_LOAD_EN` | Load Contactor Control (`HIGH` = Connected) |
| `D6` | `BTN_RESET` | Manual Fault Reset (`INPUT_PULLUP`) |
