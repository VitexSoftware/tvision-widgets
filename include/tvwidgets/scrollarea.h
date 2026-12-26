#pragma once

#include "tvwidgets/tv.h"

#include <vector>

namespace tvw {

// Container entered from one of its ends: the first widget by Tab, the last
// by Shift+Tab.
class TabContainer {
public:
    virtual ~TabContainer() = default;
    virtual void enter(bool forward) = 0;
    // Offers a pre- or post-process event (hot keys) to the widgets of a
    // container that does not have the focus. Returns the widget that used it.
    virtual TView *forwardPhase(TView::phaseType phase, TEvent &event) = 0;

protected:
    // Remembers the direction of a Tab seen before the focus moves.
    void noteTab(const TEvent &event);
    // True when 'event' came in a pre- or post-process phase of the owner.
    bool handlePhase(TView &self, TEvent &event);
    void applyTab(ushort aState, Boolean enable);

private:
    int pending_ = 0; // +1 Tab, -1 Shift+Tab
};

// Group whose widgets are walked by Tab / Shift+Tab before focus leaves it.
// Turbo Vision only does that for the direct children of a window.
class TabGroup : public TGroup, public TabContainer {
public:
    explicit TabGroup(const TRect &bounds);

    void handleEvent(TEvent &event) override;
    void setState(ushort aState, Boolean enable) override;
    void sizeLimits(TPoint &min, TPoint &max) override;
    // Asks the widgets in tab order, so the first invalid one is reported.
    Boolean valid(ushort command) override;
    void enter(bool forward) override;
    TView *forwardPhase(TView::phaseType phase, TEvent &event) override;

    // Selectable widgets in insertion (tab) order.
    std::vector<TView *> tabOrder();
    void selectFirst();

private:
    bool moveFocus(bool forward);
};

// Vertically scrolled viewport (QScrollArea). Widgets are placed in content
// coordinates; the view follows the focused one.
class ScrollArea : public TGroup, public TabContainer {
public:
    explicit ScrollArea(const TRect &bounds);

    void add(TView *view);
    TabGroup &content() { return *content_; }
    int contentHeight() const { return height_; }
    void setContentHeight(int rows);

    int scrollPosition() const { return top_; }
    void scrollTo(int top);
    void ensureVisible(TView *view);

    void handleEvent(TEvent &event) override;
    void setState(ushort aState, Boolean enable) override;
    void changeBounds(const TRect &bounds) override;
    void enter(bool forward) override;
    TView *forwardPhase(TView::phaseType phase, TEvent &event) override;

private:
    void layout();
    TView *deepestCurrent() const;
    void followFocus();

    TabGroup *content_;
    TScrollBar *bar_;
    int height_ = 0;
    int top_ = 0;
    TView *seen_ = nullptr;
};

} // namespace tvw
