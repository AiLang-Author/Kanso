# Utility.cpp is shared by the GUI and the PrintScreen CLI. One static
# archive keeps a single definition under the link probe's --whole-archive.
add_library(renku_screenshot_util STATIC Utility.cpp)
target_include_directories(renku_screenshot_util PRIVATE
    ${RENKU_SOURCE_DIR}/libs/include/flat
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${RENKU_SOURCE_DIR}/kits/support
    ${RENKU_SOURCE_DIR}/kits/app
    ${RENKU_SOURCE_DIR}/kits/interface
    ${RENKU_SOURCE_DIR}/kits/storage
    ${RENKU_SOURCE_DIR}/kits/locale
    ${RENKU_SOURCE_DIR}/kits/translation
    ${RENKU_SOURCE_DIR}/kits/shared
)
renku_configure_kit(renku_screenshot_util)

renku_port_program(Screenshot
    LIBS renku_screenshot_util renku_tracker_so renku_translation_so
    RDEFS ScreenshotApp.rdef
    EXCLUDE Screenshot.cpp Utility.cpp
)

# /usr/bin/screenshot. PrintScreen with no modifiers launches this signature.
renku_port_program(screenshot
    OUTPUT_NAME screenshot
    LIBS renku_screenshot_util renku_translation_so
    RDEFS Screenshot.rdef
    EXCLUDE ScreenshotApp.cpp ScreenshotWindow.cpp SelectAreaView.cpp Utility.cpp
)
