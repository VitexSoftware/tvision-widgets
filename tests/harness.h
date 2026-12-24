#pragma once

#include <tvwidgets/tvwidgets.h>

#include <gtest/gtest.h>

#include <cstring>
#include <deque>

// Screen-less replacement of the application: popups run on it and take their
// events from a queue. An exhausted queue keeps returning Esc, so no modal
// loop can hang a test.
class Screen : public TGroup {
public:
    Screen() : TGroup(TRect(0, 0, 80, 24)) { tvw::Popup::setHost(this); }
    ~Screen()
    {
        shutDown(); // destroys the children, like the application does
        tvw::Popup::setHost(nullptr);
    }

    void getEvent(TEvent &event) override
    {
        if (queue.empty()) {
            event = key(kbEsc);
            ++exhausted;
        } else {
            event = queue.front();
            queue.pop_front();
        }
    }

    void putEvent(TEvent &event) override { queue.push_front(event); }

    static TEvent key(ushort code)
    {
        TEvent event;
        std::memset(&event, 0, sizeof(event));
        event.what = evKeyDown;
        event.keyDown.keyCode = code;
        return event;
    }

    static TEvent character(char c)
    {
        TEvent event = key(static_cast<uchar>(c));
        event.keyDown.text[0] = c;
        event.keyDown.textLength = 1;
        return event;
    }

    void push(ushort code) { queue.push_back(key(code)); }

    static void send(TView *view, TEvent event) { view->handleEvent(event); }

    std::deque<TEvent> queue;
    int exhausted = 0;
};
