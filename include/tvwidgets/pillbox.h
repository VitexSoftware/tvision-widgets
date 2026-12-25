#pragma once

#include "tvwidgets/listmodel.h"
#include "tvwidgets/tv.h"

#include <functional>
#include <string>
#include <vector>

namespace tvw {

// Choice of several items shown as wrapped "pills" with a remove mark
// (selectize multi select). Typing, Enter, Space or Alt+Down open a filtered
// list of the items not chosen yet; Delete or Backspace remove a pill. More
// rows than the height are scrolled. onChange and cmValueChanged report
// changes made by the user only.
class PillBox : public TView {
public:
    // The scroll bar is optional and not owned.
    explicit PillBox(const TRect &bounds, TScrollBar *vScrollBar = nullptr);

    // Items are told apart by 'data'; an empty one is replaced by the text.
    // A disabled item cannot be added or removed by the user. The selection
    // is kept as far as the new items contain it.
    void setItems(std::vector<Item> items);
    const std::vector<Item> &items() const { return items_; }

    // In the order of adding.
    std::vector<std::string> selectedData() const;
    // Unknown and repeated keys are left out; false if there was an unknown one.
    bool setSelectedData(const std::vector<std::string> &data);

    // The list of items to add, optionally with a query already typed.
    void open(const std::string *typed = nullptr);

    void draw() override;
    void handleEvent(TEvent &event) override;
    void setState(ushort aState, Boolean enable) override;
    void changeBounds(const TRect &bounds) override;
    TPalette &getPalette() const override;
    TColorAttr mapColor(uchar index) override;

    std::function<void()> onChange;
    int maxVisibleItems = 10;

private:
    struct Place {
        int x, row, width;
    };

    int count() const { return static_cast<int>(selected_.size()); }
    int find(const std::string &data) const;
    bool isSelected(const std::string &data) const;
    std::vector<Item> available() const;
    int rows() const { return places_.back().row + 1; }

    void relayout();
    void scrollIntoView();
    void scrollTo(int top);
    void updateScrollBar();
    void moveTo(int index);
    void moveRows(int delta);
    void remove(int index);
    void click(TPoint where);
    void changed();

    std::vector<Item> items_;
    std::vector<int> selected_; // indices into items_
    // One place per pill and one for the adding slot.
    std::vector<Place> places_;
    TScrollBar *bar_;
    int cursor_ = 0; // a pill, or count() for the adding slot
    int top_ = 0;
};

} // namespace tvw
