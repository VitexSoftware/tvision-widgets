#include "tvwidgets/pillbox.h"

#include "filterpopup.h"
#include "tvwidgets/commands.h"
#include "tvwidgets/theme.h"

#include <algorithm>
#include <cstdlib>

namespace tvw {

namespace {

constexpr int kPadding = 4; // " text × "
constexpr int kLockedPadding = 2;
constexpr int kQueryLimit = 255;

// 'text' cut to 'width' columns, with an ellipsis if something is left out.
std::string fit(const std::string &text, int width)
{
    if (strwidth(text) <= width)
        return text;
    std::string cut = text;
    while (!cut.empty() && strwidth(cut) > width - 1) {
        while (cut.size() > 1 &&
               (static_cast<unsigned char>(cut.back()) & 0xC0) == 0x80)
            cut.pop_back();
        cut.pop_back();
    }
    return cut + "…";
}

} // namespace

PillBox::PillBox(const TRect &bounds, TScrollBar *vScrollBar)
    : TView(bounds), bar_(vScrollBar)
{
    options |= ofSelectable | ofFirstClick;
    eventMask |= evBroadcast | evMouseWheel;
    relayout();
}

int PillBox::find(const std::string &data) const
{
    for (std::size_t i = 0; i < items_.size(); ++i)
        if (items_[i].data == data)
            return static_cast<int>(i);
    return -1;
}

bool PillBox::isSelected(const std::string &data) const
{
    for (int i : selected_)
        if (items_[i].data == data)
            return true;
    return false;
}

std::vector<Item> PillBox::available() const
{
    std::vector<Item> result;
    for (const Item &item : items_)
        if (item.enabled && !isSelected(item.data))
            result.push_back(item);
    return result;
}

void PillBox::setItems(std::vector<Item> items)
{
    const std::vector<std::string> kept = selectedData();
    items_ = std::move(items);
    for (Item &item : items_)
        if (item.data.empty())
            item.data = item.text;
    selected_.clear();
    setSelectedData(kept);
}

std::vector<std::string> PillBox::selectedData() const
{
    std::vector<std::string> data;
    for (int i : selected_)
        data.push_back(items_[i].data);
    return data;
}

bool PillBox::setSelectedData(const std::vector<std::string> &data)
{
    bool all = true;
    selected_.clear();
    for (const std::string &key : data) {
        const int i = find(key);
        if (i < 0)
            all = false;
        else if (!isSelected(key))
            selected_.push_back(i);
    }
    cursor_ = count();
    relayout();
    return all;
}

void PillBox::relayout()
{
    const int width = std::max(static_cast<int>(size.x), 1);
    int x = 0, row = 0;
    places_.clear();
    auto place = [&](int wanted) {
        if (x > 0 && x + wanted > width) {
            x = 0;
            ++row;
        }
        places_.push_back({x, row, std::min(wanted, width)});
        x += wanted + 1;
    };
    for (int i : selected_)
        place(strwidth(items_[i].text) +
              (items_[i].enabled ? kPadding : kLockedPadding));
    place(1);
    cursor_ = std::clamp(cursor_, 0, count());
    scrollIntoView();
    drawView();
}

void PillBox::scrollIntoView()
{
    const int height = std::max(static_cast<int>(size.y), 1);
    const int row = places_[cursor_].row;
    int top = std::min(top_, std::max(rows() - height, 0));
    if (row < top)
        top = row;
    else if (row >= top + height)
        top = row - height + 1;
    top_ = top;
    updateScrollBar();
}

void PillBox::scrollTo(int top)
{
    top = std::clamp(top, 0, std::max(rows() - static_cast<int>(size.y), 0));
    if (top == top_)
        return;
    top_ = top;
    updateScrollBar();
    drawView();
}

void PillBox::updateScrollBar()
{
    if (bar_)
        bar_->setParams(top_, 0,
                        std::max(rows() - static_cast<int>(size.y), 0),
                        std::max(size.y - 1, 1), 1);
}

void PillBox::moveTo(int index)
{
    cursor_ = std::clamp(index, 0, count());
    scrollIntoView();
    drawView();
}

// To the place closest to the current column, 'delta' rows away.
void PillBox::moveRows(int delta)
{
    const Place from = places_[cursor_];
    const int row = std::clamp(from.row + delta, 0, rows() - 1);
    if (row == from.row)
        return;
    int best = cursor_, distance = -1;
    for (int i = 0; i <= count(); ++i) {
        if (places_[i].row != row)
            continue;
        const int d = std::abs(places_[i].x - from.x);
        if (distance < 0 || d < distance) {
            best = i;
            distance = d;
        }
    }
    moveTo(best);
}

void PillBox::remove(int index)
{
    if (index < 0 || index >= count() || !items_[selected_[index]].enabled)
        return;
    selected_.erase(selected_.begin() + index);
    if (cursor_ > index)
        --cursor_;
    relayout();
    changed();
}

void PillBox::changed()
{
    if (onChange)
        onChange();
    message(owner, evBroadcast, cmValueChanged, this);
}

void PillBox::open(const std::string *typed)
{
    TGroup *group = Popup::host();
    const std::vector<Item> items = available();
    if (!group || items.empty())
        return;
    moveTo(count());

    const Place slot = places_[count()];
    const int shown =
        std::clamp(static_cast<int>(items.size()), 1, maxVisibleItems);
    TPoint wanted{std::min(std::max(detail::widest(items) + 4, 24),
                           static_cast<int>(group->size.x)),
                  std::min(shown + 3, static_cast<int>(group->size.y))};
    // The query line of the popup lies over the adding slot.
    const TRect field = Popup::anchorOf(*this);
    const int left = field.a.x + slot.x;
    const int line = field.a.y + slot.row - top_;
    const int x = std::clamp(left - 1, 0, group->size.x - wanted.x);
    // Rather a shorter list than a query line far from the slot.
    const int below = group->size.y - std::max(line - 1, 0);
    if (below >= 6)
        wanted.y = std::min(static_cast<int>(wanted.y), below);
    const int y = std::clamp(line - 1, 0, group->size.y - wanted.y);

    const EditableComboBox::Provider none;
    auto *popup = new detail::FilterPopup(
        TRect(x, y, x + wanted.x, y + wanted.y), items, none, 0, kQueryLimit);
    if (typed)
        popup->startTyped(*typed);
    else
        popup->start("");

    const bool accepted = popup->exec() == cmOK;
    std::string chosen;
    const Item *item = popup->current();
    if (accepted && !popup->asTyped && item && item->enabled)
        chosen = item->data;
    TObject::destroy(popup);
    drawView();

    const int index = chosen.empty() ? -1 : find(chosen);
    if (index < 0 || isSelected(chosen))
        return;
    selected_.push_back(index);
    cursor_ = count();
    relayout();
    changed();
}

void PillBox::draw()
{
    const bool focused = (state & sfFocused) != 0;
    const TColorAttr field = mapColor(focused ? 2 : 1);
    bool cursorShown = false;
    TDrawBuffer b;
    for (int y = 0; y < size.y; ++y) {
        b.moveChar(0, ' ', field, static_cast<ushort>(size.x));
        for (int i = 0; i < count(); ++i) {
            const Place &p = places_[i];
            if (p.row != top_ + y)
                continue;
            const Item &item = items_[selected_[i]];
            const int padding = item.enabled ? kPadding : kLockedPadding;
            const TColorAttr color = mapColor(focused && i == cursor_ ? 4 : 3);
            b.moveChar(static_cast<ushort>(p.x), ' ', color,
                       static_cast<ushort>(p.width));
            const std::string text =
                fit(item.text, std::max(p.width - padding, 1));
            b.moveStr(static_cast<ushort>(p.x + 1), text, color);
            if (item.enabled && p.width >= kPadding)
                b.moveStr(static_cast<ushort>(p.x + p.width - 2), "×", color);
        }
        writeLine(0, static_cast<short>(y), static_cast<short>(size.x), 1, b);
    }
    const Place &slot = places_[count()];
    if (cursor_ == count() && slot.row >= top_ && slot.row < top_ + size.y) {
        setCursor(slot.x, slot.row - top_);
        cursorShown = true;
    }
    if (cursorShown)
        showCursor();
    else
        hideCursor();
}

void PillBox::click(TPoint where)
{
    const int row = top_ + where.y;
    for (int i = 0; i < count(); ++i) {
        const Place &p = places_[i];
        if (p.row != row || where.x < p.x || where.x >= p.x + p.width)
            continue;
        if (where.x == p.x + p.width - 2 && items_[selected_[i]].enabled)
            remove(i);
        else
            moveTo(i);
        return;
    }
    moveTo(count());
    open();
}

void PillBox::handleEvent(TEvent &event)
{
    TView::handleEvent(event);

    if (event.what == evMouseDown) {
        const TPoint where = makeLocal(event.mouse.where);
        clearEvent(event);
        click(where);
    } else if (event.what == evMouseWheel && mouseInView(event.mouse.where)) {
        if (event.mouse.wheel == mwUp)
            scrollTo(top_ - 1);
        else if (event.mouse.wheel == mwDown)
            scrollTo(top_ + 1);
        clearEvent(event);
    } else if (event.what == evKeyDown) {
        const int page = std::max(static_cast<int>(size.y), 1);
        // With nothing left to add, the keys are left to the dialog.
        const bool more = !available().empty();
        switch (event.keyDown.keyCode) {
        case kbLeft:  moveTo(cursor_ - 1); break;
        case kbRight: moveTo(cursor_ + 1); break;
        case kbHome:  moveTo(0); break;
        case kbEnd:   moveTo(count()); break;
        case kbUp:    moveRows(-1); break;
        case kbDown:  moveRows(1); break;
        case kbPgUp:  moveRows(-page); break;
        case kbPgDn:  moveRows(page); break;
        case kbDel:   remove(cursor_); break;
        case kbBack:  remove(cursor_ == count() ? count() - 1 : cursor_); break;
        case kbAltDown:
        case kbEnter:
            if (!more)
                return;
            clearEvent(event);
            open();
            return;
        default: {
            if (!more || !detail::printable(event))
                return;
            const std::string typed(event.keyDown.text,
                                    event.keyDown.textLength);
            clearEvent(event);
            if (typed == " ")
                open();
            else
                open(&typed);
            return;
        }
        }
        clearEvent(event);
    } else if (event.what == evBroadcast && bar_ &&
               event.message.command == cmScrollBarChanged &&
               event.message.infoPtr == bar_) {
        scrollTo(bar_->value);
    }
}

void PillBox::setState(ushort aState, Boolean enable)
{
    TView::setState(aState, enable);
    if (aState & (sfFocused | sfActive | sfSelected))
        drawView();
}

void PillBox::changeBounds(const TRect &bounds)
{
    setBounds(bounds);
    relayout();
}

TPalette &PillBox::getPalette() const
{
    // Field (TInputLine), pill (cluster), pill under the cursor (selection).
    static TPalette palette("\x13\x13\x10\x14", 4);
    return palette;
}

TColorAttr PillBox::mapColor(uchar index)
{
    static constexpr Role roles[] = {Role::Field, Role::FieldFocused,
                                     Role::Pill, Role::PillFocused};
    TColorAttr color;
    if (index >= 1 && index <= 4 && themeColor(roles[index - 1], color))
        return color;
    return TView::mapColor(index);
}

} // namespace tvw
