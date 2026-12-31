file(GLOB web "${CMAKE_SOURCE_DIR}/static/*.*")
file(GLOB lib "${CMAKE_SOURCE_DIR}/lib/ebus-*")
file(GLOB app "*.cpp" "${lib}/src/Ebus/*.cpp" "${lib}/src/Ebus/FreeRTOS/*.cpp")
idf_component_register(SRCS ${app} EMBED_TXTFILES ${web}
 INCLUDE_DIRS "../include" "${lib}/src"
 REQUIRES esp_driver_gpio esp_driver_uart esp_driver_ledc esp_adc esp_wifi esp_http_server esp_http_client esp_https_ota esp_timer app_update esp_event esp_netif esp_system nvs_flash lwip mqtt json esp_partition esp_driver_gptimer driver esp_hw_support esp_app_format spi_flash esp-tls mbedtls efuse esp_https_server esp_http_server esp_driver_usb_serial_jtag esp_driver_tsens esp_driver_spi esp_driver_i2c esp_driver_rmt esp_driver_sdm esp_netif esp_eth esp_adc esp_hid esp_event esp_pm esp_psram app_update esp_driver_pcnt esp_system esp_ringbuf esp_timer esp_driver_ledc esp_driver_uart esp_driver_gptimer vfs esp_driver_gpio esp_phy esp_app_format esp_wifi)
target_compile_definitions(${COMPONENT_LIB} PRIVATE ESP32=1 RESET_PIN=20 PWM_PIN=6 EBUS_INTERNAL=1 AUTO_VERSION="v2026.12.4")
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-error)


target_link_options(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=esp_panic_handler")

if(ARISTON_PROFILE)
  target_compile_definitions(${COMPONENT_LIB} PRIVATE ARISTON_PROFILE=1)
  target_include_directories(${COMPONENT_LIB} PRIVATE "${ARISTON_PROFILE}")
endif()
