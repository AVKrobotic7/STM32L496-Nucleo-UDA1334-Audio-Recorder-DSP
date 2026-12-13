# STM32L496ZG-P (MB1312A) — Real-Time Audio DSP Workstation, 7-Band Spectrum Analyzer & USB WAV Recorder
* **Author:** **AVKROBOTICS**
* **Location:** Kyiv, Ukraine
* **Target Hardware Platform:** STMicroelectronics **NUCLEO-L496ZG-P (MB1312A)** (`STM32L496ZGT6`, ARM Cortex-M4F @ 70 MHz) + **UDA1334A (HW-936)** I2S Stereo DAC + **ILI9486** 480×320 8-Bit Parallel TFT Display
* **IDE & Toolchain:** STM32CubeIDE / STM32CubeMX (`STM32Cube_FW_L4_V1.18.2`, `arm-none-eabi-gcc`, CMSIS-RTOS v2 / FreeRTOS, FatFS)
* **Release Date:** December 12, 2026

A multitasking real-time digital audio processor, voice recorder, and spectrum analyzer built on the **STM32 NUCLEO-L496ZG-P (MB1312A)** board. The firmware samples an analog microphone preamplifier via **ADC1** (`16 kHz`, `12-bit`), applies real-time digital filtering (`HPF`, `LPF`, `50 Hz Notch`), outputs clean stereo audio over **SAI1 (I2S Philips)** to an external **UDA1334A (HW-936)** DAC, renders telemetry on an 8-bit parallel **ILI9486 (480×320)** TFT display, and records standard WAV files onto a **USB Flash Drive (FAT32)** using **RTC** timestamps (`AUD1004.WAV`) and on-demand USB VBUS power switching.

---

## 📸 Hardware Setup & UI Screenshots

### Hardware Prototype (NUCLEO-L496ZG-P + HW-936 + ILI9486 + USB OTG)
<p align="center">
  <img src="docs/board.jpg" width="600" alt="STM32L496ZG-P MB1312A Hardware Setup"/>
</p>

### 4 Display Operating Screens (ILI9486, 480×320)

<table>
  <tr>
    <td align="center">
      <img src="docs/screen1_live.jpg" width="300" alt="Screen 1: LIVE MIC"/><br/>
      <b>1. LIVE MIC PASSTHRU (Button 1)</b><br/>
      Real-time microphone-to-UDA1334 loopback with linear VU-meter
    </td>
    <td align="center">
      <img src="docs/screen2_rec.jpg" width="300" alt="Screen 2: USB RECORD"/><br/>
      <b>2. STREAM RECORD (Button 2)</b><br/>
      On-demand USB WAV recording with countdown & FatFS event logger
    </td>
  </tr>
  <tr>
    <td align="center">
      <img src="docs/screen3_play.jpg" width="300" alt="Screen 3: WAVE PLAYER"/><br/>
      <b>3. WAVE PLAYER (Button 3)</b><br/>
      External FAT32 WAV playback interface
    </td>
    <td align="center">
      <img src="docs/screen4_spec.jpg" width="300" alt="Screen 4: 7-BAND ANALYSER"/><br/>
      <b>4. 7-BAND ANALYSER (Button 4)</b><br/>
      64-bit Goertzel 7-band spectrum analyzer (60 Hz – 4 kHz)
    </td>
  </tr>
</table>

---

## 🎛 Hardware Connections & Pinout (MB1312A)

### 1. External Control Pushbuttons (Internal Pull-Up to +3.3V, Active Low to GND)

| Button | STM32 Pin | GPIO Mode | System Action & Function |
| :--- | :--- | :--- | :--- |
| **BTN 1 (LIVE)** | `PE0` | `Input Pull-Up` | Switches to **LIVE MIC PASSTHRU** mode (headphone monitoring + linear VU-meter). Also stops active recording. |
| **BTN 2 (REC)** | `PE1` | `Input Pull-Up` | Starts **USB WAV Recording**: enables `+5V` VBUS (`PG6`), verifies drive readiness, runs 5s recording, and cuts USB power. |
| **BTN 3 (PLAY)** | `PE2` | `Input Pull-Up` | Switches UI to **WAVE PLAYER** mode. |
| **BTN 4 (SPEC)** | `PE3` | `Input Pull-Up` | Switches UI to the **7-Band Spectrum Analyzer** (`60, 125, 250, 500, 1K, 2K, 4K` Hz). |
| **USER (B1)** | `PC13` | `EXTI13` (Onboard) | Cycles through digital DSP filters (`0: BYPASS` → `1: HPF 300Hz` → `2: LPF` → `3: HPF + NOTCH 50Hz`). |

---

### 2. Diagnostic LEDs (6 External LEDs + Onboard Status LEDs)

| LED | STM32 Pin | Type | Status & Diagnostic Function |
| :--- | :--- | :--- | :--- |
| **LED 1 (SYS)** | `PE11` | External (`Output PP`) | Lights up after FreeRTOS scheduler boot and `StartDefaultTask` initialization. |
| **LED 2 (AUDIO)** | `PE12` | External (`Output PP`) | Indicates `StartAudioTask` execution. |
| **LED 3 (DISP)** | `PE13` | External (`Output PP`) | Indicates `StartGraphicsTask` UI rendering activity. |
| **LED 4 (KEY)** | `PE14` | External (`Output PP`) | Indicates `StartButtonTask` keypad scanner activity. |
| **LED 5 (PING)** | `PE15` | External (`Output PP`) | Toggles on `HAL_ADC_ConvHalfCpltCallback` (Ping buffer ready). |
| **LED 6 (PONG)** | `PB11` | External (`Output PP`) | Toggles on `HAL_ADC_ConvCpltCallback` (Pong buffer ready). |
| **LD3 (RED)** | `PB14` | Onboard LED | Toggles synchronously with ADC Ping-Pong DMA interrupts to verify real-time ISR health. |
| **LD8 (USB PWR)** | `PG6` | Onboard LED | Lights up when **+5V VBUS** power is applied to the USB User port (`CN13`) during recording. |

---

### 3. HW-936 (UDA1334A) I2S DAC Wiring to SAI1

> **Hardware Note:** Leave `SFOR1` and `SFOR0` on the HW-936 board **unconnected (floating)** — do not tie them to `GND`, as the board defaults to standard **I2S Philips** framing.

| HW-936 Pin | STM32L496 Pin | Peripheral / Signal Description |
| :--- | :--- | :--- |
| **VIN** | `3V3` | 3.3V Power Supply (strictly 3.3V) |
| **GND** | `GND` | Common Ground |
| **WSEL (LRCK)** | `PE4` | `SAI1_FS_A` — Left/Right Word Select (`16 kHz`) |
| **BCLK** | `PE5` | `SAI1_SCK_A` — Serial Bit Clock (`512 kHz`) |
| **DIN** | `PE6` | `SAI1_SD_A` — 16-bit Stereo Serial Audio Data |
| **SYSCLK / CLK** | `PB8` | `SAI1_MCLK_A` — Master System Clock (`4.096 MHz` = `256 × Fs`) |

---

### 4. ILI9486 TFT Display (480×320, 8-Bit Parallel) & Analog Microphone

* **Analog Microphone + Preamplifier:** Output wired to **`PA0` (`ADC1_IN5`)**, powered by `3V3` and `GND`.
* **Display Data Bus (8-bit):** `PD0..PD7` (`D0..D7`).
* **Display Control Lines:** `PC0` (`RS / DC`), `PC1` (`WR`), `PC2` (`RD` tied to `3V3`), `PC3` (`CS`), `PC4` (`RST`).
* **USB OTG FS (`CN13` on MB1312A):** `PA11` (`DM`), `PA12` (`DP`), `PG6` (`USB_PowerSwitchOn`), `PG5` (`OverCurrent`).
---

## ⚙️ STM32CubeMX Configuration (`.ioc`)

1. **System Core → RCC & PWR:**
   * `LSE`: `Crystal/Ceramic Resonator` (`32.768 kHz` for accurate RTC timekeeping), `LSI`: `Enabled`.
   * Isolated `VDDIO2` domain enabled via `HAL_PWREx_EnableVddIO2()` to power `GPIOG` (`PG6` USB VBUS control).
2. **Clock Configuration:**
   * **HCLK:** `70 MHz` (from `4 MHz` MSI via main PLL: `PLLM = 1`, `PLLN = 35`, `PLLR = 2`).
   * **PLLSAI1:** `PLLN = 48`, `PLLQ = 4` (`48 MHz` for `USB_OTG_FS`), `PLLR = 4` (`ADC1` kernel clock).
   * **PLLSAI2:** `PLLN = 33`, `PLLP = 4` (`SAI1` audio clock).
   * **RTC Clock Mux:** `LSE` (`32.768 kHz`).
3. **Analog → ADC1 & Timers → TIM2:**
   * `ADC1`: Channel `IN5` (`PA0`), `12-bit` resolution, triggered by `TIM2_TRGO`, sampling time `47.5 Cycles`, `DMA Continuous Requests = Enabled` (`DMA1 Channel 1`, `Circular`, `Half Word`).
   * `TIM2`: `Prescaler = 0`, `Period = 4374` (`70 MHz / 4375 = 16,000 Hz` exact audio sample rate).
4. **Multimedia → SAI1 (Block A):**
   * `Audio Mode`: `Master TX`, `Protocol`: `I2S Standard (Philips)`, `Data Size`: `16 bits`, `Stereo Mode`, `Audio Frequency`: `16 KHz`, `Master Clock Output`: `Enabled` (`PB8`).
   * `DMA`: `DMA2 Channel 1`, `Circular`, `Half Word`, `Priority = High`.
5. **Connectivity → USB_OTG_FS & Middleware → USB_HOST:**
   * `Mode`: `Host_Only`, `Sof_enable = ENABLE` (essential for USB Host stack millisecond timeout counters), `Host_channels = 12`.
   * `Class`: `Mass Storage Host Class (MSC)`, `USBH_USE_OS = 1`, `USBH_PROCESS_PRIO = osPriorityAboveNormal`, `USBH_PROCESS_STACK_SIZE = 1024`.
6. **Middleware → FATFS:**
   * `Mode`: `USB Disk`, `_FS_REENTRANT = 1`, `_MAX_SS = 4096`.
7. **Timers → RTC:**
   * `Activate Clock Source` + `Activate Calendar` (24-hour format, linked to FatFS `get_fattime()`).

---

## 🧠 Software Architecture & FreeRTOS Analysis

The firmware is architected into **four priority-scheduled FreeRTOS tasks** and two circular DMA engines to guarantee deterministic real-time audio without UI or USB blocking:

1. **`StartAudioTask` (`osPriorityNormal`, 16 KB Stack) — Audio DSP Engine & Streaming WAV Recorder (`AudioTask.c`)**
   * Manages dual Ping-Pong circular buffers (`adc_dma_buffer[1024]` → `sai_dma_buffer[2048]`).
   * Inside `HalfCplt` and `Cplt` callbacks, removes the 12-bit DC bias (`raw_val = adc - 2048`), applies a phase-continuous signed high-pass filter (`clean_ac`) to eliminate 300 Hz preamp hum and buffer boundary clicks, and scales samples (`×14`) to signed 16-bit stereo (`±30000`).
   * **On-Demand USB Power Management:** During normal `LIVE` operation, USB VBUS power (`PG6`) remains OFF to eliminate power rail noise and bus overhead. When **Button 2** is pressed, the task enables `+5V` (`MX_DriverVbusFS(1)`), waits 1.5s for flash drive enumeration, mounts FAT32, creates an RTC-named file (`AUD1004.WAV`), streams 5 seconds of audio in **2048-byte chunks** synchronized via binary semaphore `hAudioDmaSem`, writes the final 44-byte RIFF header, unmounts the drive, and **cuts USB power**.

2. **`StartDefaultTask` (`osPriorityAboveNormal`, 4 KB Stack) — Independent USB Power Watchdog (`freertos.c`)**
   * Monitors active USB recording duration at the OS level. If a slow flash drive stalls beyond `7.5 seconds`, this task forcibly cuts `+5V` power on `PG6` (`MX_DriverVbusFS(0)`) to unblock the USB stack immediately.

3. **`StartGraphicsTask` (`osPriorityBelowNormal`, 8 KB Stack) — ILI9486 UI & 7-Band Spectrum Analyzer (`GraphicsTask.c`)**
   * Uses differential bar rendering (drawing only delta pixels between frames) for flicker-free VU-meters and spectrum bars.
   * Displays the live `LSE`-driven **RTC clock** (`HH:MM:SS`), real-time `FatLogger` event console (`-> f_mount`, `-> DISK OK`, `-> f_open`, `-> f_close`), and a **64-bit integer Goertzel 7-band spectrum analyzer** (`60, 125, 250, 500, 1K, 2K, 4K` Hz) with Bartlett windowing (`audio_analyzer.c`).

4. **`StartButtonTask` (`osPriorityNormal`, 1 KB Stack) — Keypad Debouncer (`keypad_task.c`)**
   * Scans external pushbuttons `PE0..PE3` with software debouncing and dispatches screen events via `hButtonQueueHandle`.

---

## 📊 System Data-Flow Diagram (Mermaid)

```mermaid
flowchart TD
    subgraph Hardware ["Hardware Layer (NUCLEO-L496ZG-P MB1312A)"]
        MIC["Analog Microphone<br/>+ Preamplifier (PA0)"]
        BTN["Control Buttons<br/>PE0..PE3 + PC13 (EXTI)"]
        RTC["Real-Time Clock<br/>RTC (LSE 32.768 kHz)"]
        DAC["UDA1334A DAC (HW-936)<br/>SAI1 (PE4, PE5, PE6, PB8)"]
        USB["USB OTG FS (CN13)<br/>VBUS Switch PG6 (LD8)"]
        LCD["ILI9486 TFT Display<br/>480x320 (8-bit PD0..PD7)"]
    end

    subgraph DMA ["Direct Memory Access (DMA)"]
        DMA_ADC["DMA1 Ch1 (TIM2 16 kHz)<br/>adc_dma_buffer (1024 x 16b)"]
        DMA_SAI["DMA2 Ch1 (I2S Philips)<br/>sai_dma_buffer (2048 x 16b)"]
    end

    subgraph RTOS ["FreeRTOS Tasks (CMSIS-RTOS v2)"]
        T_AUDIO["StartAudioTask (Normal)<br/>HPF + Ping-Pong + WAV Rec"]
        T_WDG["StartDefaultTask (AboveNormal)<br/>USB Power Watchdog (7.5s)"]
        T_DISP["StartGraphicsTask (BelowNormal)<br/>UI + Goertzel 7-Band FFT"]
        T_KEY["StartButtonTask (Normal)<br/>Debounce PE0..PE3"]
        SEM(("hAudioDmaSem<br/>(Binary Sem)"))
        Q_BTN[("hButtonQueueHandle")]
    end

    MIC -->|"ADC1_IN5"| DMA_ADC
    DMA_ADC -->|"Half/Cplt IRQ"| T_AUDIO
    T_AUDIO -->|"16-bit Stereo"| DMA_SAI
    DMA_SAI -->|"I2S Philips"| DAC
    T_AUDIO -->|"2048 B Chunks"| SEM
    SEM -->|"FatFS f_write"| USB
    RTC -->|"AUDhhmm.WAV"| T_AUDIO
    T_WDG -->|"PG6 Power Cut"| USB
    BTN --> T_KEY
    T_KEY -->|"Msg"| Q_BTN
    Q_BTN --> T_DISP
    DMA_ADC -->|"512 Samples"| T_DISP
    RTC -->|"HH:MM:SS"| T_DISP
    T_DISP -->|"8-bit Bus"| LCD
```

---

## 🚀 Quick Start & Operation

1. Connect headphones to the **HW-936 (UDA1334A)** audio jack and power the Nucleo board via the **ST-LINK (`CN1`)** Mini-USB port.
2. Insert a **FAT32**-formatted USB flash drive (up to 32 GB) via an OTG adapter into the **USB User (`CN13`)** port. *(Note: `LD8` stays off in standby mode — power is switched on automatically only during recording).*
3. Use the pushbuttons to switch modes:
   * **Button 1 (`PE0`)** — `LIVE MIC PASSTHRU` mode (real-time audio monitoring + VU-meter).
   * **Button 2 (`PE1`)** — Starts 5-second USB WAV recording (`AUDhhmm.WAV`), displays countdown and FatFS logs, and automatically shuts off USB power upon completion.
   * **Button 4 (`PE3`)** — Opens the **7-Band Spectrum Analyzer** (`60 Hz` – `4 kHz`).
   * **Blue User Button (`PC13`)** — Cycles digital audio filters (`BYPASS` / `HPF 300Hz` / `LPF` / `HPF + NOTCH 50Hz`).

## 📜 License & Credits

Developed by **AVKROBOTICS** — Kyiv, Ukraine, 2026.
