#pragma once

// Filtered drop-down shared by the widgets that search in a list of items.

#include "tvwidgets/combobox.h"
#include "tvwidgets/listview.h"
#include "tvwidgets/popup.h"
#include "tvwidgets/textfold.h"

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

namespace tvw {
namespace detail {

inline bool printable(const TEvent &event)
{
    return event.keyDown.textLength > 0 &&
           static_cast<uchar>(event.keyDown.text[0]) >= ' ';
}

inline void putText(TInputLine &line, const std::string &text)
{
    std::size_t n = std::min<std::size_t>(text.size(), line.maxLen);
    // Never cut a UTF-8 sequence in half.
    while (n > 0 && n < text.size() &&
           (static_cast<unsigned char>(text[n]) & 0xC0) == 0x80)
        --n;
    std::memcpy(line.data, text.data(), n);
    line.data[n] = '\0';
    line.selectAll(True); // cursor to the end and scrolled into view
    line.selStart = line.selEnd = 0;
    line.drawView();
}

inline int widest(const std::vector<Item> &items)
{
    int width = 0;
    for (const Item &item : items)
        width = std::max(width, strwidth(item.text));
    return width;
}

// Query line above a filtered list.
class FilterPopup : public Popup {
public:
    FilterPopup(const TRect &bounds, const std::vector<Item> &items,
                const EditableComboBox::Provider &provider, int delayMs,
                int limit)
        : Popup(bounds), source_(items), provider_(provider), delayMs_(delayMs)
    {
        query_ = new TInputLine(TRect(1, 1, size.x - 1, 2), limit);
        insert(query_);
        TScrollBar *bar = nullptr;
        if (size.y > 3) {
            bar = new TScrollBar(TRect(size.x - 1, 2, size.x, size.y - 1));
            insert(bar);
        }
        list_ = new ListView(TRect(1, 2, size.x - 1, size.y - 1), &model_, bar);
        list_->activateOnClick = true;
        list_->alwaysShowFocus = true;
        list_->options &= ~ofSelectable; // the query keeps the keyboard
        list_->onActivate = [this](int) {
            picked = true;
            endModal(cmOK);
        };
        insert(list_);
        query_->select();
    }

    // Show the current value selected, with the whole list below it.
    void start(const std::string &current)
    {
        putText(*query_, current);
        query_->selectAll(True);
        last_ = current;
        refresh("");
        for (int i = 0; i < model_.count(); ++i)
            if (model_.items[i].text == current)
                list_->setFocused(i);
    }

    // Start as if the user had just typed 'typed'.
    void startTyped(const std::string &typed)
    {
        putText(*query_, typed);
        last_ = typed;
        edited = true;
        schedule();
    }

    std::string query() const { return query_->data; }

    const Item *current() const
    {
        const int i = list_->focused();
        return i < 0 ? nullptr : &model_.items[i];
    }

    // Runs a query still waiting for its delay.
    void flush()
    {
        if (!pending_)
            return;
        killTimer(timer_);
        pending_ = false;
        refresh(query());
    }

    void handleEvent(TEvent &event) override
    {
        if (event.what == evKeyDown) {
            switch (event.keyDown.keyCode) {
            case kbUp:
            case kbDown:
            case kbPgUp:
            case kbPgDn:
                flush();
                list_->handleEvent(event);
                moved = true;
                return;
            case kbEnter:
            case kbTab:
                asTyped = event.keyDown.keyCode == kbTab;
                flush();
                clearEvent(event);
                endModal(cmOK);
                return;
            }
        }
        Popup::handleEvent(event);
        if (query() != last_) {
            last_ = query();
            edited = true;
            schedule();
        }
        if (event.what == evBroadcast &&
            event.message.command == cmTimerExpired && pending_ &&
            event.message.infoPtr == timer_) {
            pending_ = false;
            refresh(query());
            clearEvent(event);
        }
    }

    bool edited = false;
    bool moved = false;
    bool picked = false;
    bool asTyped = false;

private:
    void schedule()
    {
        if (!provider_) {
            refresh(query());
            return;
        }
        if (pending_)
            killTimer(timer_);
        timer_ = delayMs_ > 0 ? setTimer(delayMs_) : nullptr;
        pending_ = timer_ != nullptr;
        if (!pending_)
            refresh(query());
    }

    void refresh(const std::string &filter)
    {
        model_.items.clear();
        if (provider_) {
            try {
                model_.items = provider_(filter);
            } catch (const std::exception &e) {
                model_.items.emplace_back(e.what(), "", false);
            }
        } else {
            for (const Item &item : source_)
                if (foldedContains(item.text, filter))
                    model_.items.push_back(item);
        }
        list_->setModel(&model_);
    }

    const std::vector<Item> &source_;
    const EditableComboBox::Provider &provider_;
    int delayMs_;
    ItemListModel model_;
    TInputLine *query_;
    ListView *list_;
    std::string last_;
    TTimerId timer_{};
    bool pending_ = false;
};

} // namespace detail
} // namespace tvw
