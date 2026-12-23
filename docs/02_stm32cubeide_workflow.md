# 02 - Alur Kerja STM32CubeIDE (`node1`)

Panduan ini merangkum cara mengimpor proyek `firmware/stm32wle5/`, lokasi file konfigurasi utama, daftar konfigurasi manual di luar `node1.ioc`, alur data sensor UART ke LoRaWAN, serta proses *build*, *debug*, dan *flash*.

*(Untuk langkah pembuatan dan pengaturan `node1.ioc`, lihat [01_stm32cubemx_setup.md](01_stm32cubemx_setup.md).)*

## 1. Import Proyek ke STM32CubeIDE

1. Buka **STM32CubeIDE** lalu pilih **File -> Open Projects from File System...** (atau **Import -> General -> Existing Projects into Workspace**).
2. Pada bagian *Select root directory*, arahkan ke folder:
   `firmware/stm32wle5/`
3. Pastikan proyek **`node1`** tercentang. Biarkan opsi *Copy projects into workspace* **tidak dicentang** agar file tetap mengacu ke repository Git.
4. Klik **Finish**.

### 1.1 Lokasi Cepat File Konfigurasi Utama

| Kebutuhan | Path File (di dalam `firmware/stm32wle5/`) |
| :--- | :--- |
| Kredensial OTAA (`DevEUI`, `JoinEUI`, `AppKey`) | `LoRaWAN/App/se-identity.h` |
| Interval uplink (`APP_TX_DUTYCYCLE`) & `FPort` | `LoRaWAN/App/lora_app.h` |
| Logika uplink & format payload 9 byte | `LoRaWAN/App/lora_app.c` |
| Inisialisasi HSE, parser UART2, FIFO, & build/flash | `Core/Src/main.c` |
| Konfigurasi RF switch E77 (`PA6`/`PA7`), `TCXO`, `DCDC` | `LoRaWAN/Target/radio_board_if.h` & `.c` |

## 2. Pengisian Kredensial (`se-identity.h`)

File `LoRaWAN/App/se-identity.h` di repository berisi **nilai placeholder** agar proyek dapat langsung di-*compile* tanpa membocorkan kunci perangkat aktif.

Sebelum *flashing* ke node sungguhan, ubah nilai berikut (format byte *big-endian* tanpa `0x`, sesuai [firmware/stm32wle5/CHIRPSTACK.md](../firmware/stm32wle5/CHIRPSTACK.md)):

- `LORAWAN_DEVICE_EUI` (8 byte -- fallback ke UID MCU hanya terjadi jika semua nol)
- `LORAWAN_JOIN_EUI` (8 byte)
- `LORAWAN_APP_KEY` (16 byte -- *root key* OTAA untuk LoRaWAN 1.0.4)

> **Peringatan Git:** Karena `se-identity.h` ikut dilacak Git di repository ini, jangan menjalankan `git add` / `git commit` saat file tersebut sedang berisi kunci aktif. Gunakan salinan proyek kerja lokal terpisah untuk *flashing* perangkat lapangan.

![Lokasi file se-identity.h untuk kredensial OTAA](images/se_identify_config.png)

## 3. Ringkasan Konfigurasi Header Penting

Nilai aktif yang terkonfirmasi pada file header proyek:

| File | Makro | Nilai | Keterangan |
| :--- | :--- | :--- | :--- |
| `Core/Inc/sys_conf.h` | `VERBOSE_LEVEL` | `VLEVEL_M` | Level log aplikasi |
| `Core/Inc/sys_conf.h` | `APP_LOG_ENABLED` | `1` | Log `APP_LOG(...)` aktif |
| `Core/Inc/sys_conf.h` | `DEBUGGER_ENABLED` | `1` | Pin/fitur debug SWD dipertahankan |
| `Core/Inc/sys_conf.h` | `LOW_POWER_DISABLE` | `1` | Mode *low power* dimatikan (memudahkan debug & RX UART) |
| `LoRaWAN/App/lora_app.h` | `APP_TX_DUTYCYCLE` | `30` | Interval pengiriman uplink (30 detik) |
| `LoRaWAN/App/lora_app.h` | `LORAWAN_USER_APP_PORT` | `2` | `FPort` uplink data sensor |
| `LoRaWAN/Target/radio_board_if.h` | `RBI_CONF_RFO` | `RBI_CONF_RFO_HP` | Jalur TX *High Power* (hingga 22 dBm; cek bila di CubeMX disetel `CONF_RFO_LP_HP`) |
| `LoRaWAN/Target/radio_board_if.h` | `IS_TCXO_SUPPORTED` | `0U` | Tidak memakai TCXO (mode kristal pasif) |
| `LoRaWAN/Target/radio_board_if.h` | `IS_DCDC_SUPPORTED` | `1U` | Regulator DCDC internal diaktifkan |

**Lokasi pengaturan `APP_TX_DUTYCYCLE` dan `LORAWAN_USER_APP_PORT` (`LoRaWAN/App/lora_app.h`)**

![Lokasi konfigurasi duty cycle di lora_app.h](images/lora_app_dutycycle_config.png)

## 4. Modifikasi Manual di Luar `node1.ioc`

> **Peringatan Regenerasi CubeMX:** Selain blok `/* USER CODE ... */`, file `Core/Inc/main.h` (`MX_USART2_UART_Init`, `USART2_TX_Pin`/`USART2_RX_Pin`, `RF_TXEN_Pin`/`RF_RXEN_Pin`), `Core/Inc/stm32wlxx_it.h` (`USART2_IRQHandler`), dan `Core/Src/usart_if.c` (`huart2`) menyimpan konfigurasi yang tidak tercatat di `node1.ioc`. Selalu *commit/backup* sebelum menekan ulang **Generate Code** di STM32CubeMX, lalu bandingkan dengan `git diff`.

### 4.1 Pinout & Inisialisasi `USART2` (`main.h`, `stm32wlxx_it.h`, `usart_if.c`)

- **Pin UART2:** `PA2` (`USART2_TX_Pin`, `GPIOA`) dan `PA3` (`USART2_RX_Pin`, `GPIOA`).
- **Interrupt:** `USART2_IRQHandler(void)` dideklarasikan pada `Core/Inc/stm32wlxx_it.h`.
- **Inisialisasi:** `Core/Src/usart_if.c` memanggil `MX_USART2_UART_Init()` dan menangani `huart->Instance == USART2` (cek `huart2.Init.BaudRate` di `Core/Src/main.c` untuk menyamakan *baud rate* dengan pengirim ESP32-C6).

### 4.2 `Core/Src/main.c` -- Inisialisasi HSE & Bridge UART2

- **HSE Mode Kristal Pasif (`HSE_Init`, dipanggil pada `USER CODE BEGIN SysInit`):**
  - Mengaktifkan clock `GPIOB` dan mengatur **`PB0`** ke `GPIO_MODE_ANALOG` (`GPIO_NOPULL`).
  - Membersihkan `RCC_CR_HSEON` dan `RCC_CR_HSEBYPPWR` (`VDDTCXO` mati / selaras dengan `IS_TCXO_SUPPORTED = 0U`), lalu menyalakan `RCC_CR_HSEON` dan menunggu `RCC_CR_HSERDY`.
  - Status disimpan pada `hse_ready` (`1` = siap; `0` = gagal, `HSEON` dimatikan agar MCU tetap berjalan meski radio tidak berfungsi).
- **Penerima UART (`vcom_ReceiveInit`):**
  - Mendaftarkan `Sensor_UART2_RxCallback` pada `USER CODE BEGIN 2`.
  - Mengaktifkan ulang penerima pada `while (1)` (`USER CODE BEGIN 3`) setiap kali `huart2.RxState == HAL_UART_STATE_READY`.
- **Format Frame UART (12 byte):**

  | Byte | Isi | Keterangan |
  | :---: | :--- | :--- |
  | `0` | `0xAA` | `FRAME_HEADER_0` |
  | `1` | `0x55` | `FRAME_HEADER_1` |
  | `2..10` | `payload[0..8]` | 9 byte data sensor (`SENSOR_PAYLOAD_LEN = 9`) |
  | `11` | `CRC-8` | Polinomial `0x07`, nilai awal `0x00`, dihitung atas 9 byte payload |

- **Parser & FIFO Ring Buffer:**
  - `Sensor_UART2_ProcessByte()` menjalankan *state machine* 4 state (`0`: `0xAA`, `1`: `0x55`, `2`: payload 9 byte, `3`: validasi CRC-8).
  - Frame valid disimpan ke ring buffer FIFO **8 slot** (`SENSOR_QUEUE_SIZE = 8`). Saat penuh, frame paling lama dibuang dan `uart2_queue_dropped` bertambah.
  - `SensorBridge_ConsumeLatestPayload(uint8_t out_payload[9])` mengambil 1 frame tertua secara *in-order* di dalam *critical section* (`__get_PRIMASK()` / `__disable_irq()` / `__enable_irq()`).

### 4.3 `LoRaWAN/App/lora_app.c` -- Format Payload & Uplink

- **Enum Sensor (`AppSensorId_t`):**

  | Nilai | Nama Enum |
  | :---: | :--- |
  | `0` | `APP_SENSOR_ID_NONE` |
  | `1` | `APP_SENSOR_ID_BME688` |
  | `2` | `APP_SENSOR_ID_CO_I2C` |
  | `3` | `APP_SENSOR_ID_PMS7003T` |
  | `4` | `APP_SENSOR_ID_CO2_UART` |
  | `5` | `APP_SENSOR_ID_H2S_ADC` |
  | `6` | `APP_SENSOR_ID_CH4_ADC` |
  | `7` | `APP_SENSOR_ID_LPG_ADC` |

- **Struktur Payload Uplink (9 byte, *big-endian*, `FPort 2`):**

  | Byte | Field | Tipe Data | Skala |
  | :---: | :--- | :--- | :--- |
  | `0` | Sensor ID | `uint8_t` | Nilai `AppSensorId_t` |
  | `1..2` | `val1` | `int16_t` | Mengikuti `chirpstack/decoder.js` |
  | `3..4` | `val2` | `uint16_t` | Mengikuti `chirpstack/decoder.js` |
  | `5..6` | `Vbus` | `uint16_t` | `V * 100` |
  | `7..8` | `Ibus` | `int16_t` | `mA * 10` |

- **Alur `SendTxData_1` (LoRa Basics Modem):**
  - Memanggil `SensorBridge_ConsumeLatestPayload(payload)`.
  - Jika antrean kosong, mencetak `"Waiting for real-time sensor frame from ESP32-C6..."` dan menjadwalkan ulang timer dengan `smtc_modem_alarm_start_timer((APP_TX_DUTYCYCLE < 3U) ? APP_TX_DUTYCYCLE : 3U)` (3 detik saat `APP_TX_DUTYCYCLE = 30`).
  - Jika frame tersedia, mencetak log uplink lalu mengirim *unconfirmed uplink* (`false`) melalui `smtc_modem_request_uplink(STACK_ID, port, false, payload, (uint8_t) sizeof(payload))`, lalu menjadwalkan uplink berikutnya sesuai `APP_TX_DUTYCYCLE` (30 detik).
  - *Catatan:* komentar di dalam blok `SendTxData_1` masih menyebut `(USART1)`, tetapi implementasi aktif penerima frame berasal dari **`USART2` (`huart2`, `PA2/PA3`)**.

### 4.4 `LoRaWAN/Target/radio_board_if.h` & `.c` -- RF Switch Modul E77

- **Pinout Internal E77-400/900M22S:** `PA6` = `RF_TXEN` (`GPIO_PIN_6`, `GPIOA`), `PA7` = `RF_RXEN` (`GPIO_PIN_7`, `GPIOA`). Keduanya sudah memiliki fallback `#ifndef` di `radio_board_if.h` sekaligus didefinisikan di `Core/Inc/main.h`.
- **Mode Kontrol Switch** (default *active-high*: `E77_RF_TXEN_ACTIVE_HIGH = 1U`, `E77_RF_RXEN_ACTIVE_HIGH = 1U`):

  | State | `PA6` (`RF_TXEN`) | `PA7` (`RF_RXEN`) |
  | :--- | :---: | :---: |
  | TX (`RFO_LP` / `RFO_HP`) | `1` | `0` |
  | RX (`RBI_SWITCH_RX`) | `0` | `1` |
  | OFF (`RBI_SWITCH_OFF`) | `0` | `0` |

- **Inisialisasi GPIO:** `RBI_Init()` mengaktifkan clock `GPIOA`, memastikan switch OFF, lalu mengatur `PA6`/`PA7` sebagai `GPIO_MODE_OUTPUT_PP`, `GPIO_NOPULL`, `GPIO_SPEED_FREQ_VERY_HIGH`.
- **Daya Maksimum RF (`RBI_GetRFOMaxPowerConfig`):** `RBI_RFO_LP_MAXPOWER = 15` dBm, `RFO_HP = 22` dBm.
- *Catatan revisi modul:* sebagian batch lama E77 kristal pasif memakai `TXEN` *active-low*. Jika join/TX gagal padahal seluruh konfigurasi lain benar, ubah `E77_RF_TXEN_ACTIVE_HIGH` menjadi `0U`.

## 5. Build, Debug Configuration, & Flashing

> **Catatan sebelum flashing:** Sesuai [firmware/stm32wle5/CHIRPSTACK.md](../firmware/stm32wle5/CHIRPSTACK.md), jika sebelumnya node pernah *join* lalu kamu mengganti `DevEUI`, `JoinEUI`, atau `AppKey`, lakukan **Full Chip Erase** terlebih dahulu melalui **STM32CubeProgrammer** (Connect via ST-LINK -> *Erasing & Programming* -> **Full chip erase**).

![Toolbar Build, Debug, dan Resume STM32CubeIDE](images/cubeide_toolbar_build_debug.png)

*Urutan tombol utama pada toolbar: **Palu (Build)** -> **Kumbang hijau (Debug / `F11`)** -> **Resume (`|>` / `F8`)**.*

1. **Build Project (tombol Palu):**
   - Pastikan **Build Configuration** berada di **`Debug`** (klik panah kecil di sebelah tombol **palu** -> *Set Active* -> **`Debug`**).
   - Klik tombol **palu (Build)** di toolbar untuk mengompilasi proyek `node1`.
   - Tunggu hingga tab *Console* menampilkan `Build Finished. 0 errors` dan file `Debug/node1.elf` terbentuk.

2. **Atur Debug Configuration & Flash (tombol Kumbang Hijau / `F11`):**
   - File `node1 Debug.launch` sengaja diabaikan oleh `.gitignore`, sehingga saat pertama kali membuka proyek di komputer baru kamu perlu membuatnya dulu: pilih proyek **`node1`** di *Project Explorer*, lalu klik panah kecil di sebelah tombol **kumbang hijau (Debug)** -> **Debug Configurations...** (atau menu **Run -> Debug Configurations...**).
   - Pilih **STM32 C/C++ Application** -> klik ikon **New** (kiri atas).
   - Pastikan kolom *C/C++ Application* mengarah ke **`Debug/node1.elf`**, lalu buka tab **Debugger** dan pastikan interface memakai **SWD** (ST-LINK).
   - Klik **Debug** (untuk *flashing* berikutnya cukup klik langsung tombol **kumbang hijau** atau tekan **`F11`**).
   - Tunggu proses *erase/download/verify* selesai hingga STM32CubeIDE berpindah ke tampilan *Debug* dan berhenti di baris awal `main()`.

3. **Jalankan Firmware dengan Resume (`F8`):**
   - Setelah proses *flashing* selesai dan program berhenti di `main()`, tombol **Resume (`|>`)** di toolbar (yang semula abu-abu) akan berubah aktif.
   - Klik **Resume (`|>`)** atau tekan **`F8`** di keyboard agar program benar-benar mulai berjalan di `STM32WLE5` -- di titik ini proses *flashing* & eksekusi baru tuntas (inisialisasi `HSE_Init()`, penerimaan `USART2`, dan *join* LoRaWAN mulai berjalan).
   - (Opsional: setelah Debug Configuration selesai dibuat, kamu juga bisa memakai tombol **Run** -- lingkaran hijau segitiga putih / `Ctrl+F11` -- bila hanya ingin *flash* dan langsung menjalankan firmware tanpa berhenti di awal `main()`.)

**Lokasi `Core/Src/main.c` untuk build, debug, dan flashing**

![Tampilan main.c dan sesi debug di STM32CubeIDE](images/main_code_debug.png)

## 6. Monitoring & Troubleshooting (Live Expressions)

Untuk memastikan data 12 byte dari **ESP32-C6** benar-benar diterima oleh `USART2` (`PA2`/`PA3`) dan lolos validasi CRC-8 pada `STM32WLE5`, pantau variabel global dari `Core/Src/main.c` menggunakan **Live Expressions** saat sesi debug aktif.

### 6.1 Cara Membuka Live Expressions

1. Jalankan sesi **Debug** (tombol kumbang hijau / `F11`), lalu tekan **Resume (`|>` / `F8`)** agar firmware berjalan.
2. Pada menu bar STM32CubeIDE, klik **Window**.

   ![Membuka menu Window di STM32CubeIDE](images/live_expression_window.png)

3. Pilih **Show View -> Other...**.

   ![Memilih Show View lalu Other](images/live_expression_show_view.png)

4. Pada *search bar*, ketik **`Live Expressions`**, pilih **`Live Expressions`** pada daftar hasil, lalu klik **Open**.

   ![Mencari Live Expressions pada dialog Show View](images/live_expression_search_bar.png)

5. Pada tab **Live Expressions** yang terbuka, klik *Add new expression*, lalu masukkan variabel pada tabel di bawah.
6. *(Opsional)* Klik kanan `uart2_rx_byte` dan `latest_sensor_payload` -> **Number Format -> Hex** agar byte header `0xAA`/`0x55` dan nilai *big-endian* payload mudah dibaca. Klik ikon panah di sebelah `latest_sensor_payload` untuk melihat indeks `[0]` sampai `[8]`.

   ![Tab Live Expressions dengan daftar variabel pemantau](images/live_expression_tab.png)

### 6.2 Daftar Variabel Pemantau (`Core/Src/main.c`)

| Variabel | Arti / Indikasi Normal |
| :--- | :--- |
| `hse_ready` | Harus `1` (jika `0`, kristal HSE gagal start sehingga radio tidak bekerja) |
| `uart2_rx_byte` | Byte terakhir yang diterima dari `USART2` (`PA2`/`PA3`) |
| `uart2_rx_state` | Posisi *state machine* (`0` -> `1` -> `2` -> `3`) |
| `uart2_rx_idx` | Indeks payload `0..8` saat berada di state `2` |
| `uart2_valid_frames` | Bertambah setiap frame 12 byte lolos validasi CRC-8 |
| `uart2_crc_errors` | Bertambah jika byte CRC-8 tidak cocok (tetap `0` saat komunikasi normal) |
| `uart2_queue_count` | Jumlah frame menunggu dikirim di FIFO (`0..8`); naik saat frame masuk, turun saat dikonsumsi `lora_app.c` |
| `uart2_queue_dropped` | Bertambah jika frame masuk lebih cepat daripada laju uplink (FIFO 8 slot penuh) |
| `latest_sensor_payload` | Isi 9 byte payload valid terakhir (`[0]` ID `1..7`, `[1..2]` `val1`, `[3..4]` `val2`, `[5..6]` `Vbus`, `[7..8]` `Ibus`) |
| `latest_sensor_ready` | `true` selama masih ada frame belum dibaca di FIFO; kembali `false` setelah diambil `lora_app.c` |

### 6.3 Checklist Verifikasi Penerimaan Data

- **Koneksi fisik OK:** `uart2_rx_byte` aktif berubah (tidak diam di `0`).
- **Framing & CRC-8 OK:** `uart2_valid_frames` terus bertambah dan `uart2_crc_errors` tetap `0`.
- **Alur ke LoRaWAN OK:** `uart2_queue_count` dan `latest_sensor_ready` berubah saat frame masuk lalu turun kembali setelah dibaca `SensorBridge_ConsumeLatestPayload()`.
- **Troubleshooting cepat:** jika `uart2_rx_byte` diam di `0`, periksa kabel silang `TX` ESP32-C6 -> `PA3` dan *common* `GND`; jika `uart2_crc_errors` naik, samakan *baud rate* serta format frame (`0xAA 0x55` + 9 byte + CRC-8 polinomial `0x07`).
