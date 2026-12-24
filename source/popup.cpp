#include "tvwidgets/popup.h"

#include "tvwidgets/theme.h"

#include <algorithm>

namespace tvw {

namespace {
TGroup *popupHost = nullptr;

// TFrame assumes its owner is a TWindow, so popups draw their own border.
class PopupFrame : public TView {
public:
    explicit PopupFrame(const TRect &bounds) : TView(bounds) {}

    void draw() override
    {
        const TColorAttr color = mapColor(1);
        TDrawBuffer b;
        for (int y = 0; y < size.y; ++y) {
            const bool top = y == 0;
            const bool bottom = y == size.y - 1;
            b.moveChar(0, ' ', color, static_cast<ushort>(size.x));
            if (top || bottom)
                for (int x = 1; x < size.x - 1; ++x)
                    b.moveStr(static_cast<ushort>(x), "─", color);
            b.moveStr(0, top ? "┌" : bottom ? "└" : "│", color);
            b.moveStr(static_cast<ushort>(size.x - 1),
                      top ? "┐" : bottom ? "┘" : "│", color);
            writeLine(0, static_cast<short>(y), static_cast<short>(size.x), 1, b);
        }
    }

    TPalette &getPalette() const override
    {
        static TPalette palette("\x01", 1); // passive frame of the dialog
        return palette;
    }

    TColorAttr mapColor(uchar index) override
    {
        TColorAttr color;
        if (index == 1 && themeColor(Role::Frame, color))
            return color;
        return TView::mapColor(index);
    }
};
} // namespace

TRect placePopup(const TRect &anchor, TPoint wanted, TPoint screen)
{
    const int width = std::min(wanted.x, screen.x);
    int height = std::min(wanted.y, screen.y);
    const int below = screen.y - anchor.b.y;
    const int above = anchor.a.y;
    int y;
    if (height <= below) {
        y = anchor.b.y;
    } else if (height <= above) {
        y = anchor.a.y - height;
    } else if (below >= above) {
        height = std::max(below, std::min(height, 3));
        y = screen.y - height;
    } else {
        height = above;
        y = 0;
    }
    const int x = std::clamp(anchor.a.x, 0, std::max(screen.x - width, 0));
    return TRect(x, y, x + width, y + height);
}

Popup::Popup(const TRect &bounds) : TGroup(bounds)
{
    state |= sfShadow;
    options &= ~ofBuffered;
    insert(new PopupFrame(getExtent()));
}

ushort Popup::exec()
{
    TGroup *group = host();
    if (!group)
        return cmCancel;
    return group->execView(this);
}

void Popup::handleEvent(TEvent &event)
{
    if (event.what == evMouseDown && !mouseInView(event.mouse.where)) {
        clearEvent(event);
        endModal(cmCancel);
        return;
    }
    TGroup::handleEvent(event);
    if (event.what == evKeyDown && event.keyDown.keyCode == kbEsc) {
        clearEvent(event);
        endModal(cmCancel);
    } else if (event.what == evCommand &&
               (event.message.command == cmCancel ||
                event.message.command == cmOK)) {
        const ushort command = event.message.command;
        clearEvent(event);
        endModal(command);
    }
}

TPalette &Popup::getPalette() const
{
    // Gray dialog palette, so dialog controls look the same inside a popup.
    static TPalette palette(cpGrayDialog, sizeof(cpGrayDialog) - 1);
    return palette;
}

void Popup::setHost(TGroup *group)
{
    popupHost = group;
}

TGroup *Popup::host()
{
    if (popupHost)
        return popupHost;
    return TProgram::application;
}

TRect Popup::anchorOf(TView &view)
{
    TPoint a = view.makeGlobal(TPoint{0, 0});
    TGroup *group = host();
    if (group)
        a = group->makeLocal(a);
    return TRect(a.x, a.y, a.x + view.size.x, a.y + view.size.y);
}

} // namespace tvw
