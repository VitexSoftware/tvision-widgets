#pragma once

namespace tvw {

// Translation of a library text from the "tvision-widgets" gettext domain.
const char *translate(const char *text);

} // namespace tvw

#define TVW_(text) ::tvw::translate(text)
