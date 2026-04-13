set(src_dirs
            MYIIC
            XL9555
            MYSPI
            SPILCD
            EXIT
            UART
            RMT_RX
            WIFI
            I2C_function
            CMD)

set(include_dirs
            MYIIC
            XL9555
            MYSPI
            SPILCD
            EXIT
            UART
            RMT_RX
            WIFI
            I2C_function
            CMD)

set(requires
            driver
            esp_lcd
            log
            esp_wifi
            esp_event
            esp_netif
            nvs_flash)

idf_component_register(SRC_DIRS ${src_dirs} INCLUDE_DIRS ${include_dirs} REQUIRES ${requires})

component_compile_options(-ffast-math -O3 -Wno-error=format=-Wno-format)