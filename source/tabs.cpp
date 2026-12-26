#include "tvwidgets/tabs.h"

#include "tvwidgets/commands.h"
#include "tvwidgets/theme.h"

#include "background.h"

#include <algorithm>
#include <cctype>

namespace tvw {

namespace {
constexpr int kBarHeight = 2; // the tabs and the line under them
} // namespace

class TabWidget::Bar : public TView {
public:
    Bar(const TRect &bounds, TabWidget &tabs) : TView(bounds), tabs_(tabs)
    {
        options |= ofSelectable | ofFirstClick | ofPostProcess;
        eventMask |= evBroadcast;
    }

    void draw() override
    {
        const bool focused = (state & sfFocused) != 0;
        layout();
        TDrawBuffer b;
        b.moveChar(0, ' ', mapColor(1), static_cast<ushort>(size.x));
        for (int i = first_; i < tabs_.count(); ++i) {
            const int x = position(i);
            if (x >= right())
                break;
            const bool chosen = i == tabs_.index_;
            const ushort pair = chosen ? (focused ? 0x0707 : 0x0606) : 0x0302;
            const TColorAttr text = mapColor(pair & 0xFF);
            const TAttrPair colors(text, mapColor(pair >> 8));
            const int w = std::min(width(i), right() - x);
            b.moveChar(static_cast<ushort>(x), ' ', text,
                       static_cast<ushort>(w));
            b.moveCStr(static_cast<ushort>(x + 1), tabs_.labels_[i].c_str(),
                       colors, static_cast<ushort>(std::max(w - 1, 0)));
            if (chosen)
                setCursor(x + 1, 0);
        }
        if (first_ > 0)
            b.moveStr(0, "◄", mapColor(1));
        if (hiddenRight())
            b.moveStr(static_cast<ushort>(size.x - 1), "►", mapColor(1));
        writeLine(0, 0, static_cast<short>(size.x), 1, b);

        TDrawBuffer line;
        for (int x = 0; x < size.x; ++x)
            line.moveStr(static_cast<ushort>(x), "─", mapColor(4));
        writeLine(0, 1, static_cast<short>(size.x), 1, line);
    }

    void handleEvent(TEvent &event) override
    {
        TView::handleEvent(event); // a click focuses the row
        if (event.what == evMouseDown) {
            click(makeLocal(event.mouse.where));
            clearEvent(event);
        } else if (event.what == evKeyDown) {
            key(event);
        }
    }

    void setState(ushort aState, Boolean enable) override
    {
        TView::setState(aState, enable);
        if (aState & (sfFocused | sfActive | sfSelected))
            drawView();
    }

    TColorAttr mapColor(uchar index) override
    {
        static constexpr Role roles[] = {Role::Tab, Role::TabCurrent,
                                         Role::TabFocused};
        const int role = index == 2 || index == 3 ? 0
                         : index == 6             ? 1
                         : index == 7             ? 2
                                                  : -1;
        TColorAttr color;
        if (role >= 0 && themeColor(roles[role], color))
            return color;
        return TView::mapColor(index);
    }

    TPalette &getPalette() const override
    {
        // Static text, label, label hot key, frame, unused, current tab
        // (input line), current tab focused (selected text).
        static TPalette palette("\x06\x07\x09\x06\x06\x13\x14", 7);
        return palette;
    }

private:
    int width(int i) const { return cstrlen(tabs_.labels_[i].c_str()) + 2; }

    // Columns of the first and behind the last usable cell of the tabs.
    int left() const { return first_ > 0 ? 2 : 0; }
    int right() const { return hiddenRight() ? size.x - 2 : size.x; }

    int position(int index) const
    {
        int x = left();
        for (int i = first_; i < index; ++i)
            x += width(i) + 1;
        return x;
    }

    int total(int from) const
    {
        int sum = 0;
        for (int i = from; i < tabs_.count(); ++i)
            sum += width(i) + (i > from ? 1 : 0);
        return sum;
    }

    bool hiddenRight() const { return total(first_) > size.x - left(); }

    // Scrolls so that the current tab is visible.
    void layout()
    {
        const int current = std::max(tabs_.index_, 0);
        first_ = std::clamp(first_, 0, current);
        while (first_ < current &&
               position(current) + width(current) > right())
            ++first_;
        while (first_ > 0 && total(first_ - 1) <= size.x - (first_ > 1 ? 2 : 0))
            --first_;
    }

    void click(TPoint where)
    {
        if (where.y != 0)
            return;
        if (first_ > 0 && where.x < left()) {
            tabs_.change(tabs_.index_ - 1);
            return;
        }
        if (hiddenRight() && where.x >= right()) {
            tabs_.change(tabs_.index_ + 1);
            return;
        }
        for (int i = first_; i < tabs_.count(); ++i) {
            const int x = position(i);
            if (where.x >= x && where.x < x + width(i)) {
                tabs_.change(i);
                return;
            }
        }
    }

    void key(TEvent &event)
    {
        const ushort code = event.keyDown.keyCode;
        for (int i = 0; i < tabs_.count(); ++i) {
            const char hot = hotKey(tabs_.labels_[i].c_str());
            // Only ASCII letters and digits have key codes.
            if (!std::isalnum(static_cast<unsigned char>(hot)))
                continue;
            // A plain letter counts on the focused row only, so that it does
            // not switch pages while the focus is elsewhere.
            const bool plain =
                (state & sfFocused) &&
                std::toupper(static_cast<unsigned char>(
                    event.keyDown.charScan.charCode)) == hot;
            if (code == getAltCode(hot) || plain) {
                focus();
                if (state & sfSelected)
                    tabs_.change(i);
                clearEvent(event);
                return;
            }
        }
        if (!(state & sfFocused) || tabs_.count() == 0)
            return;
        const int n = tabs_.count();
        switch (code) {
        case kbLeft:  tabs_.change((tabs_.index_ + n - 1) % n); break;
        case kbRight: tabs_.change((tabs_.index_ + 1) % n); break;
        case kbHome:  tabs_.change(0); break;
        case kbEnd:   tabs_.change(n - 1); break;
        default:      return;
        }
        clearEvent(event);
    }

    TabWidget &tabs_;
    int first_ = 0; // first visible tab
};

TabWidget::TabWidget(const TRect &bounds) : TabGroup(bounds)
{
    background_ = new Background(getExtent());
    insert(background_);
    bar_ = new Bar(TRect(0, 0, size.x, kBarHeight), *this);
    insert(bar_);
    selectFirst();
}

TRect TabWidget::pageRect() const
{
    return TRect(0, kBarHeight, size.x, std::max<int>(size.y, kBarHeight));
}

int TabWidget::addTab(const std::string &label, TView *page)
{
    labels_.push_back(label);
    pages_.push_back(page);
    page->growMode = 0;
    TRect area = pageRect();
    page->changeBounds(area);
    if (index_ < 0) {
        index_ = 0;
    } else {
        // Disabled, or it would still get the hot keys.
        page->setState(sfDisabled, True);
        page->hide();
    }
    TView *before = current;
    insert(page);
    if (before)
        setCurrent(before, normalSelect);
    bar_->drawView();
    return count() - 1;
}

TView *TabWidget::page(int index) const
{
    return index >= 0 && index < count() ? pages_[index] : nullptr;
}

void TabWidget::setCurrentIndex(int index)
{
    if (index == index_ || index < 0 || index >= count())
        return;
    TView *old = pages_[index_];
    TView *next = pages_[index];
    TView *before = current;
    const bool inside = before == old;
    if (inside)
        setCurrent(bar_, normalSelect);
    index_ = index;
    old->setState(sfDisabled, True);
    old->hide();
    next->setState(sfDisabled, False);
    next->show();
    // The focus stays where it was: inside the pages or outside of them.
    auto *group = dynamic_cast<TabGroup *>(next);
    const bool focusable =
        (next->options & ofSelectable) && (!group || !group->tabOrder().empty());
    if (inside && focusable) {
        if (auto *container = dynamic_cast<TabContainer *>(next))
            container->enter(true);
        setCurrent(next, normalSelect);
    } else {
        setCurrent(inside || !before ? bar_ : before, normalSelect);
    }
    bar_->drawView();
}

void TabWidget::change(int index)
{
    if (index == index_ || index < 0 || index >= count())
        return;
    // The page being left may refuse (validation).
    if (current == pages_[index_] && !pages_[index_]->valid(cmReleasedFocus))
        return;
    setCurrentIndex(index);
    if (onChange)
        onChange(index_);
    message(owner, evBroadcast, cmValueChanged, this);
}

void TabWidget::handleEvent(TEvent &event)
{
    TabGroup::handleEvent(event);
    if (event.what != evKeyDown || (owner && owner->phase != phFocused) ||
        count() == 0)
        return;
    const ushort code = event.keyDown.keyCode;
    if (code != kbCtrlPgUp && code != kbCtrlPgDn)
        return;
    change((index_ + (code == kbCtrlPgDn ? 1 : count() - 1)) % count());
    clearEvent(event);
}

void TabWidget::changeBounds(const TRect &bounds)
{
    setBounds(bounds);
    clip = getExtent();
    TRect all = getExtent();
    background_->setBounds(all);
    TRect bar(0, 0, size.x, kBarHeight);
    bar_->setBounds(bar);
    for (TView *view : pages_) {
        TRect area = pageRect();
        view->changeBounds(area);
    }
    drawView();
}

Boolean TabWidget::valid(ushort command)
{
    if (command == cmValid || command == cmReleasedFocus)
        return TabGroup::valid(command);
    for (int i = 0; i < count(); ++i)
        if (!pages_[i]->valid(command)) {
            setCurrentIndex(i);
            return False;
        }
    return True;
}

} // namespace tvw
