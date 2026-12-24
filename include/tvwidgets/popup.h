#pragma once

#include "tvwidgets/tv.h"

namespace tvw {

// Bounds for a popup of the wanted size next to 'anchor' (all in screen
// coordinates): below if it fits, otherwise above, otherwise the larger side.
TRect placePopup(const TRect &anchor, TPoint wanted, TPoint screen);

// Modal frame running directly on the application, so it can extend past the
// dialog that opened it. Esc or a click outside cancels.
class Popup : public TGroup {
public:
    explicit Popup(const TRect &bounds);

    // Runs the popup; returns cmOK or cmCancel. The popup stays owned by the
    // caller.
    ushort exec();

    void handleEvent(TEvent &event) override;
    TPalette &getPalette() const override;

    // Group the popups run on; nullptr means TProgram::application.
    static void setHost(TGroup *group);
    static TGroup *host();

    // Screen rectangle of a view, in host coordinates.
    static TRect anchorOf(TView &view);
};

} // namespace tvw
