#include "harness.h"

namespace {

struct Fixture {
    Screen screen;
    TDialog *dialog = new TDialog(TRect(0, 0, 60, 20), "t");
    tvw::TabWidget *tabs = new tvw::TabWidget(TRect(2, 1, 50, 12));
    tvw::TabGroup *first = new tvw::TabGroup(TRect(0, 0, 1, 1));
    tvw::TabGroup *second = new tvw::TabGroup(TRect(0, 0, 1, 1));
    tvw::CheckBox *one = new tvw::CheckBox(TRect(1, 1, 20, 2), "~O~ne");
    tvw::CheckBox *two = new tvw::CheckBox(TRect(1, 3, 20, 4), "Two");
    tvw::CheckBox *other = new tvw::CheckBox(TRect(1, 1, 20, 2), "O~t~her");
    TInputLine *after = new TInputLine(TRect(2, 14, 20, 15), 32);

    Fixture()
    {
        screen.insert(dialog);
        dialog->insert(tabs);
        dialog->insert(after);
        tabs->addTab("~G~eneral", first);
        tabs->addTab("~N~etwork", second);
        first->insert(one);
        first->insert(two);
        second->insert(other);
        tabs->select();
        tabs->selectFirst();
        // As in a running application; setState() would need a display.
        bar()->state |= sfFocused;
    }

    ~Fixture() { bar()->state &= ~sfFocused; }

    void key(ushort code) { Screen::send(dialog, Screen::key(code)); }
    TView *bar() { return tabs->tabOrder().front(); }
};

TEST(TabWidget, OnlyTheCurrentPageIsShown)
{
    Fixture f;
    EXPECT_EQ(f.tabs->currentIndex(), 0);
    EXPECT_TRUE(f.first->state & sfVisible);
    EXPECT_FALSE(f.second->state & sfVisible);
    EXPECT_EQ(f.second->size.y, f.tabs->size.y - 2);
    EXPECT_EQ(f.tabs->current, f.bar());

    f.tabs->setCurrentIndex(1);
    EXPECT_FALSE(f.first->state & sfVisible);
    EXPECT_TRUE(f.second->state & sfVisible);
    EXPECT_EQ(f.tabs->current, f.bar());
}

TEST(TabWidget, ReportsChangesOfTheUserOnly)
{
    Fixture f;
    int changes = 0;
    f.tabs->onChange = [&](int) { ++changes; };
    f.tabs->setCurrentIndex(1);
    EXPECT_EQ(changes, 0);
    f.key(kbLeft);
    EXPECT_EQ(f.tabs->currentIndex(), 0);
    f.key(kbLeft); // wraps
    EXPECT_EQ(f.tabs->currentIndex(), 1);
    f.key(kbHome);
    EXPECT_EQ(f.tabs->currentIndex(), 0);
    EXPECT_EQ(changes, 3);
}

TEST(TabWidget, TabWalksTheCurrentPageAndLeaves)
{
    Fixture f;
    f.key(kbTab);
    EXPECT_EQ(f.tabs->current, f.first);
    EXPECT_EQ(f.first->current, f.one);
    f.key(kbTab);
    EXPECT_EQ(f.first->current, f.two);
    f.key(kbTab);
    EXPECT_EQ(f.dialog->current, f.after);
}

TEST(TabWidget, CtrlPageDownKeepsTheFocusInThePages)
{
    Fixture f;
    f.key(kbTab);
    f.key(kbCtrlPgDn);
    EXPECT_EQ(f.tabs->currentIndex(), 1);
    EXPECT_EQ(f.tabs->current, f.second);
    EXPECT_EQ(f.second->current, f.other);
    f.key(kbCtrlPgUp);
    EXPECT_EQ(f.tabs->current, f.first);
}

TEST(TabWidget, HotKeysReachTheTabsFromOutside)
{
    Fixture f;
    f.after->select();
    f.key(getAltCode('N'));
    EXPECT_EQ(f.tabs->currentIndex(), 1);
    EXPECT_EQ(f.dialog->current, f.tabs);
}

TEST(TabWidget, HiddenPagesIgnoreHotKeys)
{
    Fixture f;
    f.key(getAltCode('T'));
    EXPECT_FALSE(f.other->isChecked());
    f.after->select();
    f.key(getAltCode('T'));
    EXPECT_FALSE(f.other->isChecked());

    f.tabs->setCurrentIndex(1);
    f.key(getAltCode('T'));
    EXPECT_TRUE(f.other->isChecked());
}

TEST(TabWidget, ClickChoosesATab)
{
    Fixture f;
    TView *bar = f.bar();
    TEvent event;
    std::memset(&event, 0, sizeof(event));
    event.what = evMouseDown;
    event.mouse.buttons = mbLeftButton;
    event.mouse.where = bar->makeGlobal(TPoint{11, 0}); // " General " ends at 8
    Screen::send(bar, event);
    EXPECT_EQ(f.tabs->currentIndex(), 1);
}

TEST(TabWidget, EmptyPageIsSkippedByTab)
{
    Fixture f;
    f.tabs->addTab("Empty", new tvw::TabGroup(TRect(0, 0, 1, 1)));
    f.tabs->setCurrentIndex(2);
    f.key(kbTab);
    EXPECT_EQ(f.dialog->current, f.after);
}

} // namespace
