if(CONFIG_AURORA_KSCAN_SPI)
    zephyr_library()
    zephyr_library_sources(drivers/kscan_spi.c)
endif()