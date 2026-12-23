\# IIoT Sensor Node â€” STM32WLE5 (`node1`)



Firmware node LoRaWAN berbasis \*\*STM32WLE5CCU6 (modul E77)\*\* yang menerima paket data sensor 9 byte dari ESP32-C6 melalui `USART2`, mengantrekannya ke ring buffer FIFO 8 slot, lalu mengirimkannya ke \*\*ChirpStack\*\* menggunakan stack \*\*LoRa Basics Modem\*\* (LoRaWAN `1.0.4` OTAA, region `AS923_GRP1`).



Repository node sensor pasangan (pembacaan sensor \& pengirim UART): [iiot_sensor_node_esp32c6](https://github.com/Hidayattarman/iiot_sensor_node_esp32c6).



\## Spesifikasi Utama



| Parameter | Nilai |

| :--- | :--- |

| MCU / Modul | `STM32WLE5CCU6` (`UFQFPN48`) / E77-400/900M22S (kristal pasif, `IS_TCXO_SUPPORTED = 0U`) |

| Region \& Aktivasi | `LORAMAC_REGION_AS923_GRP1`, LoRaWAN `1.0.4` OTAA |

| Power Mode Radio | `RBI_CONF_RFO_HP` (maks. 22 dBm), `IS_DCDC_SUPPORTED = 1U` |

| Clock Sistem | `48 MHz` (`RCC_MSIRANGE_11`) |

| Uplink | \*Unconfirmed\*, `FPort 2`, interval `30` detik, payload `9` byte (\*big-endian\*) |

| Debug \& Low Power | `DEBUGGER_ENABLED = 1`, `APP_LOG_ENABLED = 1` (`VLEVEL_M`), `LOW_POWER_DISABLE = 1` |



\## Pemetaan Pin



| Pin | Fungsi | Keterangan |

| :--- | :--- | :--- |

| `PA2` | `USART2_TX` | TX ke ESP32-C6 / serial |

| `PA3` | `USART2_RX` | RX frame 12 byte (`0xAA 0x55` + 9 byte payload + CRC-8 poly `0x07`) |

| `PA6` | `RF_TXEN` | RF switch TX internal E77 (\*active-high\*) |

| `PA7` | `RF_RXEN` | RF switch RX internal E77 (\*active-high\*) |

| `PB0` | `GPIO_MODE_ANALOG` | Diatur oleh `HSE_Init()` (`VDDTCXO` nonaktif) |



\## Struktur Repository



```text

iiot_sensor_node_stm32wle5/

â”œâ”€â”€ README.md

â”œâ”€â”€ .gitignore

â”œâ”€â”€ docs/

â”‚   â”œâ”€â”€ 01_stm32cubemx_setup.md      # Konfigurasi node1.ioc (STM32CubeMX 6.18.1)

â”‚   â””â”€â”€ 02_stm32cubeide_workflow.md  # Import, modifikasi manual, build, flash, \& debug

â””â”€â”€ firmware/

    â””â”€â”€ stm32wle5/

        â”œâ”€â”€ CHIRPSTACK.md            # Integrasi \& registrasi node1 di ChirpStack

        â”œâ”€â”€ chirpstack/

        â”‚   â””â”€â”€ decoder.js           # Payload codec JavaScript ChirpStack

        â”œâ”€â”€ node1.ioc

        â”œâ”€â”€ STM32WLE5CCUX_FLASH.ld

        â”œâ”€â”€ .project / .cproject / .mxproject

        â”œâ”€â”€ Core/

        â”œâ”€â”€ Drivers/

        â”œâ”€â”€ LoRaWAN/                 # Termasuk LoRaWAN/App/se-identity.h (placeholder)

        â”œâ”€â”€ Middlewares/

        â””â”€â”€ Utilities/

```



\## Perangkat Lunak



\- \*\*STM32CubeMX:\*\* `6.18.1` (`STM32Cube FW_WL V1.6.0`)

\- \*\*STM32CubeIDE\*\* (GCC)

\- \*\*STM32CubeProgrammer\*\* (diperlukan untuk \*Full Chip Erase\* saat mengganti key/DevEUI)



\## Quick Start



1\. \*\*Clone repository\*\*

   ```bash

   git clone https://github.com/Hidayattarman/iiot_sensor_node_stm32wle5.git

   ```

2\. \*\*Isi kredensial LoRaWAN lokal\*\*

   Ubah nilai \*placeholder\* pada `firmware/stm32wle5/LoRaWAN/App/se-identity.h` (`LORAWAN_DEVICE_EUI`, `LORAWAN_JOIN_EUI`, `LORAWAN_APP_KEY`) sesuai perangkat di ChirpStack (format byte \*big-endian\* tanpa `0x`). \*\*Jangan commit kunci asli ke GitHub.\*\*

3\. \*\*Import ke STM32CubeIDE\*\*

   Pilih \*\*File â†’ Open Projects from File System...\*\* â†’ arahkan ke `firmware/stm32wle5/` (jangan centang \*Copy projects into workspace\*) â†’ \*\*Finish\*\*.

4\. \*\*Build \& Flash\*\*

   Klik kanan `node1` â†’ \*\*Build Project\*\*, buat konfigurasi debug \*\*SWD\*\* (`Debug/node1.elf`), lalu \*flash\* ke board. Lakukan \*\*Full Chip Erase\*\* via STM32CubeProgrammer setiap kali mengganti DevEUI atau AppKey pada perangkat yang pernah join.

5\. \*\*Pasang Payload Codec di ChirpStack\*\*

   Salin isi `firmware/stm32wle5/chirpstack/decoder.js` ke \*Device Profile â†’ Codec\* di ChirpStack.



\## Daftar Dokumentasi



| Dokumen | Isi |

| :--- | :--- |

| [docs/01_stm32cubemx_setup.md](docs/01_stm32cubemx_setup.md) | Konfigurasi `node1.ioc`, peripheral virtual, parameter `LORAWAN`, clock 48 MHz, dan Project Manager |

| [docs/02_stm32cubeide_workflow.md](docs/02_stm32cubeide_workflow.md) | Import proyek, konfigurasi header, protokol UART2 + FIFO, RF switch E77, \*flashing\*, dan \*Live Expressions\* |

| [firmware/stm32wle5/CHIRPSTACK.md](firmware/stm32wle5/CHIRPSTACK.md) | Panduan registrasi `node1` OTAA 1.0.4, format byte, dan troubleshooting ChirpStack |

