#include "harness.h"

namespace {

struct Fixture {
    Screen screen;
    TDialog *dialog = new TDialog(TRect(0, 0, 60, 20), "t");
    tvw::FormLayout *form = new tvw::FormLayout(TRect(2, 1, 50, 10));
    tvw::LineEdit *name = new tvw::LineEdit(TRect(0, 0, 20, 1));
    tvw::LineEdit *mail = new tvw::LineEdit(TRect(0, 0, 20, 1));
    tvw::Field *first = new tvw::Field(TRect(0, 0, 30, 2), name);
    tvw::Field *second = new tvw::Field(TRect(0, 0, 30, 2), mail);

    Fixture()
    {
        first->setValidator([this] {
            return std::string(name->text().empty() ? "Required" : "");
        });
        second->setValidator([this] {
            return std::string(mail->text().empty() ? "Required" : "");
        });
        screen.insert(dialog);
        dialog->insert(form);
        form->addRow("~N~ame", first);
        form->addRow("~M~ail", second);
    }

    void key(ushort code) { Screen::send(dialog, Screen::key(code)); }
};

TEST(Field, NothingIsReportedBeforeTheUserCame)
{
    Fixture f;
    EXPECT_EQ(f.first->error(), "");
    EXPECT_EQ(f.second->error(), "");
    EXPECT_EQ(f.first->size.y, 2);
}

TEST(Field, OkIsRefusedAtTheFirstInvalidField)
{
    Fixture f;
    f.mail->setText("");
    EXPECT_FALSE(f.dialog->valid(cmOK));
    EXPECT_EQ(f.form->current, f.first);
    EXPECT_EQ(f.first->error(), "Required");

    f.name->setText("x");
    EXPECT_FALSE(f.dialog->valid(cmOK));
    EXPECT_EQ(f.form->current, f.second);

    f.mail->setText("y");
    EXPECT_TRUE(f.dialog->valid(cmOK));
    EXPECT_EQ(f.second->error(), "");
}

TEST(Field, CancelIsAlwaysAllowed)
{
    Fixture f;
    EXPECT_TRUE(f.first->valid(cmCancel));
    EXPECT_TRUE(f.first->valid(cmReleasedFocus));
}

TEST(Field, ErrorDisappearsWhileTyping)
{
    Fixture f;
    EXPECT_FALSE(f.dialog->valid(cmOK));
    Screen::send(f.dialog, Screen::character('a'));
    EXPECT_EQ(f.name->text(), "a");
    EXPECT_EQ(f.first->error(), "");
}

TEST(Field, ErrorSetByTheApplicationStays)
{
    Fixture f;
    f.name->setText("x");
    f.first->setError("Taken");
    f.key(kbEnd);
    EXPECT_EQ(f.first->error(), "Taken");
    EXPECT_TRUE(f.first->validate());
    EXPECT_EQ(f.first->error(), "");
}

TEST(Field, OkShowsTheTabOfTheInvalidField)
{
    Screen screen;
    auto *dialog = new TDialog(TRect(0, 0, 60, 20), "t");
    screen.insert(dialog);
    auto *tabs = new tvw::TabWidget(TRect(2, 1, 50, 12));
    dialog->insert(tabs);
    tabs->addTab("One", new tvw::TabGroup(TRect(0, 0, 1, 1)));
    auto *field = new tvw::Field(TRect(0, 0, 30, 2),
                                 new tvw::LineEdit(TRect(0, 0, 20, 1)));
    field->setValidator([] { return std::string("Bad"); });
    tabs->addTab("Two", field);

    EXPECT_FALSE(dialog->valid(cmOK));
    EXPECT_EQ(tabs->currentIndex(), 1);
    EXPECT_EQ(tabs->current, field);
}

TEST(Field, RefusedOkMovesTheFocusFromElsewhere)
{
    Fixture f;
    auto *other = new TInputLine(TRect(1, 15, 20, 16), 16);
    f.dialog->insert(other);
    other->select();
    EXPECT_FALSE(f.dialog->valid(cmOK));
    EXPECT_EQ(f.dialog->current, f.form);
    EXPECT_EQ(f.form->current, f.first);
}

} // namespace
