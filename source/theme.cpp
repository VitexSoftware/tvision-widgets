#include "tvwidgets/theme.h"

namespace tvw {

namespace {
ThemeMode currentMode = ThemeMode::Palette;

constexpr uint32_t kFg = 0xF0F0F0;
constexpr uint32_t kMuted = 0x8FA0B8;
constexpr uint32_t kWindowBg = 0x14233A;
constexpr uint32_t kFieldBg = 0x1B3A5C;
constexpr uint32_t kAccent = 0x264F78;
constexpr uint32_t kPillBg = 0x433A6E;
constexpr uint32_t kPillAccent = 0x7A68C8;
constexpr uint32_t kError = 0xFF8A80;
constexpr uint32_t kSuccessBg = 0x2E6B3A;
constexpr uint32_t kWarningBg = 0x8A5A00;
constexpr uint32_t kErrorBg = 0x8B2E2E;

TColorAttr rgb(uint32_t fg, uint32_t bg)
{
    return TColorAttr(TColorRGB(fg), TColorRGB(bg));
}
} // namespace

void setTheme(ThemeMode mode)
{
    currentMode = mode;
}

ThemeMode theme()
{
    return currentMode;
}

bool themeColor(Role role, TColorAttr &out)
{
    if (currentMode == ThemeMode::Palette)
        return false;
    switch (role) {
    case Role::Field:        out = rgb(kFg, kFieldBg); break;
    case Role::FieldFocused: out = rgb(kFg, kAccent); break;
    case Role::FieldArrow:   out = rgb(kMuted, kFieldBg); break;
    case Role::ListNormal:   out = rgb(kFg, kFieldBg); break;
    case Role::ListFocused:  out = rgb(kFg, kAccent); break;
    case Role::ListDisabled: out = rgb(kMuted, kFieldBg); break;
    case Role::Frame:        out = rgb(kFg, kWindowBg); break;
    case Role::Pill:         out = rgb(kFg, kPillBg); break;
    case Role::PillFocused:  out = rgb(kFg, kPillAccent); break;
    case Role::Tab:          out = rgb(kMuted, kFieldBg); break;
    case Role::TabCurrent:   out = rgb(kFg, kPillBg); break;
    case Role::TabFocused:   out = rgb(kFg, kPillAccent); break;
    case Role::Hint:         out = rgb(kMuted, kWindowBg); break;
    case Role::Error:        out = rgb(kError, kWindowBg); break;
    case Role::ToastInfo:    out = rgb(kFg, kAccent); break;
    case Role::ToastSuccess: out = rgb(kFg, kSuccessBg); break;
    case Role::ToastWarning: out = rgb(kFg, kWarningBg); break;
    case Role::ToastError:   out = rgb(kFg, kErrorBg); break;
    }
    return true;
}

} // namespace tvw
