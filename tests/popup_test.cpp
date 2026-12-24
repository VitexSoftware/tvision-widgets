#include "harness.h"

namespace {
void expectRect(const TRect &r, int ax, int ay, int bx, int by)
{
    EXPECT_EQ(r.a.x, ax);
    EXPECT_EQ(r.a.y, ay);
    EXPECT_EQ(r.b.x, bx);
    EXPECT_EQ(r.b.y, by);
}
} // namespace

TEST(PlacePopup, Below)
{
    expectRect(tvw::placePopup(TRect(10, 10, 20, 11), {30, 8}, {80, 24}),
               10, 11, 40, 19);
}

TEST(PlacePopup, AboveAtBottomEdge)
{
    expectRect(tvw::placePopup(TRect(10, 22, 20, 23), {30, 8}, {80, 24}),
               10, 14, 40, 22);
}

TEST(PlacePopup, ShiftedAtRightEdge)
{
    expectRect(tvw::placePopup(TRect(70, 2, 79, 3), {30, 8}, {80, 24}),
               50, 3, 80, 11);
}

TEST(PlacePopup, ClippedWhenNeitherSideFits)
{
    expectRect(tvw::placePopup(TRect(0, 4, 10, 5), {100, 20}, {80, 10}),
               0, 5, 80, 10);
}

TEST(TextFold, IgnoresCaseAndDiacritics)
{
    EXPECT_EQ(tvw::foldText("Žďár nad SÁZAVOU"), "zdar nad sazavou");
    EXPECT_TRUE(tvw::foldedContains("Plzeň", "zen"));
    EXPECT_TRUE(tvw::foldedContains("Plzen", "zeň"));
    EXPECT_TRUE(tvw::foldedStartsWith("Řecko", "rec"));
    EXPECT_FALSE(tvw::foldedStartsWith("Řecko", "ecko"));
    EXPECT_TRUE(tvw::foldedContains("", ""));
}

TEST(ListView, EmptyModel)
{
    Screen screen;
    tvw::ItemListModel model;
    auto *list = new tvw::ListView(TRect(0, 0, 10, 5), &model);
    screen.insert(list);
    EXPECT_EQ(list->focused(), -1);
    Screen::send(list, Screen::key(kbDown));
    Screen::send(list, Screen::key(kbEnd));
    Screen::send(list, Screen::key(kbEnter));
    EXPECT_EQ(list->focused(), -1);
}

TEST(ListView, TenThousandItemsAndDisabledRows)
{
    Screen screen;
    tvw::ItemListModel model;
    for (int i = 0; i < 10000; ++i)
        model.items.emplace_back(std::to_string(i), "", i != 0 && i != 9999);
    auto *list = new tvw::ListView(TRect(0, 0, 10, 5), &model);
    screen.insert(list);
    EXPECT_EQ(list->focused(), 1);
    Screen::send(list, Screen::key(kbEnd));
    EXPECT_EQ(list->focused(), 9998);
    EXPECT_EQ(list->topItem(), 9994);
}
