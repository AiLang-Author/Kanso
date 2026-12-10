# Utility.cpp is shared by the GUI and the PrintScreen CLI. One static
# archive keeps a single definition under the link probe's --whole-archive.
add_library(kanso_screenshot_util STATIC Utility.cpp)
target_include_directories(kanso_screenshot_util PRIVATE
    ${KANSO_SOURCE_DIR}/libs/include/flat
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${KANSO_SOURCE_DIR}/kits/support
    ${KANSO_SOURCE_DIR}/kits/app
    ${KANSO_SOURCE_DIR}/kits/interface
    ${KANSO_SOURCE_DIR}/kits/storage
    ${KANSO_SOURCE_DIR}/kits/locale
    ${KANSO_SOURCE_DIR}/kits/translation
    ${KANSO_SOURCE_DIR}/kits/shared
)
kanso_configure_kit(kanso_screenshot_util)

kanso_port_program(Screenshot
    LIBS kanso_screenshot_util kanso_tracker_so kanso_translation_so
    RDEFS ScreenshotApp.rdef
    EXCLUDE Screenshot.cpp Utility.cpp
)

# /usr/bin/screenshot. PrintScreen with no modifiers launches this signature.
kanso_port_program(screenshot
    OUTPUT_NAME screenshot
    LIBS kanso_screenshot_util kanso_translation_so
    RDEFS Screenshot.rdef
    EXCLUDE ScreenshotApp.cpp ScreenshotWindow.cpp SelectAreaView.cpp Utility.cpp
)
