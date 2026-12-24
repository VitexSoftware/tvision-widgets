#pragma once

#include "tvwidgets/listmodel.h"
#include "tvwidgets/listview.h"
#include "tvwidgets/tv.h"

#include <functional>
#include <string>
#include <vector>

namespace tvw {

enum class CheckState : ushort { Unchecked = 0, Checked = 1, Partial = 2 };

// A single check box (QCheckBox). The label may mark a hot key with ~.
class CheckBox : public TView {
public:
    CheckBox(const TRect &bounds, std::string label);

    CheckState checkState() const { return state_; }
    void setCheckState(CheckState state);
    bool isChecked() const { return state_ == CheckState::Checked; }
    void setChecked(bool checked);
    void toggle(); // as the user would

    ushort dataSize() override;
    void getData(void *rec) override;
    void setData(void *rec) override;
    void draw() override;
    void handleEvent(TEvent &event) override;
    void setState(ushort aState, Boolean enable) override;
    TPalette &getPalette() const override;
    TColorAttr mapColor(uchar index) override;

    bool tristate = false; // lets the user reach Partial
    std::function<void(CheckState)> onChange;

private:
    std::string label_;
    CheckState state_ = CheckState::Unchecked;
};

// List of checkable items (QListWidget with check boxes). Space or a click
// toggle; an optional master row checks everything.
class CheckList : public ListView {
public:
    CheckList(const TRect &bounds, TScrollBar *vScrollBar = nullptr,
              std::string master = {});

    void setItems(std::vector<Item> items, bool checked = false);
    const std::vector<Item> &items() const { return model_.items; }
    bool isChecked(int index) const;
    void setChecked(int index, bool checked);
    void checkAll(bool checked);
    // Data of the checked items, in list order.
    std::vector<std::string> checkedData() const;

    void handleEvent(TEvent &event) override;

    std::function<void()> onChange;

private:
    class Model : public ListModel {
    public:
        std::vector<Item> items;
        std::vector<char> checked;
        std::string master;

        int fixed() const { return master.empty() ? 0 : 1; }
        bool all() const;
        int count() const override;
        std::string text(int row) const override;
        bool enabled(int row) const override;
    };

    void toggle(int row);
    void changed();

    Model model_;
};

} // namespace tvw
