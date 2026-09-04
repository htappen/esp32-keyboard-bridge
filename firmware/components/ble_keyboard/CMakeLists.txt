idf_component_register(SRCS "ble_keyboard.c" INCLUDE_DIRS "include" PRIV_INCLUDE_DIRS "${CMAKE_CURRENT_BINARY_DIR}" REQUIRES btstack)
find_package(Python3 COMPONENTS Interpreter REQUIRED)
set(GATT_COMPILER "$ENV{IDF_PATH}/components/btstack/tool/compile_gatt.py")
if(NOT EXISTS "${GATT_COMPILER}")
  file(GLOB_RECURSE GATT_COMPILER_LIST "$ENV{IDF_PATH}/components/btstack/*/compile_gatt.py")
  list(GET GATT_COMPILER_LIST 0 GATT_COMPILER)
endif()
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/keyboard_gatt.h"
  COMMAND ${Python3_EXECUTABLE} "${GATT_COMPILER}" "${CMAKE_CURRENT_SOURCE_DIR}/keyboard.gatt" "${CMAKE_CURRENT_BINARY_DIR}/keyboard_gatt.h"
  DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/keyboard.gatt")
add_custom_target(keyboard_gatt DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/keyboard_gatt.h")
add_dependencies(${COMPONENT_LIB} keyboard_gatt)

