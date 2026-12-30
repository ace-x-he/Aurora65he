```

Aurora65he/
├── .github/workflows/
│   ├── zmk_nrf52840.yml
│   ├── baremetal_stm32h7r3.yml
│   └── baremetal_stm32g474.yml
├── shared/
│   ├── protocol_g4_h7.h
│   ├── protocol_h7_nrf.h           # keys + battery %
│   └── keymap_common.h             # key indices 0..67
├── zephyr/module.yml
└── firmware/
    ├── stm32g474/                  # 5 muxes, filtering, SPI to H7
    │   ├── CMakeLists.txt          # build setup
    │   ├── STM32G474METx_FLASH.ld  # memory map, last 2 KB kept for settings
    │   ├── Drivers/
    │   │   └── CMSIS/              # ST/Arm register headers
    │   ├── Inc/
    │   │   ├── board.h             # pins, clock speed, delay helpers
    │   │   └── drivers.h           # function declarations
    │   ├── Src/
    │   │   ├── main.c              # scan loop, web commands, SPI failsafe
    │   │   ├── clock.c             # 170 MHz core, 48.57 MHz ADC clock
    │   │   ├── scan.c              # mux addressing, 5 ADCs, oversampling
    │   │   ├── link.c              # SPI1 + DMA to the H7, CRC
    │   │   ├── settings.c          # limits, defaults, save to flash
    │   │   └── system_stm32g4xx.c  # ST startup support
    │   └── Startup/
    │       └── startup_stm32g474xx.s # reset and interrupt vectors
    ├── stm32h7r3/
    │   ├── CMakeLists.txt
    │   ├── Drivers/
    │   ├── Boot/                   # internal flash: init XSPI, jump
    │   │   ├── STM32H7R3V8Tx_FLASH.ld
    │   │   └── Inc/  Src/  Startup/
    │   └── Appli/                  # 4 muxes, USB, rapid trigger, predictor,
    │       ├── STM32H7R3V8Tx_XIP.ld  # LEDs, TFT, IP2368, LTC2952
    │       └── Inc/  Src/  Startup/
    └── nrf/
        ├── build.yaml
        ├── CMakeLists.txt
        ├── Kconfig
        ├── config/
        │   ├── west.yml
        │   └── aurora_rf.keymap
        ├── drivers/kscan_spi.c
        ├── dts/bindings/kscan/aurora,kscan-spi.yaml
        └── boards/aurora/aurora_rf/
            ├── board.yml
            ├── board.cmake
            ├── aurora_rf.zmk.yml
            ├── Kconfig.aurora_rf
            ├── Kconfig.defconfig
            ├── aurora_rf_nrf52840.dts
            ├── aurora_rf_nrf52840_defconfig
            ├── aurora_rf_nrf52840_zmk.dts
            └── aurora_rf_nrf52840_zmk_defconfig

```