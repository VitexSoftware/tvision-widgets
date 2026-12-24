#include "tvwidgets/listview.h"

#include "tvwidgets/commands.h"
#include "tvwidgets/theme.h"

#include <algorithm>

namespace tvw {

ListView::ListView(const TRect &bounds, const ListModel *model,
                   TScrollBar *vScrollBar)
    : TView(bounds), model_(model), bar_(vScrollBar)
{
    options |= ofSelectable | ofFirstClick;
    eventMask |= evBroadcast;
    reload();
}

void ListView::setModel(const ListModel *model)
{
    model_ = model;
    focused_ = -1;
    top_ = left_ = 0;
    reload();
}

void ListView::reload()
{
    focused_ = nearest(std::max(focused_, 0), 1);
    scrollIntoView();
    updateScrollBar();
    drawView();
}

bool ListView::selectable(int i) const
{
    return i >= 0 && i < count() && model_->enabled(i);
}

// First selectable row at 'from' or further in 'direction', else the other way.
int ListView::nearest(int from, int direction) const
{
    const int n = count();
    if (n == 0)
        return -1;
    from = std::clamp(from, 0, n - 1);
    for (int i = from; i >= 0 && i < n; i += direction)
        if (selectable(i))
            return i;
    for (int i = from; i >= 0 && i < n; i -= direction)
        if (selectable(i))
            return i;
    return -1;
}

void ListView::setFocused(int index)
{
    const int old = focused_;
    focused_ = nearest(index, 1);
    scrollIntoView();
    updateScrollBar();
    drawView();
    if (focused_ != old && onFocus)
        onFocus(focused_);
}

void ListView::move(int delta)
{
    if (count() == 0)
        return;
    const int target = std::clamp(focused_ + delta, 0, count() - 1);
    const int found = nearest(target, delta < 0 ? -1 : 1);
    if (found >= 0)
        setFocused(found);
}

void ListView::scrollIntoView()
{
    const int rows = std::max(size.y, 1);
    top_ = std::clamp(top_, 0, std::max(count() - rows, 0));
    if (focused_ < 0)
        return;
    if (focused_ < top_)
        top_ = focused_;
    else if (focused_ >= top_ + rows)
        top_ = focused_ - rows + 1;
}

void ListView::updateScrollBar()
{
    if (bar_)
        bar_->setParams(std::max(focused_, 0), 0, std::max(count() - 1, 0),
                        std::max(size.y - 1, 1), 1);
}

void ListView::activate()
{
    if (!selectable(focused_))
        return;
    if (onActivate)
        onActivate(focused_);
    else
        message(owner, evBroadcast, cmListActivated, this);
}

void ListView::draw()
{
    const bool showFocus = alwaysShowFocus || (state & sfFocused) != 0;
    TDrawBuffer b;
    for (int y = 0; y < size.y; ++y) {
        const int i = top_ + y;
        TColorAttr color = mapColor(1);
        if (i < count()) {
            if (!model_->enabled(i))
                color = mapColor(5);
            else if (i == focused_)
                color = mapColor(showFocus ? 3 : 4);
        }
        b.moveChar(0, ' ', color, static_cast<ushort>(size.x));
        if (i < count())
            b.moveStr(1, model_->text(i), color,
                      static_cast<ushort>(std::max(size.x - 2, 0)),
                      static_cast<ushort>(left_));
        writeLine(0, static_cast<short>(y), static_cast<short>(size.x), 1, b);
    }
}

void ListView::handleEvent(TEvent &event)
{
    TView::handleEvent(event);

    if (event.what == evMouseDown) {
        do {
            const TPoint mouse = makeLocal(event.mouse.where);
            const bool doubleClick = (event.mouse.eventFlags & meDoubleClick) != 0;
            const int i = top_ + mouse.y;
            if (mouseInView(event.mouse.where) && selectable(i)) {
                setFocused(i);
                if (doubleClick || activateOnClick) {
                    clearEvent(event);
                    activate();
                    return;
                }
            }
        } while (mouseEvent(event, evMouseMove));
        clearEvent(event);
    } else if (event.what == evMouseWheel && mouseInView(event.mouse.where)) {
        if (event.mouse.wheel == mwUp)
            move(-3);
        else if (event.mouse.wheel == mwDown)
            move(3);
        clearEvent(event);
    } else if (event.what == evKeyDown) {
        const int page = std::max(size.y - 1, 1);
        switch (event.keyDown.keyCode) {
        case kbUp:    move(-1); break;
        case kbDown:  move(1); break;
        case kbPgUp:  move(-page); break;
        case kbPgDn:  move(page); break;
        case kbHome:  setFocused(0); break;
        case kbEnd:   setFocused(nearest(count() - 1, -1)); break;
        case kbLeft:  left_ = std::max(left_ - 4, 0); drawView(); break;
        case kbRight: {
            int widest = 0;
            const int last = std::min(top_ + size.y, count());
            for (int i = top_; i < last; ++i)
                widest = std::max(widest, strwidth(model_->text(i)));
            left_ = std::min(left_ + 4, std::max(widest - size.x + 2, 0));
            drawView();
            break;
        }
        case kbEnter: activate(); break;
        default:
            return;
        }
        clearEvent(event);
    } else if (event.what == evBroadcast && bar_ &&
               event.message.command == cmScrollBarChanged &&
               event.message.infoPtr == bar_) {
        if (bar_->value != std::max(focused_, 0))
            setFocused(bar_->value);
    }
}

void ListView::setState(ushort aState, Boolean enable)
{
    TView::setState(aState, enable);
    if (aState & (sfFocused | sfActive | sfSelected))
        drawView();
}

void ListView::changeBounds(const TRect &bounds)
{
    TView::changeBounds(bounds);
    scrollIntoView();
    updateScrollBar();
}

TPalette &ListView::getPalette() const
{
    // Same slots as TListViewer: normal, inactive, focused, selected, divider.
    static TPalette palette("\x1A\x1A\x1B\x1C\x1D", 5);
    return palette;
}

TColorAttr ListView::mapColor(uchar index)
{
    static constexpr Role roles[] = {Role::ListNormal, Role::ListNormal,
                                     Role::ListFocused, Role::ListFocused,
                                     Role::ListDisabled};
    TColorAttr color;
    if (index >= 1 && index <= 5 && themeColor(roles[index - 1], color))
        return color;
    return TView::mapColor(index);
}

} // namespace tvw
