#include "harness.h"

using tvw::Date;

namespace {
struct Widgets : ::testing::Test {
    Screen screen;
    TDialog *dialog = new TDialog(TRect(0, 0, 60, 20), "t");

    std::vector<TView *> faked;

    Widgets() { screen.insert(dialog); }
    // Tearing down a focused view would touch the hardware cursor too.
    ~Widgets()
    {
        for (TView *view : faked)
            view->state &= ~sfFocused;
    }

    template <class T> T *put(T *view)
    {
        dialog->insert(view);
        view->select();
        // setState(sfFocused) would drive the hardware cursor.
        view->state |= sfFocused;
        faked.push_back(view);
        return view;
    }
};

void type(TView *view, const std::string &text)
{
    for (char c : text)
        Screen::send(view, Screen::character(c));
}
} // namespace

TEST(Date, CalendarArithmetic)
{
    EXPECT_EQ((Date{2026, 12, 24}.weekday()), 3); // Thursday
    EXPECT_EQ((Date{2026, 12, 31}.addDays(1)), (Date{2027, 1, 1}));
    EXPECT_EQ((Date{2024, 1, 31}.addMonths(1)), (Date{2024, 2, 29}));
    EXPECT_EQ((Date{2026, 1, 15}.addMonths(-1)), (Date{2025, 12, 15}));
    EXPECT_EQ(Date::daysInMonth(1900, 2), 28);
    EXPECT_EQ(Date::daysInMonth(2000, 2), 29);
}

TEST(Date, Parsing)
{
    const Date eve{2026, 12, 24};
    EXPECT_EQ(Date::parse("24.12.2026"), eve);
    EXPECT_EQ(Date::parse("24. 12. 2026"), eve);
    EXPECT_EQ(Date::parse("2026-12-24"), eve);
    EXPECT_EQ(Date::parse("24122026"), eve);
    EXPECT_FALSE(Date::parse("31.2.2026").valid());
    EXPECT_FALSE(Date::parse("24.12.2026x").valid());
    EXPECT_FALSE(Date::parse("").valid());
    EXPECT_EQ(eve.toIso(), "2026-12-24");
    EXPECT_EQ(eve.toDisplay(), "24.12.2026");
}

TEST(TimeEdit, Parsing)
{
    EXPECT_EQ(tvw::TimeEdit::parse("9:05"), 545);
    EXPECT_EQ(tvw::TimeEdit::parse("0905"), 545);
    EXPECT_EQ(tvw::TimeEdit::parse("9"), 540);
    EXPECT_EQ(tvw::TimeEdit::parse("24:00"), -1);
    EXPECT_EQ(tvw::TimeEdit::parse("9:60"), -1);
    EXPECT_EQ(tvw::TimeEdit::parse("abc"), -1);
}

TEST(Layout, DistributeGivesEverythingAway)
{
    EXPECT_EQ(tvw::distribute(20, {{5, 0}, {1, 1}, {1, 2}}, 1),
              (std::vector<int>{5, 4, 9}));
    EXPECT_EQ(tvw::distribute(3, {{5, 0}, {4, 1}}, 1),
              (std::vector<int>{5, 4}));
    EXPECT_TRUE(tvw::distribute(10, {}, 1).empty());
}

TEST_F(Widgets, SpinBoxStepsWithinRange)
{
    auto *spin = put(new tvw::SpinBox(TRect(1, 1, 12, 2)));
    spin->setRange(0, 12);
    double reported = -1;
    spin->onChange = [&](double v) { reported = v; };
    Screen::send(spin, Screen::key(kbUp));
    Screen::send(spin, Screen::key(kbPgUp));
    EXPECT_EQ(spin->value(), 11);
    Screen::send(spin, Screen::key(kbPgUp));
    EXPECT_EQ(spin->value(), 12);
    EXPECT_EQ(reported, 12);
}

TEST_F(Widgets, DoubleSpinBoxAcceptsComma)
{
    auto *spin = put(new tvw::DoubleSpinBox(TRect(1, 1, 14, 2), 2));
    spin->setRange(-100, 100);
    spin->selectAll(True);
    type(spin, "-3,456x");
    Screen::send(spin, Screen::key(kbEnter));
    EXPECT_DOUBLE_EQ(spin->value(), -3.46);
    EXPECT_EQ(spin->text(), "-3.46");
}

TEST_F(Widgets, DateEditStepsAndRejectsNonsense)
{
    auto *edit = put(new tvw::DateEdit(TRect(1, 1, 16, 2)));
    edit->setDate({2026, 12, 31});
    Screen::send(edit, Screen::key(kbUp));
    EXPECT_EQ(edit->date(), (Date{2027, 1, 1}));
    edit->tvw::LineEdit::setText("nonsense");
    Screen::send(edit, Screen::key(kbEnter));
    EXPECT_EQ(edit->text(), "01.01.2027");
    edit->tvw::LineEdit::setText("");
    EXPECT_FALSE(edit->date().valid());
}

TEST_F(Widgets, CalendarPopupPicksAndClears)
{
    auto *edit = put(new tvw::DateEdit(TRect(1, 1, 16, 2)));
    edit->setDate({2026, 12, 24});
    screen.push(kbDown);
    screen.push(kbRight);
    screen.push(kbEnter);
    edit->open();
    EXPECT_EQ(edit->date(), (Date{2027, 1, 1}));
    screen.push(kbEsc);
    edit->open();
    EXPECT_EQ(edit->date(), (Date{2027, 1, 1}));
    screen.push(kbDel);
    edit->open();
    EXPECT_FALSE(edit->date().valid());
    EXPECT_EQ(screen.exhausted, 0);
}

TEST_F(Widgets, TimeEditArrows)
{
    auto *edit = put(new tvw::TimeEdit(TRect(1, 1, 10, 2)));
    edit->setMinutes(23 * 60 + 30);
    edit->selectAll(True);
    Screen::send(edit, Screen::key(kbUp));
    EXPECT_EQ(edit->text(), "00:30");
    Screen::send(edit, Screen::key(kbUp)); // cursor stays on the hours
    EXPECT_EQ(edit->text(), "01:30");
}

TEST_F(Widgets, PasswordKeepsTextAndBlocksNothingElse)
{
    auto *line = put(new tvw::PasswordLine(TRect(1, 1, 20, 2)));
    type(line, "secret");
    EXPECT_EQ(line->text(), "secret");
    Screen::send(line, Screen::key(kbCtrlR));
    EXPECT_TRUE(line->revealed());
}

TEST_F(Widgets, SearchLineEscClearsOnce)
{
    auto *line = put(new tvw::SearchLine(TRect(1, 1, 20, 2), "Search"));
    int changes = 0;
    line->onChange = [&](const std::string &) { ++changes; };
    type(line, "ab");
    TEvent esc = Screen::key(kbEsc);
    line->handleEvent(esc);
    EXPECT_EQ(esc.what, evNothing);
    EXPECT_EQ(line->text(), "");
    EXPECT_EQ(changes, 3);
    esc = Screen::key(kbEsc);
    line->handleEvent(esc);
    EXPECT_EQ(esc.what, evKeyDown); // left to the dialog
}

TEST_F(Widgets, CheckBoxStates)
{
    auto *box = put(new tvw::CheckBox(TRect(1, 1, 20, 2), "~A~ctive"));
    Screen::send(box, Screen::character(' '));
    EXPECT_TRUE(box->isChecked());
    Screen::send(box, Screen::character(' '));
    EXPECT_FALSE(box->isChecked());
    box->tristate = true;
    box->toggle();
    box->toggle();
    EXPECT_EQ(box->checkState(), tvw::CheckState::Partial);
}

TEST_F(Widgets, CheckListWithMasterRow)
{
    auto *list = put(new tvw::CheckList(TRect(1, 1, 20, 6), nullptr, "All"));
    list->setItems({{"One", "1"}, {"Two", "2"}, {"Off", "3", false}});
    Screen::send(list, Screen::character(' '));
    EXPECT_EQ(list->checkedData(), (std::vector<std::string>{"1", "2"}));
    Screen::send(list, Screen::key(kbDown));
    Screen::send(list, Screen::character(' '));
    EXPECT_EQ(list->checkedData(), (std::vector<std::string>{"2"}));
}

TEST_F(Widgets, FlatButtonSendsCommand)
{
    auto *button = put(new tvw::Button(TRect(1, 1, 12, 2), "~S~ave", cmOK));
    screen.queue.clear();
    Screen::send(button, Screen::character(' '));
    ASSERT_FALSE(screen.queue.empty());
    EXPECT_EQ(screen.queue.front().what, evCommand);
    EXPECT_EQ(screen.queue.front().message.command, cmOK);
}

TEST_F(Widgets, ProgressBarClamps)
{
    auto *bar = put(new tvw::ProgressBar(TRect(1, 1, 30, 2)));
    bar->setRange(8);
    bar->setValue(2);
    EXPECT_EQ(bar->percent(), 25);
    bar->setValue(100);
    EXPECT_EQ(bar->percent(), 100);
    bar->setIndeterminate(true);
    bar->step();
    bar->setIndeterminate(false);
}

TEST_F(Widgets, FormLayoutFollowsResize)
{
    auto *form = new tvw::FormLayout(TRect(1, 1, 41, 6));
    auto *name = new TInputLine(TRect(0, 0, 10, 1), 32);
    auto *note = new TInputLine(TRect(0, 0, 10, 1), 32);
    form->addRow("~N~ame", name);
    form->addRow("N~o~te", note);
    dialog->insert(form);
    EXPECT_EQ(name->size.x, 40 - 6);
    EXPECT_EQ(note->origin.y, 1);
    TRect wider(1, 1, 51, 6);
    form->changeBounds(wider);
    EXPECT_EQ(name->size.x, 50 - 6);
    EXPECT_EQ(form->current, name);
    // The rearmost child paints the whole layout, gaps included.
    EXPECT_EQ(form->last->size, form->size);
    EXPECT_FALSE(form->last->options & ofSelectable);
}

TEST_F(Widgets, TabWalksNestedBoxes)
{
    auto *group = new tvw::GroupBox(TRect(1, 1, 30, 6), "Group");
    auto *row = new tvw::HBox(TRect(1, 1, 28, 2));
    auto *a = new TInputLine(TRect(0, 0, 5, 1), 8);
    auto *b = new TInputLine(TRect(0, 0, 5, 1), 8);
    row->add(a);
    row->add(b, 1);
    auto *c = new TInputLine(TRect(1, 2, 20, 3), 8);
    group->add(row);
    group->add(c);
    auto *after = new TInputLine(TRect(1, 8, 20, 9), 8);
    dialog->insert(group);
    dialog->insert(after);
    group->select();
    EXPECT_EQ(b->size.x, 27 - 6);

    auto tab = [&](ushort code) { Screen::send(dialog, Screen::key(code)); };
    tab(kbTab);
    EXPECT_EQ(row->current, b);
    tab(kbTab);
    EXPECT_EQ(group->current, c);
    tab(kbTab);
    EXPECT_EQ(dialog->current, after);
    tab(kbShiftTab);
    EXPECT_EQ(group->current, c);
    tab(kbShiftTab);
    EXPECT_EQ(group->current, row);
    EXPECT_EQ(row->current, b);
}

TEST_F(Widgets, HotKeysReachUnfocusedContainers)
{
    auto *first = put(new TInputLine(TRect(1, 1, 20, 2), 8));
    auto *area = new tvw::ScrollArea(TRect(1, 2, 40, 8));
    auto *form = new tvw::FormLayout(TRect(0, 0, 30, 3));
    auto *name = new TInputLine(TRect(0, 0, 10, 1), 32);
    auto *note = new TInputLine(TRect(0, 0, 10, 1), 32);
    form->addRow("~N~ame", name);
    form->addRow("N~o~te", note);
    area->add(form);
    dialog->insert(area);
    first->select();

    Screen::send(dialog, Screen::key(getAltCode('O')));
    EXPECT_EQ(dialog->current, area);
    EXPECT_EQ(form->current, note);

    first->select();
    Screen::send(dialog, Screen::character('x'));
    EXPECT_EQ(std::string(first->data), "x"); // typing is not stolen
}
