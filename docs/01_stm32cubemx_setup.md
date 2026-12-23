# 01 - Setup Proyek STM32CubeMX (`node1.ioc`)

Panduan ini merangkum konfigurasi `firmware/stm32wle5/node1.ioc` agar proyek `node1` dapat dibuat ulang dari nol atau ditinjau sebelum melakukan regenerasi kode.

## Lingkungan & Target Perangkat

- **STM32CubeMX:** `6.18.1` (`MxDb.Version=DB.6.0.181`)
- **Firmware Package:** `STM32Cube FW_WL V1.6.0`
- **MCU:** `STM32WLE5CCU6` (`STM32WLE5CCUx`, package `UFQFPN48`, family `STM32WL`)
- **Board:** `custom`
- **Nama Proyek:** `node1` (`node1.ioc`)

## 1. Membuat Proyek Baru

1. Buka **STM32CubeMX** lalu buat proyek baru melalui **MCU/MPU Selector**.
2. Cari dan pilih part number **`STM32WLE5CCU6`** (package `UFQFPN48`).
3. Mulai proyek (tidak memakai preset board ST karena `board=custom`).

## 2. Konfigurasi Pinout & Peripherals

Seluruh 12 item yang diaktifkan di `node1.ioc` adalah *virtual peripheral* (`VP_*`):

| Kategori | Peripheral | Konfigurasi di `node1.ioc` |
| :--- | :--- | :--- |
| System Core | `SYS` | Timebase Source: **`SysTick`** (pengaturan *Debug* tidak diaktifkan di `.ioc`) |
| System Core | `NVIC` | Priority Group: **`NVIC_PRIORITYGROUP_4`**, `ForceEnableDMAVector=true`, `SysTick_IRQn` preemption priority `15` (subpriority `0`) |
| Timers | `RTC` | **Activated**, **Calendar** aktif, **Alarm A** = `Internal Alarm` (`RTC_ALARM_A`) |
| Security | `RNG` | **Activated** |
| Connectivity | `SUBGHZ` | **Activated** |
| Utilities | `ADV_TRACE` | **Enabled** |
| Utilities | `MISC` | **Enabled** |
| Utilities | `SEQUENCER` | **Enabled** |
| Utilities | `TIMER` | **Enabled** |
| Utilities | `TINY_LPM` | **Enabled** |
| Middleware | `LORAWAN` | **Enabled** (rincian parameter di bawah) |

> **Penting:** `node1.ioc` **tidak** memetakan pin `USART1`, `USART2`, `LPUART1`, `GPIO`, maupun kristal eksternal secara eksplisit. Jika `node1` menggunakan UART (mis. komunikasi dengan ESP32-C6 / log serial) atau pin RF switch modul E77, konfigurasinya dikelola manual di kode sumber dan dirinci pada `02_stm32cubeide_workflow.md`.

## 3. Parameter Middleware `LORAWAN`

Parameter yang tersimpan eksplisit di `node1.ioc`:

- **`ACTIVE_REGION`:** `LORAMAC_REGION_AS923_GRP1`
- **`LOW_POWER_DISABLE`:** `true`
- **`Activate_DEBUG_LINE`:** `false`
- **`REGION_EU868`:** `false`
- **`REGION_US915`:** `false`

Pengaturan LoRaWAN lainnya (seperti versi stack `1.0.4`, mode aktivasi OTAA, class, duty cycle, serta `radio_board_if` / TCXO / DCDC / RF switch) berada di file header/source `LoRaWAN/App/`, `LoRaWAN/Target/`, dan `Core/Inc/` — lihat `02_stm32cubeide_workflow.md` dan `../firmware/stm32wle5/CHIRPSTACK.md`.

## 4. Clock Configuration

Nilai frekuensi aktif di `node1.ioc`:

- **MSI Range:** `RCC_MSIRANGE_11` (**48 MHz**)
- **SYSCLK, HCLK, HCLK3, AHB:** **48 MHz**
- **APB1, APB2, APB3 (termasuk Timer):** **48 MHz**
- **Cortex / FCLK Cortex:** **48 MHz**
- **Bus peripheral (`USART1`, `USART2`, `LPUART1`, `I2C1`-`3`, `LPTIM1`-`3`, `PWR`):** **48 MHz**
- **RNG & LSCO:** **32 kHz** (`32000`)
- **Nilai referensi osilator tersimpan:** `HSE_VALUE = 8 MHz`, `HSI_VALUE = 16 MHz`, `LSE_VALUE = 32768 Hz`

*(Sumber oscillator/mux aktual pada `SystemClock_Config()` dan penggunaan TCXO/crystal akan dirinci di `02_stm32cubeide_workflow.md` berdasarkan `Core/Src/main.c`.)*

## 5. Project Manager

Tab **Project**:

- **Project Name:** `node1`
- **Toolchain / IDE:** `STM32CubeIDE` (`Compiler/Linker`: `GCC`, `CompilerOptimize=6`)
- **Generate Under Root:** **Dicentang** (`UnderRoot=true`)
- **Minimum Heap Size:** `0x200`
- **Minimum Stack Size:** `0x400`
- **Use Default Firmware Location:** **Dicentang** (`DefaultFWLocation=true`)
- **Firmware Package Name and Version:** `STM32Cube FW_WL V1.6.0`

Tab **Code Generator**:

- **STM32Cube MCU packages and embedded software packs:** *Copy only the necessary library files* (`LibraryCopy=1`)
- **Generate peripheral initialization as a pair of `.c/.h` files per peripheral:** **Tidak dicentang** (`CoupleFile=false`)
- **Keep User Code when re-generating:** **Dicentang** (`KeepUserCode=true`)
- **Delete previously generated files when not re-generated:** **Dicentang** (`DeletePrevious=true`)
- **Set all free pins as analog:** **Tidak dicentang** (`FreePins=false`)
- **Enable Full Assert:** **Tidak dicentang** (`HalAssertFull=false`)

Tab **Advanced Settings** (urutan inisialisasi tercatat di `node1.ioc`):

1. `SystemClock_Config` (`RCC`)
2. `MX_RNG_Init` (`RNG`)
3. `MX_RTC_Init` (`RTC`)
4. `MX_SUBGHZ_Init` (`SUBGHZ` - flag pemanggilan di `main.c` disesuaikan dengan stack LoRaWAN)
5. `MX_LoRaWAN_Init` (`LORAWAN`)

## 6. Generate Code & Peringatan Regenerasi

1. Simpan `node1.ioc` lalu klik **Generate Code**.
2. Karena opsi **`KeepUserCode=true`** aktif, kode kustom hanya aman jika berada di dalam blok `/* USER CODE BEGIN ... */` dan `/* USER CODE END ... */`.
3. Karena **`DeletePrevious=true`** aktif dan `USART`/`GPIO` tidak dideklarasikan di `node1.ioc`, **commit/backup perubahan Git terlebih dahulu** sebelum menekan ulang **Generate Code**, lalu periksa `git diff` agar inisialisasi manual dan `LoRaWAN/App/se-identity.h` tidak ikut tertimpa.
