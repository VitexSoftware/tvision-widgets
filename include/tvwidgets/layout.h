#pragma once

#include "tvwidgets/scrollarea.h"
#include "tvwidgets/tv.h"

#include <map>
#include <string>
#include <vector>

namespace tvw {

struct Slot {
    int minimum = 1;
    int stretch = 0; // 0 keeps the minimum size
};

// Sizes of consecutive slots filling 'total' with 'spacing' between them.
// Minimums are kept even when they do not fit.
std::vector<int> distribute(int total, const std::vector<Slot> &slots,
                            int spacing);

// Grid of widgets (QGridLayout). Rows are as high as their tallest minimum
// unless stretched; the layout follows its own bounds.
class GridLayout : public TabGroup {
public:
    explicit GridLayout(const TRect &bounds);

    void add(TView *view, int row, int column, int columnSpan = 1);
    void setColumn(int column, Slot slot);
    void setRow(int row, Slot slot);
    void setSpacing(int columns, int rows);
    int rowCount() const { return static_cast<int>(rows_.size()); }

    void relayout();
    void changeBounds(const TRect &bounds) override;

private:
    struct Cell {
        TView *view;
        int row, column, span, height;
    };
    TView *background_ = nullptr; // paints the gaps between the cells
    std::vector<Cell> cells_;
    std::vector<Slot> columns_, rows_;
    std::map<int, Slot> fixedRows_;
    int columnSpacing_ = 1, rowSpacing_ = 0;
};

// Widgets side by side (QHBoxLayout).
class HBox : public GridLayout {
public:
    explicit HBox(const TRect &bounds) : GridLayout(bounds) {}
    void add(TView *view, int stretch = 0, int minimum = 0);

private:
    int next_ = 0;
};

// Widgets under each other (QVBoxLayout).
class VBox : public GridLayout {
public:
    explicit VBox(const TRect &bounds) : GridLayout(bounds) {}
    void add(TView *view, int stretch = 0, int minimum = 0);

private:
    int next_ = 0;
};

// "Label: field" rows (QFormLayout). Labels may mark a hot key with ~.
class FormLayout : public GridLayout {
public:
    explicit FormLayout(const TRect &bounds);
    void addRow(const std::string &label, TView *field);

private:
    int labelWidth_ = 0;
};

} // namespace tvw
