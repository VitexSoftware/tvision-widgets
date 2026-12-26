#pragma once

#include "tvwidgets/tv.h"

namespace tvw {

// Palette: widgets follow the Turbo Vision palette of the dialog they are in.
// Dark: fixed RGB colors, independent of the terminal's ANSI theme.
enum class ThemeMode { Palette, Dark };

enum class Role {
    Field,
    FieldFocused,
    FieldArrow,
    ListNormal,
    ListFocused,
    ListDisabled,
    Frame,
    Pill,
    PillFocused,
    Tab,
    TabCurrent,
    TabFocused,
    Hint,
    Error,
    ToastInfo,
    ToastSuccess,
    ToastWarning,
    ToastError,
};

void setTheme(ThemeMode mode);
ThemeMode theme();

// Returns false in Palette mode, where the caller uses its palette.
bool themeColor(Role role, TColorAttr &out);

} // namespace tvw
