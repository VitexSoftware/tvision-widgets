#include "harness.h"

namespace {

struct Area : ::testing::Test {
    Screen screen;
    TDialog *dialog = new TDialog(TRect(0, 0, 40, 12), "t");
    tvw::ScrollArea *area = new tvw::ScrollArea(TRect(1, 1, 39, 6));
    TInputLine *lines[12];
    TInputLine *after = new TInputLine(TRect(1, 8, 30, 9), 16);

    Area()
    {
        screen.insert(dialog);
        for (int i = 0; i < 12; ++i) {
            lines[i] = new TInputLine(TRect(1, i, 30, i + 1), 16);
            area->add(lines[i]);
        }
        dialog->insert(area);
        dialog->insert(after);
        area->select();
    }

    void tab(int times = 1, ushort code = kbTab)
    {
        while (times-- > 0)
            Screen::send(dialog, Screen::key(code));
    }

    TView *focused() { return area->content().current; }
};

} // namespace

TEST_F(Area, StartsAtFirstWidget)
{
    EXPECT_EQ(focused(), lines[0]);
    EXPECT_EQ(area->scrollPosition(), 0);
    EXPECT_EQ(area->contentHeight(), 12);
}

TEST_F(Area, TabScrollsViewport)
{
    tab(7);
    EXPECT_EQ(focused(), lines[7]);
    EXPECT_EQ(area->scrollPosition(), 3); // row 7 is the last of 5 visible
}

TEST_F(Area, TabLeavesAfterLastAndReturnsToFirst)
{
    tab(12);
    EXPECT_EQ(dialog->current, after);
    tab();
    EXPECT_EQ(dialog->current, area);
    EXPECT_EQ(focused(), lines[0]);
    EXPECT_EQ(area->scrollPosition(), 0);
}

TEST_F(Area, ShiftTabEntersAtLast)
{
    tab(1, kbShiftTab);
    EXPECT_EQ(dialog->current, after);
    tab(1, kbShiftTab);
    EXPECT_EQ(focused(), lines[11]);
    EXPECT_EQ(area->scrollPosition(), 7);
}

TEST_F(Area, ShiftTabBackAfterLeavingForwardEntersAtLast)
{
    tab(12);
    EXPECT_EQ(dialog->current, after);
    tab(1, kbShiftTab);
    EXPECT_EQ(dialog->current, area);
    EXPECT_EQ(focused(), lines[11]);
}

TEST_F(Area, Resize)
{
    tab(11);
    area->changeBounds(TRect(1, 1, 39, 9));
    EXPECT_EQ(area->scrollPosition(), 4);
    area->changeBounds(TRect(1, 1, 39, 20));
    EXPECT_EQ(area->scrollPosition(), 0);
}
