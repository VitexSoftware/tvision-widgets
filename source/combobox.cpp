#include "tvwidgets/combobox.h"

#include "filterpopup.h"
#include "tvwidgets/commands.h"
#include "tvwidgets/listview.h"
#include "tvwidgets/popup.h"
#include "tvwidgets/textfold.h"
#include "tvwidgets/theme.h"

#include <algorithm>
#include <cstring>

namespace tvw {

using detail::FilterPopup;
using detail::printable;
using detail::putText;
using detail::widest;

namespace {

constexpr auto kTypeAheadReset = std::chrono::milliseconds(1000);

} // namespace

ComboBox::ComboBox(const TRect &bounds) : TView(bounds)
{
    options |= ofSelectable | ofFirstClick;
}

void ComboBox::setItems(std::vector<Item> items)
{
    model_.items = std::move(items);
    current_ = model_.items.empty() ? -1 : 0;
    typed_.clear();
    drawView();
}

void ComboBox::addItem(Item item)
{
    model_.items.push_back(std::move(item));
    if (current_ < 0)
        current_ = 0;
    drawView();
}

void ComboBox::setCurrentIndex(int index)
{
    current_ = index >= 0 && index < model_.count() ? index : -1;
    drawView();
}

std::string ComboBox::currentText() const
{
    return current_ < 0 ? std::string() : model_.items[current_].text;
}

std::string ComboBox::currentData() const
{
    return current_ < 0 ? std::string() : model_.items[current_].data;
}

bool ComboBox::setCurrentData(const std::string &data)
{
    for (int i = 0; i < model_.count(); ++i)
        if (model_.items[i].data == data) {
            setCurrentIndex(i);
            return true;
        }
    return false;
}

void ComboBox::choose(int index)
{
    if (index == current_ || index < 0 || index >= model_.count())
        return;
    setCurrentIndex(index);
    if (onChange)
        onChange(current_);
    message(owner, evBroadcast, cmValueChanged, this);
}

void ComboBox::step(int direction)
{
    for (int i = current_ + direction; i >= 0 && i < model_.count();
         i += direction)
        if (model_.enabled(i)) {
            choose(i);
            return;
        }
}

void ComboBox::search(const std::string &text)
{
    const auto now = std::chrono::steady_clock::now();
    if (now - typedAt_ > kTypeAheadReset)
        typed_.clear();
    typedAt_ = now;
    // A repeated first letter moves on to the next item starting with it.
    const bool first = typed_.empty();
    typed_ += text;
    const int n = model_.count();
    const int from = std::max(current_ + (first ? 1 : 0), 0);
    for (int k = 0; k < n; ++k) {
        const int i = (from + k) % n;
        if (model_.enabled(i) && foldedStartsWith(model_.items[i].text, typed_)) {
            choose(i);
            return;
        }
    }
}

void ComboBox::open()
{
    TGroup *group = Popup::host();
    if (!group || model_.items.empty())
        return;
    const int rows = std::min(model_.count(), maxVisibleItems);
    const TPoint wanted{std::max(size.x, widest(model_.items) + 4), rows + 2};
    const TRect bounds =
        placePopup(Popup::anchorOf(*this), wanted, group->size);

    auto *popup = new Popup(bounds);
    TScrollBar *bar = new TScrollBar(
        TRect(popup->size.x - 1, 1, popup->size.x, popup->size.y - 1));
    popup->insert(bar);
    auto *list = new ListView(
        TRect(1, 1, popup->size.x - 1, popup->size.y - 1), &model_, bar);
    list->activateOnClick = true;
    list->onActivate = [popup](int) { popup->endModal(cmOK); };
    popup->insert(list);
    list->select();
    list->setFocused(current_);

    const bool accepted = popup->exec() == cmOK;
    const int chosen = list->focused();
    TObject::destroy(popup);
    drawView();
    if (accepted)
        choose(chosen);
}

void ComboBox::draw()
{
    const bool focused = (state & sfFocused) != 0;
    const TColorAttr color = mapColor(focused ? 3 : 1);
    TDrawBuffer b;
    b.moveChar(0, ' ', color, static_cast<ushort>(size.x));
    if (current_ >= 0)
        b.moveStr(1, model_.items[current_].text, color,
                  static_cast<ushort>(std::max(size.x - 4, 0)));
    b.moveStr(static_cast<ushort>(std::max(size.x - 2, 0)), "▼",
              focused ? color : mapColor(4));
    writeLine(0, 0, static_cast<short>(size.x), 1, b);
}

void ComboBox::handleEvent(TEvent &event)
{
    TView::handleEvent(event);

    if (event.what == evMouseDown) {
        clearEvent(event);
        open();
    } else if (event.what == evKeyDown) {
        const bool searching =
            !typed_.empty() &&
            std::chrono::steady_clock::now() - typedAt_ <= kTypeAheadReset;
        switch (event.keyDown.keyCode) {
        case kbAltDown:
        case kbEnter:
            clearEvent(event);
            open();
            return;
        case kbUp:
            step(-1);
            break;
        case kbDown:
            step(1);
            break;
        default:
            if (!printable(event))
                return;
            if (event.keyDown.text[0] == ' ' && !searching) {
                clearEvent(event);
                open();
                return;
            }
            search(std::string(event.keyDown.text, event.keyDown.textLength));
        }
        clearEvent(event);
    }
}

void ComboBox::setState(ushort aState, Boolean enable)
{
    TView::setState(aState, enable);
    if (aState & (sfFocused | sfActive | sfSelected))
        drawView();
}

TPalette &ComboBox::getPalette() const
{
    static TPalette palette("\x13\x13\x14\x15", 4); // as TInputLine
    return palette;
}

TColorAttr ComboBox::mapColor(uchar index)
{
    TColorAttr color;
    const Role role = index == 4   ? Role::FieldArrow
                      : index == 3 ? Role::FieldFocused
                                   : Role::Field;
    if (index >= 1 && index <= 4 && themeColor(role, color))
        return color;
    return TView::mapColor(index);
}

EditableComboBox::EditableComboBox(const TRect &bounds, int limit)
    : TInputLine(bounds, limit + 1)
{
}

void EditableComboBox::setItems(std::vector<Item> items)
{
    items_ = std::move(items);
}

void EditableComboBox::setProvider(Provider provider, int delayMs)
{
    provider_ = std::move(provider);
    delayMs_ = delayMs;
}

void EditableComboBox::setText(const std::string &text,
                               const std::string &itemData)
{
    chosenData_ = itemData;
    putText(*this, text);
    keptText_ = data;
    keptData_ = itemData;
    edited_ = false;
}

void EditableComboBox::revert()
{
    if (allowCustomText || !edited_ || data[0] == '\0')
        return;
    const std::string text = keptText_, itemData = keptData_;
    setText(text, itemData);
    changed();
}

void EditableComboBox::setState(ushort aState, Boolean enable)
{
    TInputLine::setState(aState, enable);
    // The drop-down takes the focus too; that is not leaving the field.
    if ((aState & sfFocused) && !enable && !opening_)
        revert();
}

void EditableComboBox::changed()
{
    if (onChange)
        onChange();
    message(owner, evBroadcast, cmValueChanged, this);
}

void EditableComboBox::open(const std::string *typed)
{
    TGroup *group = Popup::host();
    if (!group)
        return;
    const std::string before = data;
    const int rows =
        provider_ ? maxVisibleItems
                  : std::clamp(static_cast<int>(items_.size()), 1,
                               maxVisibleItems);
    TPoint wanted{
        std::min(std::max(size.x + 2, widest(items_) + 4), group->size.x),
        std::min(rows + 3, group->size.y)};
    // The query line of the popup lies over this field.
    const TRect field = Popup::anchorOf(*this);
    const int x = std::clamp(field.a.x - 1, 0, group->size.x - wanted.x);
    // Rather a shorter list than a query line far from the field.
    const int below = group->size.y - std::max(field.a.y - 1, 0);
    if (below >= 6)
        wanted.y = std::min(wanted.y, below);
    const int y = std::clamp(field.a.y - 1, 0, group->size.y - wanted.y);

    auto *popup = new FilterPopup(TRect(x, y, x + wanted.x, y + wanted.y),
                                  items_, provider_, delayMs_, maxLen);
    if (typed)
        popup->startTyped(*typed);
    else
        popup->start(before);

    opening_ = true;
    const bool accepted = popup->exec() == cmOK;
    opening_ = false;
    popup->flush();
    std::string text = before;
    std::string itemData = chosenData_;
    const Item *item = popup->current();
    if (accepted && (popup->picked || popup->edited || popup->moved)) {
        if (item && item->enabled && !popup->asTyped) {
            text = item->text;
            itemData = item->data;
        } else if (allowCustomText) {
            text = popup->query();
            itemData.clear();
        }
    }
    TObject::destroy(popup);

    const bool differs = text != before || itemData != chosenData_;
    // An untouched text keeps its "edited in place" state.
    if (differs) {
        setText(text, itemData);
        changed();
    }
}

void EditableComboBox::draw()
{
    TInputLine::draw();
    TColorAttr color;
    if (!themeColor(Role::FieldArrow, color))
        color = mapColor(4);
    TDrawBuffer b;
    b.moveStr(0, "▼", color);
    writeLine(static_cast<short>(size.x - 1), 0, 1, 1, b);
}

void EditableComboBox::handleEvent(TEvent &event)
{
    if (event.what == evMouseDown &&
        makeLocal(event.mouse.where).x == size.x - 1) {
        if (!(state & sfSelected))
            select();
        clearEvent(event);
        open();
        return;
    }
    if (event.what == evKeyDown && (event.keyDown.keyCode == kbAltDown ||
                                    event.keyDown.keyCode == kbDown)) {
        clearEvent(event);
        open();
        return;
    }
    if (event.what == evKeyDown && event.keyDown.keyCode == kbEnter)
        revert(); // left to the dialog's default button
    const bool typing = event.what == evKeyDown && printable(event);
    const std::string before = data;
    TInputLine::handleEvent(event);
    if (before == data)
        return;
    if (typing && Popup::host()) {
        const std::string typed = data;
        putText(*this, before); // Esc in the popup restores the old value
        open(&typed);
    } else {
        chosenData_.clear();
        edited_ = true;
        changed();
    }
}

} // namespace tvw
