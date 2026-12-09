# Single-Phase Induction Motor Inverter Firmware

Firmware for an STM32G491-based, three-leg inverter driving a single-phase induction motor. It uses scalar voltage-to-frequency (V/f) control for the main and auxiliary windings and monitors DC-link voltage and winding currents.

## Architecture

- **Hard real-time control.** TIM1 generates complementary PWM at approximately 10 kHz. Channel 4 triggers the ADC1 injected sequence through TRGO2. The ADC completion interrupt handles four differential measurements (DC-link voltage and the main, auxiliary, and neutral currents), checks for overcurrent, and updates the three PWM duty cycles. This loop runs outside the FreeRTOS scheduler.
- **FreeRTOS tasks.** The UI task handles the encoder, Run/Stop button, and status LED. The OLED task sends a shared, mutex-protected framebuffer over SPI DMA. The debug task drains a log queue and sends messages over UART DMA. Task notifications signal DMA completion and input events. A FreeRTOS software timer puts the display to sleep after inactivity. The FRAM task is a placeholder for future I²C DMA requests.
- **Timing.** TIM6 provides the STM32 HAL time base, while SysTick drives FreeRTOS.

## Project layout

| File or directory | Responsibility |
| --- | --- |
| [`Core/Src/main.c`](Core/Src/main.c) | CubeMX startup, clock and peripheral initialization, and entry into the application. |
| [`Core/Src/app.c`](Core/Src/app.c) | Starts the application tasks, ADC acquisition, and the FreeRTOS scheduler. |
| [`Core/Src/callbacks.c`](Core/Src/callbacks.c) | Application interrupt callbacks for ADC samples, GPIO input, and DMA events. |
| [`Core/Src/inverter.c`](Core/Src/inverter.c) | Precharge and Run/Stop logic, frequency ramp, current RMS, overcurrent trip, and TIM1 duty updates. |
| [`Core/Src/scalar_pwm.c`](Core/Src/scalar_pwm.c) | V/f references and three-leg PWM modulation with common-mode offset. |
| [`Core/Src/ui.c`](Core/Src/ui.c) | Encoder polling, button debouncing, OLED data updates, and status LED. |
| [`Core/Src/oled.c`](Core/Src/oled.c) | SSD1309 setup, framebuffer rendering and transmission, and display sleep and wake. |
| [`Core/Src/debug_uart.c`](Core/Src/debug_uart.c) | Queued debug output over UART DMA. |
| [`Core/Src/fram.c`](Core/Src/fram.c) | FRAM task setup. |
| [`Core/Inc/`](Core/Inc) | Application headers, task notification bits, and `FreeRTOSConfig.h`. |
| [`falownik_1.ioc`](falownik_1.ioc) | STM32CubeMX configuration for the generated peripheral and interrupt code in `Core/`. |
| [`Drivers/`](Drivers), [`FreeRTOS/`](FreeRTOS), [`Lib/ssd1309/`](Lib/ssd1309) | STM32 HAL and CMSIS, the FreeRTOS kernel, and the LibDriver SSD1309 driver with the project's SPI DMA adapter. |
| [`CMakePresets.json`](CMakePresets.json), [`cmake/`](cmake) | Debug and Release presets, ARM GCC toolchain configuration, and CubeMX build integration. |

## Build

Install CMake 3.22 or later, Ninja, and the Arm GNU Toolchain (`arm-none-eabi-gcc`). Make sure they are on `PATH`. From the repository root, run these commands.

```sh
cmake --preset Debug
cmake --build --preset Debug
```

The build produces `build/Debug/falownik_1.elf` and prints a section size summary. Use `Release` in both commands for an optimized build in `build/Release/`.

## Third-party code

FreeRTOS and LibDriver SSD1309 use MIT licenses. Their notices are included in the [FreeRTOS sources](FreeRTOS/source/tasks.c) and the [SSD1309 license file](Lib/ssd1309/LICENSE). STM32 HAL and CMSIS carry their own license notices under [`Drivers/`](Drivers).
