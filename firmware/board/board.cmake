# 由 main/CMakeLists.txt 末尾引入（见 tools/firmware.mjs）：把字库、图包和语音包一起烧进各自的分区
esptool_py_flash_to_partition(flash "font" "${CMAKE_CURRENT_LIST_DIR}/font.bin")
esptool_py_flash_to_partition(flash "art" "${CMAKE_CURRENT_LIST_DIR}/art.bin")
esptool_py_flash_to_partition(flash "voice" "${CMAKE_CURRENT_LIST_DIR}/voice.bin")
