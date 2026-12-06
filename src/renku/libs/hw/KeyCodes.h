#pragma once

#include <cstdint>

namespace renku {

// Modifier masks copied from Haiku's InterfaceDefs.h. Values only.
// Haiku's Alt keys are the command keys. The Windows/Meta keys are option.
constexpr uint32_t B_SHIFT_KEY = 0x00000001;
constexpr uint32_t B_COMMAND_KEY = 0x00000002;
constexpr uint32_t B_CONTROL_KEY = 0x00000004;
constexpr uint32_t B_CAPS_LOCK = 0x00000008;
constexpr uint32_t B_SCROLL_LOCK = 0x00000010;
constexpr uint32_t B_NUM_LOCK = 0x00000020;
constexpr uint32_t B_OPTION_KEY = 0x00000040;
constexpr uint32_t B_MENU_KEY = 0x00000080;
constexpr uint32_t B_LEFT_SHIFT_KEY = 0x00000100;
constexpr uint32_t B_RIGHT_SHIFT_KEY = 0x00000200;
constexpr uint32_t B_LEFT_COMMAND_KEY = 0x00000400;
constexpr uint32_t B_RIGHT_COMMAND_KEY = 0x00000800;
constexpr uint32_t B_LEFT_CONTROL_KEY = 0x00001000;
constexpr uint32_t B_RIGHT_CONTROL_KEY = 0x00002000;
constexpr uint32_t B_LEFT_OPTION_KEY = 0x00004000;
constexpr uint32_t B_RIGHT_OPTION_KEY = 0x00008000;

// Raw key codes from headers/private/input/keyboard_mouse_driver.h.
constexpr uint32_t kHaikuPrint = 0x0e;
constexpr uint32_t kHaikuScroll = 0x0f;
constexpr uint32_t kHaikuPause = 0x10;
constexpr uint32_t kHaikuNumLock = 0x22;
constexpr uint32_t kHaikuCapsLock = 0x3b;
constexpr uint32_t kHaikuShiftL = 0x4b;
constexpr uint32_t kHaikuShiftR = 0x56;
constexpr uint32_t kHaikuControlL = 0x5c;
constexpr uint32_t kHaikuCommandL = 0x5d;
constexpr uint32_t kHaikuCommandR = 0x5f;
constexpr uint32_t kHaikuControlR = 0x60;
constexpr uint32_t kHaikuOptionL = 0x66;
constexpr uint32_t kHaikuOptionR = 0x67;
constexpr uint32_t kHaikuMenu = 0x68;
constexpr uint32_t kHaikuSysRq = 0x7e;
constexpr uint32_t kHaikuBreak = 0x7f;

}  // namespace renku
