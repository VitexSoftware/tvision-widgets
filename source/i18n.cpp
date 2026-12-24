#include "i18n.h"

#include <libintl.h>

#include <cstring>

namespace tvw {

const char *translate(const char *text)
{
    static const bool bound = [] {
        const char *domain = "tvision-widgets";
        // Keep a directory the application has bound itself.
        const char *current = bindtextdomain(domain, nullptr);
        if (!current || std::strcmp(current, "/usr/share/locale") == 0)
            bindtextdomain(domain, TVW_LOCALEDIR);
        bind_textdomain_codeset(domain, "UTF-8");
        return true;
    }();
    (void)bound;
    return dgettext("tvision-widgets", text);
}

} // namespace tvw
