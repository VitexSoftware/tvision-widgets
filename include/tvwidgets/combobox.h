#pragma once

#include "tvwidgets/listmodel.h"
#include "tvwidgets/tv.h"

#include <chrono>
#include <functional>
#include <string>
#include <vector>

namespace tvw {

// One row drop-down choice (QComboBox). Alt+Down, Enter, Space or a click
// open the list; Up/Down change the value; typing jumps to a matching item.
// onChange and cmValueChanged report changes made by the user only.
class ComboBox : public TView {
public:
    explicit ComboBox(const TRect &bounds);

    void setItems(std::vector<Item> items);
    void addItem(Item item);
    const std::vector<Item> &items() const { return model_.items; }

    int currentIndex() const { return current_; }
    void setCurrentIndex(int index); // -1 clears
    std::string currentText() const;
    std::string currentData() const;
    bool setCurrentData(const std::string &data);

    void open();

    void draw() override;
    void handleEvent(TEvent &event) override;
    void setState(ushort aState, Boolean enable) override;
    TPalette &getPalette() const override;
    TColorAttr mapColor(uchar index) override;

    std::function<void(int)> onChange;
    int maxVisibleItems = 10;

private:
    void choose(int index);
    void step(int direction);
    void search(const std::string &text);

    ItemListModel model_;
    int current_ = -1;
    std::string typed_;
    std::chrono::steady_clock::time_point typedAt_{};
};

// Free text input with a filtered drop-down list (editable QComboBox with
// QCompleter). Matching ignores case and diacritics.
class EditableComboBox : public TInputLine {
public:
    using Provider = std::function<std::vector<Item>(const std::string &query)>;

    explicit EditableComboBox(const TRect &bounds, int limit = 255);

    void setItems(std::vector<Item> items);
    const std::vector<Item> &items() const { return items_; }
    // Items come from the provider instead, e.g. a server query, asked after
    // the user stops typing for delayMs.
    void setProvider(Provider provider, int delayMs = 250);

    std::string text() const { return data; }
    void setText(const std::string &text, const std::string &itemData = {});
    // Data of the chosen item; empty for free text.
    std::string currentData() const { return chosenData_; }

    void open(const std::string *typed = nullptr);

    void draw() override;
    void handleEvent(TEvent &event) override;
    void setState(ushort aState, Boolean enable) override;

    std::function<void()> onChange;
    // When false, a text edited in place (e.g. by Backspace) is replaced by
    // the last chosen one on Enter or focus loss. An emptied field stays empty.
    bool allowCustomText = true;
    int maxVisibleItems = 10;

private:
    void changed();
    void revert();

    std::vector<Item> items_;
    Provider provider_;
    int delayMs_ = 250;
    std::string chosenData_;
    std::string keptText_, keptData_; // last value set or chosen
    bool edited_ = false;
    bool opening_ = false;
};

} // namespace tvw
