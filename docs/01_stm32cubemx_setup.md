# 01 - Setup Proyek STM32CubeMX (`node1.ioc`)

Panduan langkah demi langkah konfigurasi `firmware/stm32wle5/node1.ioc` pada **STM32CubeMX** agar proyek `node1` dapat direplikasi dari nol atau ditinjau sebelum regenerasi kode.

## Lingkungan & Target Perangkat

- **STM32CubeMX:** `6.18.1` (`MxDb.Version=DB.6.0.181`)
- **Firmware Package:** `STM32Cube FW_WL V1.6.0`
- **MCU:** `STM32WLE5CCU6` (`STM32WLE5CCUx`, package `UFQFPN48`, family `STM32WL`)
- **Board:** `custom`
- **Nama Proyek:** `node1` (`node1.ioc`)

## 1. Membuat Proyek Baru

1. Buka **STM32CubeMX** lalu pilih **MCU/MPU Selector**.
2. Pilih part number **`STM32WLE5CCU6`** (package `UFQFPN48`).
3. Mulai proyek baru (tidak memakai preset board ST karena `board=custom`).

## 2. Pinout & Configuration

Seluruh 12 item yang tersimpan di `node1.ioc` berupa *virtual peripheral* (`VP_*`). Berikut urutan pengaktifan menu pada panel kiri **Pinout & Configuration**:

### 2.1 System Core (`SYS`, `RCC`, `NVIC`)

- **`SYS`:** Timebase Source = **`SysTick`** (pengaturan *Debug* SWD tidak diaktifkan di `.ioc`).
- **`RCC`:** Atur `LSE` sesuai rangkaian hardware (`Crystal/Ceramic Resonator 32.768 kHz` bila menggunakan kristal LSE eksternal).
  - *Catatan sinkronisasi `.ioc`:* `node1.ioc` di repository hanya memuat 12 item `VP_*` tanpa pemetaan pin `PC14`/`PC15` (mencatat `RCC.LSE_VALUE=32768`, `RCC.HSE_VALUE=8000000`, `RCC.HSI_VALUE=16000000`). Periksa kembali `Core/Src/main.c` (`SystemClock_Config()`) dan tangkapan layar di bawah jika meregenerasi `.ioc`.
- **`NVIC`:** Priority Group = **`NVIC_PRIORITYGROUP_4`**, `ForceEnableDMAVector=true`, `SysTick_IRQn` preemption priority `15` (subpriority `0`).

![Konfigurasi RCC](images/rcc_setup.png)

### 2.2 Timers -> `RTC`

- Centang **Activate Clock Source** / `RTC_Enabled`.
- Centang **Activate Calendar** (`RTC_Calendar`).
- Set **Alarm A** = **`Internal Alarm A`** (`RTC_ALARM_A`).

![Konfigurasi RTC](images/rtc_setup.png)

### 2.3 Security -> `RNG`

- Set **`RNG`** = **Activated**.

![Konfigurasi RNG](images/rng_security_setup.png)

### 2.4 Connectivity -> `SUBGHZ`

- Set **`SUBGHZ`** = **Activated**.

![Konfigurasi SUBGHZ](images/subghz_setup.png)

### 2.5 Utilities

Item berikut berstatus **Enabled** di `node1.ioc`:

- `ADV_TRACE`
- `MISC`
- `SEQUENCER`
- `TIMER`
- `TINY_LPM`

## 3. Middleware and Software -> `LORAWAN`

Centang **Enabled** pada `LORAWAN`, lalu sesuaikan ketiga tab berikut:

### 3.1 Tab `LoRaWAN application`

| Parameter | Nilai | Keterangan |
| :--- | :--- | :--- |
| Application | **`End Node LBM skeleton`** | Menggunakan stack LoRa Basics Modem (`smtc_modem_*`) |
| Active region | **`LORAMAC_REGION_AS923_GRP1`** | Tersimpan di `node1.ioc` |
| Disable Low Power Mode | **Dicentang** (`true`) | Untuk *bring-up* & debug awal (`LOW_POWER_DISABLE = 1` di `sys_conf.h`) |
| Probes Lines | **Dimatikan** (`false`) | `Activate_DEBUG_LINE=false` di `node1.ioc` |

![Konfigurasi Aplikasi LoRaWAN](images/lorawan_app_setup.png)

### 3.2 Tab `LoRaWAN middleware`

| Parameter | Nilai | Keterangan |
| :--- | :--- | :--- |
| Region | **Centang hanya Region Asia (`freq: 923`)** | `REGION_EU868=false`, `REGION_US915=false` |
| Radio driver | **`UserBoard`** | Driver board kustom di `LoRaWAN/Target/radio_board_if.*` |
| TCXO support | **`false`** | Untuk modul E77 kristal pasif (`IS_TCXO_SUPPORTED = 0U`) |
| TX RFO | **`CONF_RFO_LP_HP`** *(lihat catatan)* | *Catatan:* file `LoRaWAN/Target/radio_board_if.h` di repo saat ini mendefinisikan `RBI_CONF_RFO_HP` |

*(Jika membutuhkan daya TX khusus atau revisi modul E77 berbeda, periksa `LoRaWAN/Target/radio_board_if.h` dan `radio_board_if.c` -- rincian ada di `02_stm32cubeide_workflow.md`.)*

![Konfigurasi Middleware LoRaWAN](images/lorawan_middleware_setup.png)

### 3.3 Tab `Platform Settings`

- **`RTC`:** **Dicentang** (wajib).
- **`USART` / `LPUART` untuk log:** **Dicentang** (opsional).
  - *Catatan sinkronisasi `.ioc`:* `node1.ioc` tidak memetakan pin `USART1`, `USART2`, `LPUART1`, maupun `GPIO` secara eksplisit. Pada proyek `node1`, **`USART2` (`PA2`/`PA3`)** dan `USART2_IRQHandler` dikonfigurasi di luar `.ioc` (`Core/Inc/main.h`, `Core/Inc/stm32wlxx_it.h`, dan `Core/Src/usart_if.c`), sementara `APP_LOG_ENABLED = 1` di `Core/Inc/sys_conf.h`.

## 4. Clock Configuration

Langkah pengaturan pada tab **Clock Configuration**:

- **LSE:** `Crystal/Ceramic Resonator` (`32.768 kHz`)
- **RTC clock mux:** **`LSE`**
- **SYSCLK:** **`MSI` = `48 MHz` (`48000 kHz`)** (`RCC_MSIRANGE_11`)

Nilai frekuensi aktif yang tercatat di `node1.ioc`:

- **SYSCLK, HCLK, HCLK3, AHB:** **48 MHz**
- **APB1, APB2, APB3 (termasuk Timer):** **48 MHz**
- **Cortex / FCLK Cortex:** **48 MHz**
- **Peripheral (`USART1`, `USART2`, `LPUART1`, `I2C1`-`3`, `LPTIM1`-`3`, `PWR`):** **48 MHz**
- **Nilai frekuensi yang perlu diverifikasi terhadap screenshot:** `node1.ioc` mencatat `RCC.RNGFreq_Value=32000` dan `RCC.LSCOPinFreq_Value=32000` (32 kHz), serta `RCC.LSE_VALUE=32768`.
- **HSE untuk radio:** inisialisasi HSE kristal pasif (`PB0` mode analog, `VDDTCXO` nonaktif) dilakukan manual oleh `HSE_Init()` di `Core/Src/main.c` -- lihat `02_stm32cubeide_workflow.md`.

![Konfigurasi Clock 48 MHz](images/clock_configuration_setup.png)

## 5. Project Manager

Tab **Project**:

- **Project Name:** `node1`
- **Toolchain / IDE:** ganti dari **`EWARM V9.20`** ke **`STM32CubeIDE`** (`Compiler/Linker`: `GCC`, `CompilerOptimize=6`)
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

![Konfigurasi Project Manager](images/project_manager_setup.png)

## 6. Generate Code & Peringatan Regenerasi

1. Simpan `node1.ioc`, pastikan **Toolchain/IDE** sudah **`STM32CubeIDE`** (bukan `EWARM V9.20`), lalu klik **Generate Code**.
2. Karena **`KeepUserCode=true`** aktif, kode kustom hanya aman jika berada di dalam blok `/* USER CODE BEGIN ... */` dan `/* USER CODE END ... */`.
3. Karena **`DeletePrevious=true`** aktif dan `USART2`/`GPIO` tidak dideklarasikan di `node1.ioc`, **commit atau backup perubahan Git terlebih dahulu** sebelum menekan ulang **Generate Code**, lalu periksa `git diff` agar konfigurasi manual (`Core/Inc/main.h`, `Core/Inc/stm32wlxx_it.h`, `Core/Src/usart_if.c`, `LoRaWAN/Target/radio_board_if.*`) dan `LoRaWAN/App/se-identity.h` tidak ikut tertimpa.
4. Lanjutkan ke [02_stm32cubeide_workflow.md](02_stm32cubeide_workflow.md) untuk import proyek, pengisian kredensial `se-identity.h`, *build*, dan *flashing*.
