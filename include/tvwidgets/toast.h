#pragma once

#include "tvwidgets/tv.h"

#include <string>
#include <vector>

namespace tvw {

enum class ToastKind { Info, Success, Warning, Error };

// Short messages stacked in the top right corner of the application. They do
// not take the focus and disappear by themselves or on a click.
//
// While a dialog runs modally it receives all the mouse events, so a click on
// a toast does nothing then; give toasts a time limit.
class Toast : public TView {
public:
    static constexpr int defaultTimeout = 4000; // milliseconds

    // Shows a message; a timeout of 0 keeps it until clicked. The toast is
    // owned by the host (see Popup::host()) and returned for dismiss(); do not
    // keep the pointer once the toast may be gone. Returns nullptr without a
    // host.
    static Toast *show(const std::string &text,
                       ToastKind kind = ToastKind::Info,
                       int timeout = defaultTimeout);

    // Removes and destroys the toast.
    void dismiss();

    ToastKind kind() const { return kind_; }

    void draw() override;
    void handleEvent(TEvent &event) override;
    void shutDown() override;

private:
    Toast(const TRect &bounds, std::vector<std::string> lines,
          ToastKind kind);

    static void arrange(TGroup &host);
    void expire();

    std::vector<std::string> lines_;
    ToastKind kind_;
    TTimerId timer_ = nullptr;
};

} // namespace tvw
