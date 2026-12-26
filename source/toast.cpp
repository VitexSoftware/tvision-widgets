#include "tvwidgets/toast.h"

#include "tvwidgets/popup.h"
#include "tvwidgets/theme.h"

#include <algorithm>
#include <utility>

namespace tvw {

namespace {

constexpr int kMaxWidth = 40;
constexpr int kMargin = 2; // the mark and a space on the left, a space right
constexpr int kTop = 1;    // below the menu bar

// Toasts on the screen, the oldest first.
std::vector<Toast *> &shown()
{
    static std::vector<Toast *> toasts;
    return toasts;
}

// Cuts off the part of 'text' fitting into 'width' columns, at a space if
// there is one.
std::string takeLine(std::string &text, int width)
{
    std::size_t end = 0, space = std::string::npos;
    int used = 0;
    while (end < text.size() && text[end] != '\n') {
        std::size_t next = end;
        std::size_t columns = 0;
        if (!TText::next(TStringView(text), next, columns) ||
            used + static_cast<int>(columns) > width)
            break;
        if (text[end] == ' ')
            space = end;
        used += static_cast<int>(columns);
        end = next;
    }
    std::size_t rest = end;
    if (end < text.size()) {
        if (text[end] == '\n' || text[end] == ' ')
            rest = end + 1;
        else if (space != std::string::npos) {
            end = space;
            rest = space + 1;
        } else if (end == 0)
            end = rest = text.size(); // a character wider than the toast
    }
    std::string line = text.substr(0, end);
    text.erase(0, rest);
    return line;
}

} // namespace

Toast::Toast(const TRect &bounds, std::vector<std::string> lines,
             ToastKind kind)
    : TView(bounds), lines_(std::move(lines)), kind_(kind)
{
    eventMask |= evBroadcast;
    growMode = gfGrowLoX | gfGrowHiX; // stays at the right edge
}

Toast *Toast::show(const std::string &text, ToastKind kind, int timeout)
{
    TGroup *host = Popup::host();
    if (!host)
        return nullptr;
    const int room = std::max(
        std::min(kMaxWidth, static_cast<int>(host->size.x) - 2) - kMargin - 1,
        1);
    std::vector<std::string> lines;
    std::string rest = text;
    int width = 1;
    do {
        lines.push_back(takeLine(rest, room));
        width = std::max(width, strwidth(lines.back()));
    } while (!rest.empty());

    const TRect bounds(0, 0, width + kMargin + 1,
                       static_cast<int>(lines.size()));
    Toast *toast = new Toast(bounds, std::move(lines), kind);
    shown().push_back(toast);
    arrange(*host);
    host->insert(toast);
    if (timeout > 0)
        toast->timer_ = toast->setTimer(static_cast<uint>(timeout));
    return toast;
}

// Newest at the bottom; the oldest ones are dropped when the screen is full.
void Toast::arrange(TGroup &host)
{
    auto &toasts = shown();
    const auto height = [&] {
        int sum = 0;
        for (const Toast *toast : toasts)
            if (!toast->owner || toast->owner == &host)
                sum += toast->size.y + 1;
        return sum;
    };
    while (toasts.size() > 1 && height() > host.size.y - kTop) {
        Toast *oldest = toasts.front();
        toasts.erase(toasts.begin());
        oldest->expire();
    }
    int y = kTop;
    for (Toast *toast : toasts) {
        if (toast->owner && toast->owner != &host)
            continue;
        const int x = std::max(host.size.x - toast->size.x - 1, 0);
        TRect r(x, y, x + toast->size.x, y + toast->size.y);
        if (toast->owner)
            toast->locate(r);
        else
            toast->setBounds(r);
        y += toast->size.y + 1;
    }
}

// Not destroyed here: arrange() runs while the host may be walking its views,
// which survives only a view destroying itself. The hidden toast does that
// when its timer fires.
void Toast::expire()
{
    hide();
    if (timer_)
        killTimer(timer_);
    timer_ = setTimer(1);
}

void Toast::dismiss()
{
    TGroup *host = owner;
    auto &toasts = shown();
    toasts.erase(std::remove(toasts.begin(), toasts.end(), this),
                 toasts.end());
    TObject::destroy(this);
    if (host)
        arrange(*host);
}

void Toast::draw()
{
    // Palette mode: fixed colors, a dialog palette has none for messages.
    static constexpr uchar colors[] = {0x1F, 0x20, 0x60, 0x4F};
    static constexpr Role roles[] = {Role::ToastInfo, Role::ToastSuccess,
                                     Role::ToastWarning, Role::ToastError};
    static constexpr const char *marks[] = {"i", "✓", "!", "×"};
    const int k = static_cast<int>(kind_);
    TColorAttr color;
    if (!themeColor(roles[k], color))
        color = TColorAttr(colors[k]);
    TDrawBuffer b;
    for (int y = 0; y < size.y; ++y) {
        b.moveChar(0, ' ', color, static_cast<ushort>(size.x));
        if (y == 0)
            b.moveStr(0, marks[k], color);
        if (y < static_cast<int>(lines_.size()))
            b.moveStr(kMargin, lines_[y], color);
        writeLine(0, static_cast<short>(y), static_cast<short>(size.x), 1, b);
    }
}

void Toast::handleEvent(TEvent &event)
{
    TView::handleEvent(event);
    if (event.what == evMouseDown) {
        clearEvent(event);
        dismiss(); // nothing may follow, the toast is gone
    } else if (event.what == evBroadcast &&
               event.message.command == cmTimerExpired && timer_ &&
               event.message.infoPtr == timer_) {
        clearEvent(event);
        dismiss();
    }
}

void Toast::shutDown()
{
    if (timer_) {
        killTimer(timer_);
        timer_ = nullptr;
    }
    auto &toasts = shown();
    toasts.erase(std::remove(toasts.begin(), toasts.end(), this),
                 toasts.end());
    TView::shutDown();
}

} // namespace tvw
