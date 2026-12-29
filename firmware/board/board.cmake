# 由 main/CMakeLists.txt 末尾引入（见 tools/firmware.mjs）：把界面图包一起烧进 art 分区
esptool_py_flash_to_partition(flash "art" "${CMAKE_CURRENT_LIST_DIR}/art-ui.bin")
