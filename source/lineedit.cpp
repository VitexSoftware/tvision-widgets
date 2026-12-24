#include "tvwidgets/lineedit.h"

#include "tvwidgets/commands.h"
#include "tvwidgets/theme.h"

#include <algorithm>
#include <cstring>

namespace tvw {

LineEdit::LineEdit(const TRect &bounds, int limit)
    : TInputLine(bounds, limit + 1)
{
}

void LineEdit::replaceText(const std::string &text)
{
    strnzcpy(data, text, maxLen + 1);
    curPos = static_cast<int>(std::strlen(data));
    firstPos = 0;
    selStart = selEnd = 0;
    drawView();
}

void LineEdit::setText(const std::string &text)
{
    replaceText(text);
}

TColorAttr LineEdit::mapColor(uchar index)
{
    TColorAttr color;
    const Role role = index == 4   ? Role::FieldArrow
                      : index == 2 ? Role::FieldFocused
                                   : Role::Field;
    if (index >= 1 && index <= 4 && themeColor(role, color))
        return color;
    return TInputLine::mapColor(index);
}

void LineEdit::overlay(int x, const std::string &text)
{
    if (x < 0 || x >= size.x)
        return;
    const TColorAttr color = getColor((state & sfFocused) ? 2 : 1)[0];
    TDrawBuffer b;
    const int width = std::min<int>(strwidth(text), size.x - x);
    b.moveStr(0, text, color, width);
    writeLine(x, 0, width, 1, b);
}

void LineEdit::notifyOwner()
{
    message(owner, evBroadcast, cmValueChanged, this);
}

namespace {
int codepoints(const char *s, int bytes)
{
    int n = 0;
    for (int i = 0; i < bytes && s[i]; ++i)
        if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80)
            ++n;
    return n;
}
} // namespace

PasswordLine::PasswordLine(const TRect &bounds, int limit)
    : LineEdit(bounds, limit)
{
}

void PasswordLine::setRevealed(bool revealed)
{
    revealed_ = revealed;
    drawView();
}

void PasswordLine::draw()
{
    if (revealed_) {
        TInputLine::draw();
        return;
    }
    const bool focused = (state & sfFocused) != 0;
    const int length = codepoints(data, static_cast<int>(std::strlen(data)));
    const int cursor = codepoints(data, curPos);
    const int width = std::max(size.x - 2, 1);
    const int first = std::max(cursor - width + 1, 0);
    const TColorAttr color = getColor(focused ? 2 : 1)[0];
    TDrawBuffer b;
    b.moveChar(0, ' ', color, size.x);
    const bool selected = focused && selStart < selEnd;
    for (int i = first; i < length && i - first < width; ++i)
        b.moveStr(i - first + 1, "•",
                  selected && i >= codepoints(data, selStart) &&
                          i < codepoints(data, selEnd)
                      ? getColor(3)[0]
                      : color);
    writeLine(0, 0, size.x, 1, b);
    setCursor(cursor - first + 1, 0);
}

void PasswordLine::handleEvent(TEvent &event)
{
    if (event.what == evKeyDown && revealable &&
        event.keyDown.keyCode == kbCtrlR) {
        setRevealed(!revealed_);
        clearEvent(event);
        return;
    }
    if (event.what == evCommand && !revealed_ &&
        (event.message.command == cmCopy || event.message.command == cmCut))
        return;
    LineEdit::handleEvent(event);
}

SearchLine::SearchLine(const TRect &bounds, std::string placeholder, int limit)
    : LineEdit(bounds, limit), placeholder_(std::move(placeholder))
{
}

void SearchLine::setText(const std::string &text)
{
    replaceText(text);
}

void SearchLine::clear()
{
    replaceText({});
    changed();
}

void SearchLine::changed()
{
    if (onChange)
        onChange(data);
    notifyOwner();
}

void SearchLine::draw()
{
    TInputLine::draw();
    if (data[0] == '\0')
        overlay(1, placeholder_);
    else
        overlay(size.x - 1, "✕");
}

void SearchLine::handleEvent(TEvent &event)
{
    if (event.what == evKeyDown && (state & sfFocused)) {
        if (event.keyDown.keyCode == kbEsc && data[0] != '\0') {
            clear();
            clearEvent(event);
            return;
        }
        if (event.keyDown.keyCode == kbEnter && onSubmit) {
            onSubmit(data);
            clearEvent(event);
            return;
        }
    }
    if (event.what == evMouseDown && data[0] != '\0' &&
        makeLocal(event.mouse.where).x == size.x - 1) {
        select();
        clear();
        clearEvent(event);
        return;
    }
    const std::string before = data;
    LineEdit::handleEvent(event);
    if (before != data) {
        drawView();
        changed();
    }
}

} // namespace tvw
