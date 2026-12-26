#include "harness.h"

namespace {

using tvw::Toast;
using tvw::ToastKind;

TEST(Toast, StacksInTheTopRightCorner)
{
    Screen screen;
    Toast *first = Toast::show("First", ToastKind::Info, 0);
    Toast *second = Toast::show("Second", ToastKind::Error, 0);
    EXPECT_EQ(first->owner, &screen);
    EXPECT_EQ(first->origin.y, 1);
    EXPECT_EQ(first->origin.x + first->size.x, screen.size.x - 1);
    EXPECT_EQ(second->origin.y, 3);

    first->dismiss();
    EXPECT_EQ(second->origin.y, 1);
}

TEST(Toast, DoesNotTakeTheFocus)
{
    Screen screen;
    auto *line = new TInputLine(TRect(1, 1, 20, 2), 16);
    screen.insert(line);
    Toast::show("Message", ToastKind::Info, 0);
    EXPECT_EQ(screen.current, line);
}

TEST(Toast, WrapsLongTextAtSpaces)
{
    Screen screen;
    std::string text;
    for (int i = 0; i < 12; ++i)
        text += "žluťoučký ";
    Toast *toast = Toast::show(text, ToastKind::Warning, 0);
    EXPECT_LE(toast->size.x, 40);
    EXPECT_EQ(toast->size.y, 4); // three words of nine columns in a line
    EXPECT_EQ(Toast::show("a\nb", ToastKind::Info, 0)->size.y, 2);
    EXPECT_EQ(Toast::show("", ToastKind::Info, 0)->size.y, 1);
}

// Hidden, not destroyed: show() may be called while the views are walked.
TEST(Toast, OldestAreHiddenWhenTheScreenIsFull)
{
    Screen screen;
    Toast *first = Toast::show("0", ToastKind::Info, 0);
    for (int i = 1; i < 50; ++i)
        Toast::show(std::to_string(i), ToastKind::Info, 0);
    EXPECT_EQ(first->owner, &screen);
    EXPECT_FALSE(first->state & sfVisible);
    int bottom = 0;
    screen.forEach(
        [](TView *view, void *arg) {
            auto *out = static_cast<int *>(arg);
            if (view->state & sfVisible)
                *out = std::max(*out, view->origin.y + view->size.y);
        },
        &bottom);
    EXPECT_LE(bottom, screen.size.y);
}

TEST(Toast, AClickDismisses)
{
    Screen screen;
    Toast *toast = Toast::show("Click me", ToastKind::Info, 0);
    TEvent event;
    std::memset(&event, 0, sizeof(event));
    event.what = evMouseDown;
    event.mouse.buttons = mbLeftButton;
    event.mouse.where = toast->origin;
    Screen::send(toast, event);
    EXPECT_EQ(screen.first(), nullptr);
}

} // namespace
