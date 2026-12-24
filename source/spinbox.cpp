#include "tvwidgets/spinbox.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace tvw {

DoubleSpinBox::DoubleSpinBox(const TRect &bounds, int decimals)
    : LineEdit(bounds, 24), decimals_(std::clamp(decimals, 0, 9))
{
    eventMask |= evMouseWheel;
    show(value_);
}

// The text rounded to the shown precision; the last value if unreadable.
double DoubleSpinBox::parse() const
{
    std::string s = data;
    std::replace(s.begin(), s.end(), ',', '.');
    // strtod follows the locale's separator, so read the digits by hand.
    double number = 0, scale = 1;
    bool negative = false, fraction = false, any = false;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const char c = s[i];
        if (c == '-' && i == 0)
            negative = true;
        else if (c == '.' && !fraction)
            fraction = true;
        else if (c >= '0' && c <= '9') {
            number = number * 10 + (c - '0');
            if (fraction)
                scale *= 10;
            any = true;
        } else if (c != ' ')
            return value_;
    }
    if (!any)
        return value_;
    const double unit = std::pow(10.0, decimals_);
    const double parsed = std::round(number / scale * unit) / unit;
    return negative ? -parsed : parsed;
}

double DoubleSpinBox::value() const
{
    return std::clamp(parse(), min_, max_);
}

void DoubleSpinBox::show(double value)
{
    value_ = std::clamp(value, min_, max_);
    char buffer[64];
    std::snprintf(buffer, sizeof buffer, "%.*f", decimals_, value_);
    replaceText(buffer);
}

void DoubleSpinBox::setValue(double value)
{
    show(value);
}

void DoubleSpinBox::setRange(double minimum, double maximum)
{
    min_ = minimum;
    max_ = std::max(minimum, maximum);
    show(value_);
}

void DoubleSpinBox::setSuffix(const std::string &suffix)
{
    suffix_ = suffix;
    drawView();
}

void DoubleSpinBox::commit()
{
    const double old = value_;
    show(value());
    if (value_ != old) {
        if (onChange)
            onChange(value_);
        notifyOwner();
    }
}

void DoubleSpinBox::stepBy(int steps)
{
    const double old = value_;
    show(value() + steps * step_);
    selectAll(True);
    if (value_ != old) {
        if (onChange)
            onChange(value_);
        notifyOwner();
    }
}

void DoubleSpinBox::draw()
{
    TInputLine::draw();
    if (!suffix_.empty())
        overlay(strwidth(data) + 1, suffix_);
    overlay(size.x - 2, "▲▼");
}

void DoubleSpinBox::handleEvent(TEvent &event)
{
    if (event.what == evKeyDown) {
        switch (event.keyDown.keyCode) {
        case kbUp:    stepBy(1); clearEvent(event); return;
        case kbDown:  stepBy(-1); clearEvent(event); return;
        case kbPgUp:  stepBy(10); clearEvent(event); return;
        case kbPgDn:  stepBy(-10); clearEvent(event); return;
        case kbEnter: commit(); return; // left to the dialog's default button
        }
        const char c = event.keyDown.textLength ? event.keyDown.text[0] : 0;
        if (static_cast<unsigned char>(c) >= ' ' &&
            !((c >= '0' && c <= '9') || c == '-' || c == '.' || c == ',') &&
            (state & sfFocused)) {
            // Keep hot keys of the dialog working, only refuse the insertion.
            if (!(event.keyDown.controlKeyState & (kbAltShift | kbCtrlShift)))
                clearEvent(event);
            return;
        }
    } else if (event.what == evMouseWheel && mouseInView(event.mouse.where)) {
        stepBy(event.mouse.wheel == mwUp ? 1 : -1);
        clearEvent(event);
        return;
    } else if (event.what == evMouseDown) {
        const int x = makeLocal(event.mouse.where).x;
        if (x >= size.x - 2) {
            select();
            stepBy(x == size.x - 2 ? 1 : -1);
            clearEvent(event);
            return;
        }
    }
    LineEdit::handleEvent(event);
}

void DoubleSpinBox::setState(ushort aState, Boolean enable)
{
    LineEdit::setState(aState, enable);
    if ((aState & sfFocused) && !enable)
        commit();
}

} // namespace tvw
