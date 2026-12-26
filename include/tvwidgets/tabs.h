#pragma once

#include "tvwidgets/scrollarea.h"
#include "tvwidgets/tv.h"

#include <functional>
#include <string>
#include <vector>

namespace tvw {

// Pages switched by a row of tabs (QTabWidget). A tab is chosen by a click,
// by the hot key marked with ~ in its label, by the arrows on the focused tab
// row, or by Ctrl+PgUp / Ctrl+PgDn from inside a page. Tabs that do not fit
// are scrolled. onChange and cmValueChanged report changes made by the user
// only.
class TabWidget : public TabGroup {
public:
    explicit TabWidget(const TRect &bounds);

    // The page is owned and gets the bounds of pageRect(). Use a TabGroup (or
    // a layout) for several widgets. Returns the index of the tab.
    int addTab(const std::string &label, TView *page);

    int count() const { return static_cast<int>(pages_.size()); }
    int currentIndex() const { return index_; } // -1 without tabs
    void setCurrentIndex(int index);
    TView *page(int index) const;
    const std::string &label(int index) const { return labels_[index]; }
    // Area of the pages, in the coordinates of this widget.
    TRect pageRect() const;

    void handleEvent(TEvent &event) override;
    void changeBounds(const TRect &bounds) override;
    // A page refusing to close is brought to the front.
    Boolean valid(ushort command) override;

    std::function<void(int)> onChange;

private:
    class Bar;

    void change(int index); // as the user would

    Bar *bar_;
    TView *background_;
    std::vector<std::string> labels_;
    std::vector<TView *> pages_;
    int index_ = -1;
};

} // namespace tvw
