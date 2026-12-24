#include "tvwidgets/display.h"

#include "tvwidgets/theme.h"

#include <algorithm>

namespace tvw {

ProgressBar::ProgressBar(const TRect &bounds) : TView(bounds)
{
    eventMask |= evBroadcast;
}

void ProgressBar::setRange(long maximum)
{
    max_ = std::max(maximum, 1L);
    setValue(value_);
}

void ProgressBar::setValue(long value)
{
    value_ = std::clamp(value, 0L, max_);
    drawView();
}

int ProgressBar::percent() const
{
    return static_cast<int>(static_cast<double>(value_) * 100 / max_);
}

void ProgressBar::setIndeterminate(bool on)
{
    indeterminate_ = on;
    if (on && !timer_)
        timer_ = setTimer(120, 120);
    else if (!on && timer_) {
        killTimer(timer_);
        timer_ = nullptr;
    }
    drawView();
}

void ProgressBar::step()
{
    ++phase_;
    drawView();
}

void ProgressBar::draw()
{
    const TColorAttr color = getColor(1)[0];
    TDrawBuffer b;
    b.moveChar(0, ' ', color, size.x);
    const int width = std::max(size.x - (indeterminate_ ? 0 : 5), 0);
    const int block = std::max(width / 5, 1);
    // The block bounces between both ends.
    const int travel = std::max(width - block, 1);
    int start = phase_ % (2 * travel);
    if (start > travel)
        start = 2 * travel - start;
    const int filled = static_cast<int>(static_cast<double>(value_) * width / max_);
    for (int i = 0; i < width; ++i) {
        const bool on = indeterminate_ ? i >= start && i < start + block
                                       : i < filled;
        b.moveStr(i, on ? "█" : "░", color);
    }
    if (!indeterminate_) {
        std::string text = std::to_string(percent()) + "%";
        b.moveStr(std::max(size.x - strwidth(text), 0), text, color);
    }
    writeLine(0, 0, size.x, 1, b);
}

void ProgressBar::handleEvent(TEvent &event)
{
    TView::handleEvent(event);
    if (event.what == evBroadcast && event.message.command == cmTimerExpired &&
        timer_ && event.message.infoPtr == timer_) {
        step();
        clearEvent(event);
    }
}

TPalette &ProgressBar::getPalette() const
{
    static TPalette palette("\x06", 1); // static text
    return palette;
}

TColorAttr ProgressBar::mapColor(uchar index)
{
    TColorAttr color;
    if (index == 1 && themeColor(Role::Frame, color))
        return color;
    return TView::mapColor(index);
}

void ProgressBar::shutDown()
{
    if (timer_) {
        killTimer(timer_);
        timer_ = nullptr;
    }
    TView::shutDown();
}

namespace {
class TitledFrame : public TView {
public:
    TitledFrame(const TRect &bounds, std::string title)
        : TView(bounds), title_(std::move(title))
    {
        growMode = gfGrowHiX | gfGrowHiY;
    }

    void draw() override
    {
        const TColorAttr color = getColor(0x06)[0];
        for (int y = 0; y < size.y; ++y) {
            const bool top = y == 0, bottom = y == size.y - 1;
            TDrawBuffer b;
            b.moveChar(0, ' ', color, size.x);
            if (top || bottom)
                for (int x = 1; x < size.x - 1; ++x)
                    b.moveStr(x, "─", color);
            b.moveStr(0, top ? "┌" : bottom ? "└" : "│", color);
            b.moveStr(size.x - 1, top ? "┐" : bottom ? "┘" : "│", color);
            if (top && !title_.empty() && size.x > 4)
                b.moveStr(2, " " + title_ + " ", color, size.x - 4);
            writeLine(0, y, size.x, 1, b);
        }
    }

private:
    std::string title_;
};
} // namespace

GroupBox::GroupBox(const TRect &bounds, const std::string &title)
    : TabGroup(bounds)
{
    insert(new TitledFrame(getExtent(), title));
}

void GroupBox::add(TView *view)
{
    insert(view);
    selectFirst();
}

} // namespace tvw
