# CMakeLists.txt — Aplicacao Modular de Bring-up e Diagnostico (DAS V2.1)
cmake_minimum_required(VERSION 3.20.0)

# Garante que a placa customizada boards/ita/das_v2_1/ seja encontrada
# mesmo compilando fora de um workspace west complexo
list(APPEND BOARD_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(das_v2_1_bringup LANGUAGES C)

# Camada modular em C puro: cada subsistema vive no seu proprio arquivo
target_sources(app PRIVATE
    src/main.c
    src/modules/mod_dfu.c
    src/modules/mod_ui.c
    src/modules/mod_imu.c
    src/modules/mod_baro_mag.c
    src/modules/mod_gnss.c
    src/modules/mod_sd.c
    src/modules/mod_can.c
    src/modules/mod_rc_serial.c
)

target_include_directories(app PRIVATE src)
