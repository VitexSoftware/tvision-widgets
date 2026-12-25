#include "harness.h"

namespace {

using Keys = std::vector<std::string>;

struct Pills : ::testing::Test {
    Screen screen;
    TDialog *dialog = new TDialog(TRect(5, 2, 65, 20), "t");
    int changes = 0;

    Pills() { screen.insert(dialog); }

    tvw::PillBox *pills(int width = 40, int height = 3,
                        TScrollBar *bar = nullptr)
    {
        auto *box = new tvw::PillBox(TRect(2, 2, 2 + width, 2 + height), bar);
        dialog->insert(box);
        box->setItems({{"Praha", "1"},
                       {"Plzeň", "2"},
                       {"Brno", "3"},
                       {"Zlín", "4", false}});
        box->onChange = [this] { ++changes; };
        return box;
    }

    // A click at a cell of the widget.
    void click(TView *view, int x, int y)
    {
        TEvent event;
        std::memset(&event, 0, sizeof(event));
        event.what = evMouseDown;
        event.mouse.where = view->makeGlobal(TPoint{x, y});
        event.mouse.buttons = mbLeftButton;
        Screen::send(view, event);
    }
};

} // namespace

TEST_F(Pills, SelectionKeepsOrderAndSkipsBadKeys)
{
    auto *box = pills();
    EXPECT_FALSE(box->setSelectedData({"3", "9", "1", "3"}));
    EXPECT_EQ(box->selectedData(), (Keys{"3", "1"}));
    EXPECT_TRUE(box->setSelectedData({"2"}));
    EXPECT_EQ(changes, 0);
}

TEST_F(Pills, NewItemsKeepTheSelection)
{
    auto *box = pills();
    box->setSelectedData({"3", "1"});
    box->setItems({{"Praha", "1"}, {"Ostrava", "5"}});
    EXPECT_EQ(box->selectedData(), (Keys{"1"}));
}

TEST_F(Pills, TextStandsInForMissingData)
{
    auto *box = pills();
    box->setItems({{"AI"}, {"CRM"}});
    EXPECT_TRUE(box->setSelectedData({"CRM"}));
    EXPECT_EQ(box->selectedData(), (Keys{"CRM"}));
}

TEST_F(Pills, TypingAddsFilteredItem)
{
    auto *box = pills();
    screen.push(kbEnter);
    Screen::send(box, Screen::character('b'));
    EXPECT_EQ(box->selectedData(), (Keys{"3"}));
    EXPECT_EQ(changes, 1);
    EXPECT_EQ(screen.exhausted, 0);
}

TEST_F(Pills, FilterIgnoresDiacritics)
{
    auto *box = pills();
    const std::string typed = "plzen";
    screen.push(kbEnter);
    box->open(&typed);
    EXPECT_EQ(box->selectedData(), (Keys{"2"}));
}

TEST_F(Pills, ChosenItemIsNotOfferedAgain)
{
    auto *box = pills();
    box->setSelectedData({"1"});
    screen.push(kbEnter); // the first item still offered
    Screen::send(box, Screen::key(kbEnter));
    EXPECT_EQ(box->selectedData(), (Keys{"1", "2"}));
}

TEST_F(Pills, EscAndTabAddNothing)
{
    auto *box = pills();
    screen.push(kbEsc);
    box->open();
    screen.push(kbTab);
    box->open();
    EXPECT_TRUE(box->selectedData().empty());
    EXPECT_EQ(changes, 0);
}

TEST_F(Pills, NoMatchAddsNothing)
{
    auto *box = pills();
    const std::string typed = "xyz";
    screen.push(kbEnter);
    box->open(&typed);
    EXPECT_TRUE(box->selectedData().empty());
}

TEST_F(Pills, EnterIsLeftToDialogWithNothingToAdd)
{
    auto *box = pills();
    box->setSelectedData({"1", "2", "3"});
    TEvent event = Screen::key(kbEnter);
    box->handleEvent(event);
    EXPECT_EQ(event.what, evKeyDown);
}

TEST_F(Pills, BackspaceAndDeleteRemove)
{
    auto *box = pills();
    box->setSelectedData({"1", "2", "3"});
    Screen::send(box, Screen::key(kbBack));
    EXPECT_EQ(box->selectedData(), (Keys{"1", "2"}));
    Screen::send(box, Screen::key(kbHome));
    Screen::send(box, Screen::key(kbDel));
    EXPECT_EQ(box->selectedData(), (Keys{"2"}));
    EXPECT_EQ(changes, 2);
}

TEST_F(Pills, ClickOnMarkRemovesClickOnTextDoesNot)
{
    auto *box = pills();
    box->setSelectedData({"1", "3"}); // " Praha × " starts at column 0
    click(box, 2, 0);
    EXPECT_EQ(box->selectedData(), (Keys{"1", "3"}));
    click(box, 7, 0);
    EXPECT_EQ(box->selectedData(), (Keys{"3"}));
}

TEST_F(Pills, LockedItemStays)
{
    auto *box = pills();
    box->setSelectedData({"4"});
    Screen::send(box, Screen::key(kbBack));
    Screen::send(box, Screen::key(kbHome));
    Screen::send(box, Screen::key(kbDel));
    click(box, 4, 0);
    EXPECT_EQ(box->selectedData(), (Keys{"4"}));
    EXPECT_EQ(changes, 0);
}

TEST_F(Pills, RowsWrapAndFollowTheCursor)
{
    auto *bar = new TScrollBar(TRect(14, 2, 15, 3));
    dialog->insert(bar);
    auto *box = pills(12, 1, bar);
    box->setSelectedData({"1", "2", "3"}); // one pill a row, the slot after it
    EXPECT_EQ(bar->maxVal, 2);
    EXPECT_EQ(bar->value, 2);
    Screen::send(box, Screen::key(kbUp));
    EXPECT_EQ(bar->value, 1);
    Screen::send(box, Screen::key(kbHome));
    EXPECT_EQ(bar->value, 0);
    Screen::send(box, Screen::key(kbDel));
    EXPECT_EQ(box->selectedData(), (Keys{"2", "3"}));
}

TEST_F(Pills, WheelScrollsWithoutMovingTheCursor)
{
    auto *bar = new TScrollBar(TRect(14, 2, 15, 3));
    dialog->insert(bar);
    auto *box = pills(12, 1, bar);
    box->setSelectedData({"1", "2", "3"});
    TEvent event;
    std::memset(&event, 0, sizeof(event));
    event.what = evMouseWheel;
    event.mouse.where = box->makeGlobal(TPoint{0, 0});
    event.mouse.wheel = mwUp;
    Screen::send(box, event);
    EXPECT_EQ(bar->value, 1);
    Screen::send(box, Screen::key(kbBack)); // still at the adding slot
    EXPECT_EQ(box->selectedData(), (Keys{"1", "2"}));
}

TEST_F(Pills, ClickOnEmptySpaceOpensTheList)
{
    auto *box = pills();
    screen.push(kbEnter);
    click(box, 30, 2);
    EXPECT_EQ(box->selectedData(), (Keys{"1"}));
}

TEST_F(Pills, ResizeReflows)
{
    auto *bar = new TScrollBar(TRect(50, 2, 51, 3));
    dialog->insert(bar);
    auto *box = pills(12, 1, bar);
    box->setSelectedData({"1", "2", "3"});
    TRect wide(2, 2, 42, 3);
    box->changeBounds(wide);
    EXPECT_EQ(bar->maxVal, 0);
}

TEST_F(Pills, LongPillKeepsItsMark)
{
    auto *box = pills(12, 3);
    box->setItems({{"Velmi dlouhý štítek", "x"}});
    box->setSelectedData({"x"});
    click(box, 10, 0);
    EXPECT_TRUE(box->selectedData().empty());
}

TEST_F(Pills, ChangeIsBroadcast)
{
    struct Spy : TView {
        Spy() : TView(TRect(0, 0, 1, 1)) { eventMask |= evBroadcast; }
        void handleEvent(TEvent &event) override
        {
            if (event.what == evBroadcast &&
                event.message.command == tvw::cmValueChanged)
                source = event.message.infoPtr;
        }
        void *source = nullptr;
    };
    auto *spy = new Spy;
    dialog->insert(spy);
    auto *box = pills();
    box->setSelectedData({"1"});
    EXPECT_EQ(spy->source, nullptr);
    Screen::send(box, Screen::key(kbBack));
    EXPECT_EQ(spy->source, box);
}
