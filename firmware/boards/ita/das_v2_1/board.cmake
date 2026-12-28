# Runners de gravacao suportados para a DAS V2.1:
# 1) dfu-util: gravacao direta via USB-C (J201) usando a ROM DFU nativa da ST (sem ST-Link)
# 2) stm32cubeprogrammer: via USB-C DFU ou ST-Link (J202)
# 3) openocd: debug passo a passo via ST-Link SWD (J202)

board_runner_args(dfu-util "--pid=0483:df11" "--alt=0" "--dfuse")
board_runner_args(stm32cubeprogrammer "--port=swd" "--reset-mode=hw")
board_runner_args(openocd "--use-elf")

include(${ZEPHYR_BASE}/boards/common/dfu-util.board.cmake)
include(${ZEPHYR_BASE}/boards/common/stm32cubeprogrammer.board.cmake)
include(${ZEPHYR_BASE}/boards/common/openocd.board.cmake)
