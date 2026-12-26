#include "tvwidgets/scrollarea.h"

#include "background.h"

#include <algorithm>
#include <climits>

namespace tvw {

void TabContainer::noteTab(const TEvent &event)
{
    if (event.what == evKeyDown) {
        if (event.keyDown.keyCode == kbTab)
            pending_ = 1;
        else if (event.keyDown.keyCode == kbShiftTab)
            pending_ = -1;
    }
}

void TabContainer::applyTab(ushort aState, Boolean enable)
{
    if (!(aState & sfSelected))
        return;
    if (enable && pending_ != 0)
        enter(pending_ > 0);
    pending_ = 0;
}

bool TabContainer::handlePhase(TView &self, TEvent &event)
{
    TGroup *owner = self.owner;
    if (!owner || owner->phase == TView::phFocused)
        return false;
    if (owner->phase == TView::phPreProcess)
        noteTab(event);
    // The current view gets all three phases when the focus reaches it.
    if (owner->current != &self) {
        TView *user = forwardPhase(owner->phase, event);
        // TView::focus() stops at the first selected group, so a hot key
        // leading inside has to select this container itself.
        if (user && (dynamic_cast<TLabel *>(user) ||
                     ((user->state & sfSelected) &&
                      !dynamic_cast<TButton *>(user))))
            self.focus();
    }
    return true;
}

TabGroup::TabGroup(const TRect &bounds) : TGroup(bounds)
{
    options &= ~ofBuffered;
    options |= ofFirstClick | ofPreProcess | ofPostProcess;
}

void TabGroup::setState(ushort aState, Boolean enable)
{
    applyTab(aState, enable);
    TGroup::setState(aState, enable);
}

void TabGroup::enter(bool forward)
{
    const auto views = tabOrder();
    if (views.empty())
        return;
    TView *view = forward ? views.front() : views.back();
    if (auto *inner = dynamic_cast<TabContainer *>(view))
        inner->enter(forward);
    setCurrent(view, normalSelect);
}

TView *TabGroup::forwardPhase(TView::phaseType aPhase, TEvent &event)
{
    const ushort wanted =
        aPhase == phPreProcess ? ofPreProcess : ofPostProcess;
    const auto saved = phase;
    phase = aPhase;
    TView *user = nullptr;
    for (TView *view = first(); view && !user; view = view->nextView()) {
        // Hidden or disabled widgets, like a page behind a tab, get nothing.
        if (!(view->state & sfVisible) || (view->state & sfDisabled))
            continue;
        if (auto *inner = dynamic_cast<TabContainer *>(view)) {
            user = inner->forwardPhase(aPhase, event);
        } else if (view->options & wanted) {
            view->handleEvent(event);
            if (event.what == evNothing)
                user = view;
        }
    }
    phase = saved;
    return user;
}

void TabGroup::sizeLimits(TPoint &min, TPoint &max)
{
    min = TPoint{0, 0};
    max = TPoint{INT_MAX, INT_MAX};
}

Boolean TabGroup::valid(ushort command)
{
    // The focused widget only is asked before the focus leaves.
    if (command == cmReleasedFocus || !last)
        return TGroup::valid(command);
    TView *view = last; // the oldest one
    do {
        if (!view->valid(command))
            return False;
        view = view->prev();
    } while (view != last);
    return True;
}

std::vector<TView *> TabGroup::tabOrder()
{
    std::vector<TView *> views;
    forEach(
        [](TView *view, void *arg) {
            // A group with nothing to focus, like an empty page, is skipped.
            auto *group = dynamic_cast<TabGroup *>(view);
            if ((view->options & ofSelectable) &&
                (view->state & sfVisible) && !(view->state & sfDisabled) &&
                (!group || !group->tabOrder().empty()))
                static_cast<std::vector<TView *> *>(arg)->push_back(view);
        },
        &views);
    std::reverse(views.begin(), views.end());
    return views;
}

void TabGroup::selectFirst()
{
    const auto views = tabOrder();
    if (!views.empty())
        setCurrent(views.front(), normalSelect);
}

// False at either end: the focus then wraps inside, ready for the next visit,
// and the Tab key is left to the owner.
bool TabGroup::moveFocus(bool forward)
{
    const auto views = tabOrder();
    if (views.empty())
        return false;
    const auto it = std::find(views.begin(), views.end(), current);
    const bool atEnd =
        it == views.end() ||
        (forward ? it + 1 == views.end() : it == views.begin());
    if (atEnd) {
        setCurrent(forward ? views.front() : views.back(), normalSelect);
        return false;
    }
    TView *next = forward ? *(it + 1) : *(it - 1);
    if (auto *inner = dynamic_cast<TabContainer *>(next))
        inner->enter(forward);
    next->focus();
    return true;
}

void TabGroup::handleEvent(TEvent &event)
{
    if (handlePhase(*this, event))
        return;
    TGroup::handleEvent(event);
    if (event.what == evKeyDown &&
        (event.keyDown.keyCode == kbTab ||
         event.keyDown.keyCode == kbShiftTab) &&
        moveFocus(event.keyDown.keyCode == kbTab))
        clearEvent(event);
}

ScrollArea::ScrollArea(const TRect &bounds) : TGroup(bounds)
{
    options &= ~ofBuffered;
    options |= ofFirstClick | ofPreProcess | ofPostProcess;
    bar_ = new TScrollBar(TRect(size.x - 1, 0, size.x, size.y));
    insert(bar_);
    content_ = new TabGroup(TRect(0, 0, std::max(size.x - 1, 0), size.y));
    content_->insert(new Background(content_->getExtent()));
    insert(content_);
    layout();
}

void ScrollArea::add(TView *view)
{
    content_->insert(view);
    height_ = std::max(height_, view->origin.y + view->size.y);
    layout();
    content_->selectFirst();
    seen_ = deepestCurrent();
}

void ScrollArea::setContentHeight(int rows)
{
    height_ = std::max(rows, 0);
    layout();
}

void ScrollArea::layout()
{
    const int width = std::max(size.x - 1, 0);
    const int height = std::max(height_, static_cast<int>(size.y));
    const int maxTop = height - size.y;
    top_ = std::clamp(top_, 0, maxTop);

    // The background is the oldest child, i.e. the last one in Z-order.
    TView *background = content_->last;
    TRect area(0, 0, width, height);
    if (background)
        background->setBounds(area);

    // Not locate(): it would limit the height to the height of this area.
    TRect bounds(0, -top_, width, height - top_);
    content_->setBounds(bounds);
    content_->clip = content_->getExtent();

    TRect barBounds(size.x - 1, 0, size.x, size.y);
    bar_->setBounds(barBounds);
    bar_->setParams(top_, 0, maxTop, std::max(size.y - 1, 1), 1);
    drawView();
}

void ScrollArea::scrollTo(int top)
{
    const int maxTop = std::max(height_ - static_cast<int>(size.y), 0);
    top = std::clamp(top, 0, maxTop);
    if (top == top_)
        return;
    top_ = top;
    layout();
}

void ScrollArea::ensureVisible(TView *view)
{
    int y = 0;
    TView *walk = view;
    while (walk && walk != content_) {
        y += walk->origin.y;
        walk = walk->owner;
    }
    if (!walk)
        return;
    if (y < top_ || view->size.y >= size.y)
        scrollTo(y);
    else if (y + view->size.y > top_ + size.y)
        scrollTo(y + view->size.y - size.y);
}

TView *ScrollArea::deepestCurrent() const
{
    TView *view = content_ ? content_->current : nullptr;
    while (auto *group = dynamic_cast<TGroup *>(view)) {
        if (!group->current)
            break;
        view = group->current;
    }
    return view;
}

void ScrollArea::followFocus()
{
    TView *view = deepestCurrent();
    if (view == seen_)
        return;
    seen_ = view;
    if (view)
        ensureVisible(view);
}

TView *ScrollArea::forwardPhase(TView::phaseType aPhase, TEvent &event)
{
    return content_->forwardPhase(aPhase, event);
}

void ScrollArea::enter(bool forward)
{
    content_->enter(forward);
}

void ScrollArea::handleEvent(TEvent &event)
{
    if (handlePhase(*this, event))
        return;
    TGroup::handleEvent(event);

    if (event.what == evMouseWheel && mouseInView(event.mouse.where) &&
        (event.mouse.wheel == mwUp || event.mouse.wheel == mwDown)) {
        scrollTo(top_ + (event.mouse.wheel == mwUp ? -3 : 3));
        clearEvent(event);
    } else if (event.what == evBroadcast &&
               event.message.command == cmScrollBarChanged &&
               event.message.infoPtr == bar_) {
        scrollTo(bar_->value);
        clearEvent(event);
    }
    followFocus();
}

void ScrollArea::setState(ushort aState, Boolean enable)
{
    applyTab(aState, enable);
    TGroup::setState(aState, enable);
    // Ask the group, not seen_: that widget may have been removed since.
    if ((aState & sfFocused) && enable)
        if (TView *view = deepestCurrent())
            ensureVisible(view);
}

void ScrollArea::changeBounds(const TRect &bounds)
{
    setBounds(bounds);
    clip = getExtent();
    TRect content(0, -top_, std::max(size.x - 1, 0), 0);
    content.b.y = content.a.y + std::max(height_, static_cast<int>(size.y));
    content_->setBounds(content);
    layout();
    if (TView *view = deepestCurrent())
        ensureVisible(view);
}

} // namespace tvw
