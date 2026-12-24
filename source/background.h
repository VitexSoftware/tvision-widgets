#pragma once

#include "tvwidgets/tv.h"

#include <climits>

namespace tvw {

// Fills the gaps between widgets, which would otherwise keep stale cells.
class Background : public TView {
public:
    explicit Background(const TRect &bounds) : TView(bounds) {}

    void draw() override
    {
        TDrawBuffer b;
        b.moveChar(0, ' ', getColor(1), static_cast<ushort>(size.x));
        writeLine(0, 0, static_cast<short>(size.x),
                  static_cast<short>(size.y), b);
    }

    TPalette &getPalette() const override
    {
        static TPalette palette("\x06", 1); // dialog static text
        return palette;
    }

    void sizeLimits(TPoint &min, TPoint &max) override
    {
        min = TPoint{0, 0};
        max = TPoint{INT_MAX, INT_MAX};
    }
};

} // namespace tvw
