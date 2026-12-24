#include "tvwidgets/layout.h"

#include "background.h"

#include <algorithm>

namespace tvw {

std::vector<int> distribute(int total, const std::vector<Slot> &slots,
                            int spacing)
{
    std::vector<int> sizes;
    if (slots.empty())
        return sizes;
    int rest = total - spacing * (static_cast<int>(slots.size()) - 1);
    int weights = 0;
    for (const Slot &s : slots) {
        sizes.push_back(s.minimum);
        rest -= s.minimum;
        weights += s.stretch;
    }
    // Hand out the rest by weight, so that nothing is lost to rounding.
    for (std::size_t i = 0; i < slots.size() && rest > 0 && weights > 0; ++i) {
        if (slots[i].stretch <= 0)
            continue;
        const int share = rest * slots[i].stretch / weights;
        sizes[i] += share;
        rest -= share;
        weights -= slots[i].stretch;
    }
    return sizes;
}

GridLayout::GridLayout(const TRect &bounds) : TabGroup(bounds)
{
    // Inserted first, so it stays behind all the cells.
    background_ = new Background(getExtent());
    insert(background_);
}

void GridLayout::add(TView *view, int row, int column, int columnSpan)
{
    const int height = std::max(view->size.y, 1);
    const int width = std::max(view->size.x, 1);
    if (column + columnSpan > static_cast<int>(columns_.size()))
        columns_.resize(column + columnSpan, Slot{0, 0});
    if (row >= static_cast<int>(rows_.size()))
        rows_.resize(row + 1, Slot{0, 0});
    if (columnSpan == 1 && columns_[column].stretch == 0)
        columns_[column].minimum = std::max(columns_[column].minimum, width);
    cells_.push_back({view, row, column, columnSpan, height});
    view->growMode = 0;
    insert(view);
    relayout();
    selectFirst();
}

void GridLayout::setColumn(int column, Slot slot)
{
    if (column >= static_cast<int>(columns_.size()))
        columns_.resize(column + 1, Slot{0, 0});
    columns_[column] = slot;
    relayout();
}

void GridLayout::setRow(int row, Slot slot)
{
    fixedRows_[row] = slot;
    relayout();
}

void GridLayout::setSpacing(int columns, int rows)
{
    columnSpacing_ = columns;
    rowSpacing_ = rows;
    relayout();
}

void GridLayout::relayout()
{
    std::vector<Slot> rows = rows_;
    for (const Cell &c : cells_)
        rows[c.row].minimum = std::max(rows[c.row].minimum, c.height);
    for (const auto &fixed : fixedRows_)
        if (fixed.first < static_cast<int>(rows.size())) {
            rows[fixed.first].stretch = fixed.second.stretch;
            rows[fixed.first].minimum = fixed.second.minimum;
        }
    const std::vector<int> widths = distribute(size.x, columns_, columnSpacing_);
    const std::vector<int> heights = distribute(size.y, rows, rowSpacing_);

    background_->setBounds(getExtent());
    for (const Cell &c : cells_) {
        int x = 0, y = 0, width = 0;
        for (int i = 0; i < c.column; ++i)
            x += widths[i] + columnSpacing_;
        for (int i = 0; i < c.row; ++i)
            y += heights[i] + rowSpacing_;
        for (int i = 0; i < c.span; ++i)
            width += widths[c.column + i] + (i ? columnSpacing_ : 0);
        // A stretched row gives its widgets the whole height.
        const int height = rows[c.row].stretch ? heights[c.row] : c.height;
        TRect r(x, y, x + width, y + height);
        c.view->changeBounds(r);
    }
    drawView();
}

void GridLayout::changeBounds(const TRect &bounds)
{
    setBounds(bounds);
    relayout();
}

void HBox::add(TView *view, int stretch, int minimum)
{
    const int column = next_++;
    setColumn(column, Slot{minimum > 0 ? minimum : std::max(view->size.x, 1),
                           stretch});
    GridLayout::add(view, 0, column);
}

void VBox::add(TView *view, int stretch, int minimum)
{
    const int row = next_++;
    if (next_ == 1)
        setColumn(0, Slot{0, 1});
    if (stretch > 0 || minimum > 0)
        setRow(row, Slot{minimum > 0 ? minimum : std::max(view->size.y, 1),
                         stretch});
    GridLayout::add(view, row, 0);
}

FormLayout::FormLayout(const TRect &bounds) : GridLayout(bounds)
{
    setColumn(0, Slot{0, 0});
    setColumn(1, Slot{1, 1});
}

void FormLayout::addRow(const std::string &label, TView *field)
{
    const int row = rowCount();
    labelWidth_ = std::max(labelWidth_, cstrlen(label) + 1);
    setColumn(0, Slot{labelWidth_, 0});
    TLabel *view = new TLabel(TRect(0, 0, cstrlen(label) + 1, 1), label, field);
    GridLayout::add(view, row, 0);
    GridLayout::add(field, row, 1);
}

} // namespace tvw
