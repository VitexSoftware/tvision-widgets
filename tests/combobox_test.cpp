#include "harness.h"

namespace {

struct Form : ::testing::Test {
    Screen screen;
    TDialog *dialog = new TDialog(TRect(5, 5, 45, 10), "t");

    Form() { screen.insert(dialog); }

    template <class T> T *put(T *view)
    {
        dialog->insert(view);
        return view;
    }

    tvw::ComboBox *combo()
    {
        auto *box = put(new tvw::ComboBox(TRect(2, 2, 30, 3)));
        box->setItems({{"Česko", "CZ"}, {"Slovensko", "SK"}, {"Řecko", "GR"}});
        return box;
    }

    tvw::EditableComboBox *editable()
    {
        auto *box = put(new tvw::EditableComboBox(TRect(2, 2, 30, 3)));
        box->setItems({{"Praha", "1"}, {"Plzeň", "2"}, {"Brno", "3"}});
        return box;
    }
};

} // namespace

TEST_F(Form, ArrowsChangeValueAndReport)
{
    auto *box = combo();
    int reported = -1;
    box->onChange = [&](int i) { reported = i; };
    Screen::send(box, Screen::key(kbDown));
    EXPECT_EQ(box->currentData(), "SK");
    EXPECT_EQ(reported, 1);
}

TEST_F(Form, PopupSelectsWithEnter)
{
    auto *box = combo();
    screen.push(kbDown);
    screen.push(kbDown);
    screen.push(kbEnter);
    box->open();
    EXPECT_EQ(box->currentData(), "GR");
    EXPECT_EQ(screen.exhausted, 0);
}

TEST_F(Form, EscKeepsValueAndDialog)
{
    auto *box = combo();
    screen.push(kbDown);
    screen.push(kbEsc);
    box->open();
    EXPECT_EQ(box->currentData(), "CZ");
    EXPECT_TRUE(screen.queue.empty()); // no cmCancel left for the dialog
    EXPECT_EQ(dialog->owner, &screen);
}

TEST_F(Form, TypingJumpsWithoutDiacritics)
{
    auto *box = combo();
    Screen::send(box, Screen::character('r'));
    EXPECT_EQ(box->currentData(), "GR");
}

TEST_F(Form, EmptyComboDoesNotOpen)
{
    auto *box = put(new tvw::ComboBox(TRect(2, 2, 30, 3)));
    box->open();
    EXPECT_EQ(box->currentIndex(), -1);
    EXPECT_EQ(screen.exhausted, 0);
}

TEST_F(Form, TypingFiltersAndEnterTakesItem)
{
    auto *box = editable();
    screen.queue.push_back(Screen::character('z'));
    screen.push(kbEnter);
    Screen::send(box, Screen::character('l'));
    EXPECT_EQ(box->text(), "Plzeň");
    EXPECT_EQ(box->currentData(), "2");
}

TEST_F(Form, TabKeepsTypedText)
{
    auto *box = editable();
    screen.push(kbTab);
    Screen::send(box, Screen::character('P'));
    EXPECT_EQ(box->text(), "P");
    EXPECT_EQ(box->currentData(), "");
}

TEST_F(Form, EscRestoresPreviousValue)
{
    auto *box = editable();
    box->setText("Brno", "3");
    box->selectAll(True);
    screen.push(kbEsc);
    Screen::send(box, Screen::character('x'));
    EXPECT_EQ(box->text(), "Brno");
    EXPECT_EQ(box->currentData(), "3");
}

TEST_F(Form, EnterWithoutChangeKeepsCustomText)
{
    auto *box = editable();
    box->setText("Ostrava");
    screen.push(kbEnter);
    box->open();
    EXPECT_EQ(box->text(), "Ostrava");
}

TEST_F(Form, ProviderGetsQuery)
{
    auto *box = put(new tvw::EditableComboBox(TRect(2, 2, 30, 3)));
    std::string asked;
    box->setProvider(
        [&](const std::string &query) {
            asked = query;
            return std::vector<tvw::Item>{{"Record " + query, query}};
        },
        0);
    screen.push(kbEnter);
    Screen::send(box, Screen::character('7'));
    EXPECT_EQ(asked, "7");
    EXPECT_EQ(box->text(), "Record 7");
    EXPECT_EQ(box->currentData(), "7");
}

// Plain sfFocused would drive the hardware cursor, which a test has none of.
static void loseFocus(TView *view) { view->setState(sfFocused | sfDragging, False); }

TEST_F(Form, RestrictedTextRevertsOnEnter)
{
    auto *box = editable();
    box->allowCustomText = false;
    box->setText("Plzeň", "2");
    int reported = 0;
    box->onChange = [&] { ++reported; };
    Screen::send(box, Screen::key(kbBack));
    EXPECT_EQ(box->currentData(), "");
    Screen::send(box, Screen::key(kbEnter));
    EXPECT_EQ(box->text(), "Plzeň");
    EXPECT_EQ(box->currentData(), "2");
    EXPECT_EQ(reported, 2);
}

TEST_F(Form, RestrictedTextRevertsOnFocusLoss)
{
    auto *box = editable();
    box->allowCustomText = false;
    box->setText("Brno", "3");
    Screen::send(box, Screen::key(kbBack));
    loseFocus(box);
    EXPECT_EQ(box->text(), "Brno");
    EXPECT_EQ(box->currentData(), "3");
}

TEST_F(Form, EmptiedRestrictedFieldStaysEmpty)
{
    auto *box = editable();
    box->allowCustomText = false;
    box->setText("A", "1");
    Screen::send(box, Screen::key(kbBack));
    loseFocus(box);
    EXPECT_EQ(box->text(), "");
    EXPECT_EQ(box->currentData(), "");
}

TEST_F(Form, CustomTextSurvivesFocusLoss)
{
    auto *box = editable();
    box->setText("Brno", "3");
    Screen::send(box, Screen::key(kbBack));
    loseFocus(box);
    EXPECT_EQ(box->text(), "Brn");
    EXPECT_EQ(box->currentData(), "");
}
