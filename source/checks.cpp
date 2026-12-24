#include "tvwidgets/checks.h"

#include "tvwidgets/commands.h"
#include "tvwidgets/theme.h"

#include <algorithm>
#include <cctype>

namespace tvw {

CheckBox::CheckBox(const TRect &bounds, std::string label)
    : TView(bounds), label_(std::move(label))
{
    options |= ofSelectable | ofFirstClick | ofPreProcess | ofPostProcess;
}

void CheckBox::setCheckState(CheckState state)
{
    state_ = state;
    drawView();
}

void CheckBox::setChecked(bool checked)
{
    setCheckState(checked ? CheckState::Checked : CheckState::Unchecked);
}

void CheckBox::toggle()
{
    if (state & sfDisabled)
        return;
    CheckState next = CheckState::Checked;
    if (state_ == CheckState::Checked)
        next = tristate ? CheckState::Partial : CheckState::Unchecked;
    else if (state_ == CheckState::Partial && tristate)
        next = CheckState::Unchecked;
    setCheckState(next);
    if (onChange)
        onChange(state_);
    message(owner, evBroadcast, cmValueChanged, this);
}

ushort CheckBox::dataSize()
{
    return sizeof(ushort);
}

void CheckBox::getData(void *rec)
{
    *static_cast<ushort *>(rec) = static_cast<ushort>(state_);
}

void CheckBox::setData(void *rec)
{
    const ushort value = *static_cast<ushort *>(rec);
    setCheckState(value <= 2 ? static_cast<CheckState>(value)
                             : CheckState::Unchecked);
}

void CheckBox::draw()
{
    const bool focused = (state & sfFocused) != 0;
    const TAttrPair color = getColor(focused ? 0x0402 : 0x0301);
    TDrawBuffer b;
    b.moveChar(0, ' ', color[0], size.x);
    b.moveStr(0,
              state_ == CheckState::Checked   ? "[X] "
              : state_ == CheckState::Partial ? "[-] "
                                              : "[ ] ",
              color[0]);
    b.moveCStr(4, label_, color);
    writeLine(0, 0, size.x, 1, b);
    setCursor(1, 0);
}

void CheckBox::handleEvent(TEvent &event)
{
    TView::handleEvent(event);
    if (event.what == evMouseDown) {
        while (mouseEvent(event, evMouseMove)) {
        }
        if (mouseInView(event.mouse.where))
            toggle();
        clearEvent(event);
    } else if (event.what == evKeyDown) {
        const char hot = hotKey(label_.c_str());
        const bool accelerator =
            hot && (event.keyDown.keyCode == getAltCode(hot) ||
                    (owner && owner->phase == phPostProcess &&
                     std::toupper(static_cast<unsigned char>(
                         event.keyDown.charScan.charCode)) == hot));
        const bool space = (state & sfFocused) &&
                           event.keyDown.textLength == 1 &&
                           event.keyDown.text[0] == ' ';
        if (accelerator || space) {
            if (accelerator)
                focus();
            toggle();
            clearEvent(event);
        }
    }
}

void CheckBox::setState(ushort aState, Boolean enable)
{
    TView::setState(aState, enable);
    if (aState & (sfFocused | sfDisabled))
        drawView();
}

TPalette &CheckBox::getPalette() const
{
    // cpCluster: normal, selected, shortcut, selected shortcut, disabled.
    static TPalette palette("\x10\x11\x12\x12\x1F", 5);
    return palette;
}

TColorAttr CheckBox::mapColor(uchar index)
{
    TColorAttr color;
    const Role role = index == 2 || index == 4 ? Role::ListFocused : Role::Frame;
    if (index >= 1 && index <= 4 && themeColor(role, color))
        return color;
    return TView::mapColor(index);
}

bool CheckList::Model::all() const
{
    return !checked.empty() &&
           std::all_of(checked.begin(), checked.end(), [](char c) { return c; });
}

int CheckList::Model::count() const
{
    return items.empty() ? 0 : static_cast<int>(items.size()) + fixed();
}

std::string CheckList::Model::text(int row) const
{
    if (row < fixed())
        return (all() ? "[X] " : "[ ] ") + master;
    return (checked[row - fixed()] ? "[X] " : "[ ] ") +
           items[row - fixed()].text;
}

bool CheckList::Model::enabled(int row) const
{
    return row < fixed() || items[row - fixed()].enabled;
}

CheckList::CheckList(const TRect &bounds, TScrollBar *vScrollBar,
                     std::string master)
    : ListView(bounds, nullptr, vScrollBar)
{
    model_.master = std::move(master);
    setModel(&model_);
}

void CheckList::setItems(std::vector<Item> items, bool checked)
{
    model_.items = std::move(items);
    model_.checked.assign(model_.items.size(), checked);
    setModel(&model_);
}

bool CheckList::isChecked(int index) const
{
    return index >= 0 && index < static_cast<int>(model_.checked.size()) &&
           model_.checked[index];
}

void CheckList::setChecked(int index, bool checked)
{
    if (index >= 0 && index < static_cast<int>(model_.checked.size())) {
        model_.checked[index] = checked;
        drawView();
    }
}

void CheckList::checkAll(bool checked)
{
    for (std::size_t i = 0; i < model_.checked.size(); ++i)
        if (model_.items[i].enabled)
            model_.checked[i] = checked;
    drawView();
}

std::vector<std::string> CheckList::checkedData() const
{
    std::vector<std::string> data;
    for (std::size_t i = 0; i < model_.items.size(); ++i)
        if (model_.checked[i])
            data.push_back(model_.items[i].data);
    return data;
}

void CheckList::changed()
{
    drawView();
    if (onChange)
        onChange();
    message(owner, evBroadcast, cmValueChanged, this);
}

void CheckList::toggle(int row)
{
    if (row < 0 || row >= model_.count() || !model_.enabled(row))
        return;
    if (row < model_.fixed())
        checkAll(!model_.all());
    else
        model_.checked[row - model_.fixed()] ^= 1;
    changed();
}

void CheckList::handleEvent(TEvent &event)
{
    if (event.what == evKeyDown) {
        if (event.keyDown.textLength == 1 && event.keyDown.text[0] == ' ') {
            toggle(focused());
            clearEvent(event);
            return;
        }
        if (event.keyDown.keyCode == kbEnter)
            return; // left to the dialog's default button
    } else if (event.what == evMouseDown) {
        const int row = topItem() + makeLocal(event.mouse.where).y;
        ListView::handleEvent(event);
        if (row == focused())
            toggle(row);
        return;
    }
    ListView::handleEvent(event);
}

} // namespace tvw
