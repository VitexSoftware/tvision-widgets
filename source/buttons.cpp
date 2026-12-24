#include "tvwidgets/buttons.h"

#include "tvwidgets/theme.h"

#include <cctype>

namespace tvw {

namespace {
bool buttonColor(uchar index, TColorAttr &color)
{
    const Role role = index == 3 || index == 7 ? Role::ListFocused
                      : index == 4             ? Role::ListDisabled
                                               : Role::Field;
    return index >= 1 && index <= 7 && themeColor(role, color);
}

bool isHotKey(TView &view, const std::string &title, const TEvent &event)
{
    const char hot = ::hotKey(title.c_str());
    return hot && (event.keyDown.keyCode == ::getAltCode(hot) ||
                   (view.owner && view.owner->phase == TView::phPostProcess &&
                    std::toupper(static_cast<unsigned char>(
                        event.keyDown.charScan.charCode)) == hot));
}

bool isSpace(const TEvent &event)
{
    return event.keyDown.textLength == 1 && event.keyDown.text[0] == ' ';
}
} // namespace

Button::Button(const TRect &bounds, const std::string &title, ushort command,
               ushort flags)
    : TButton(bounds, title, command, flags)
{
}

void Button::draw()
{
    if (size.y > 1) {
        TButton::draw();
        return;
    }
    TAttrPair color = getColor(0x0501);
    if (state & sfDisabled)
        color = getColor(0x0404);
    else if (state & sfFocused)
        color = getColor(0x0703);
    else if (amDefault)
        color = getColor(0x0602);
    TDrawBuffer b;
    b.moveChar(0, ' ', color[0], size.x);
    const int x = std::max((size.x - cstrlen(title)) / 2, 1);
    b.moveCStr(x, title, color);
    b.moveStr(0, "[", color[0]);
    b.moveStr(size.x - 1, "]", color[0]);
    writeLine(0, 0, size.x, 1, b);
}

// TButton keeps the last row for its shadow, so a flat button needs its own
// activation.
void Button::handleEvent(TEvent &event)
{
    if (size.y > 1) {
        TButton::handleEvent(event);
        return;
    }
    const bool enabled = !(state & sfDisabled);
    if (event.what == evMouseDown) {
        TView::handleEvent(event);
        if (enabled) {
            while (mouseEvent(event, evMouseMove)) {
            }
            if (mouseInView(event.mouse.where))
                press();
        }
        clearEvent(event);
    } else if (event.what == evKeyDown) {
        if (enabled && (isHotKey(*this, title, event) ||
                        ((state & sfFocused) && isSpace(event)))) {
            clearEvent(event);
            press();
        }
    } else if (event.what == evBroadcast &&
               event.message.command == cmDefault) {
        if (amDefault && enabled) {
            clearEvent(event);
            press();
        }
    } else
        TButton::handleEvent(event);
}

TColorAttr Button::mapColor(uchar index)
{
    TColorAttr color;
    if (buttonColor(index, color))
        return color;
    return TButton::mapColor(index);
}

DropDownButton::DropDownButton(const TRect &bounds, std::string title,
                               MenuFactory menu)
    : TView(bounds), title_(std::move(title)), menu_(std::move(menu))
{
    options |= ofSelectable | ofFirstClick | ofPreProcess | ofPostProcess;
}

void DropDownButton::open()
{
    if (!menu_ || (state & sfDisabled))
        return;
    // popupMenu puts the menu one row below the given point.
    popupMenu(makeGlobal(TPoint{0, 0}), menu_(), owner);
}

void DropDownButton::draw()
{
    const TAttrPair color = getColor((state & sfFocused) ? 0x0402 : 0x0301);
    TDrawBuffer b;
    b.moveChar(0, ' ', color[0], size.x);
    b.moveCStr(1, title_, color);
    b.moveStr(size.x - 2, "▼", color[0]);
    writeLine(0, 0, size.x, 1, b);
}

void DropDownButton::handleEvent(TEvent &event)
{
    TView::handleEvent(event);
    if (event.what == evMouseDown) {
        clearEvent(event);
        open();
    } else if (event.what == evKeyDown) {
        const bool own =
            (state & sfFocused) &&
            (isSpace(event) || event.keyDown.keyCode == kbEnter ||
             event.keyDown.keyCode == kbAltDown);
        if (own || isHotKey(*this, title_, event)) {
            clearEvent(event);
            focus();
            open();
        }
    }
}

void DropDownButton::setState(ushort aState, Boolean enable)
{
    TView::setState(aState, enable);
    if (aState & (sfFocused | sfDisabled))
        drawView();
}

TPalette &DropDownButton::getPalette() const
{
    // cpButton slots: normal, focused, shortcut, focused shortcut.
    static TPalette palette("\x0A\x0C\x0E\x0E", 4);
    return palette;
}

TColorAttr DropDownButton::mapColor(uchar index)
{
    TColorAttr color;
    const Role role = index == 2 || index == 4 ? Role::ListFocused : Role::Field;
    if (index >= 1 && index <= 4 && themeColor(role, color))
        return color;
    return TView::mapColor(index);
}

bool contextMenu(TView &view, TEvent &event, const MenuFactory &menu)
{
    TPoint where;
    if (event.what == evMouseDown && (event.mouse.buttons & mbRightButton) &&
        view.mouseInView(event.mouse.where))
        where = event.mouse.where;
    else if (event.what == evKeyDown && event.keyDown.keyCode == kbShiftF10 &&
             (view.state & sfFocused))
        where = view.makeGlobal(view.cursor);
    else
        return false;
    view.clearEvent(event);
    popupMenu(where, menu(), view.owner);
    return true;
}

} // namespace tvw
