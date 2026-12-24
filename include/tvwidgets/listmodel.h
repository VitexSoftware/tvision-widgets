#pragma once

#include <string>
#include <utility>
#include <vector>

namespace tvw {

struct Item {
    std::string text;
    std::string data; // application key, e.g. record id
    bool enabled = true;

    Item() = default;
    Item(std::string aText, std::string aData = {}, bool aEnabled = true)
        : text(std::move(aText)), data(std::move(aData)), enabled(aEnabled)
    {
    }
};

class ListModel {
public:
    virtual ~ListModel() = default;
    virtual int count() const = 0;
    virtual std::string text(int index) const = 0;
    virtual bool enabled(int) const { return true; }
};

class ItemListModel : public ListModel {
public:
    std::vector<Item> items;

    int count() const override { return static_cast<int>(items.size()); }
    std::string text(int i) const override { return items[i].text; }
    bool enabled(int i) const override { return items[i].enabled; }
};

} // namespace tvw
