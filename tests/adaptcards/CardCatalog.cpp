#include "providers/adaptcards/CardCatalog.hpp"

#include <gtest/gtest.h>
#include <QFile>

using namespace chatterino::adaptcards;

namespace {

CardCatalog bundled()
{
    QFile file(CATALOG_PATH);
    CardCatalog catalog;
    EXPECT_TRUE(file.open(QIODevice::ReadOnly));
    EXPECT_TRUE(catalog.load(file.readAll()));
    return catalog;
}

}  // namespace

TEST(AdaptCardCatalog, mapsNameToArtwork)
{
    const auto cards = bundled().find(u"mecha  TEAM leader");
    ASSERT_EQ(cards.size(), 1);
    EXPECT_EQ(cards[0].art, "exp2_fortnite_mecha_team_leader");
}

TEST(AdaptCardCatalog, keepsArtworkIdSeparateFromCardId)
{
    const auto cards =
        bundled().find(u"The Matrix - Red Pill / Blue Pill");
    ASSERT_EQ(cards.size(), 1);
    EXPECT_EQ(cards[0].id, "prestige_adapt_obsidian_signature");
    EXPECT_EQ(cards[0].art, "prestige_red_pill_blue_pill");
}

TEST(AdaptCardCatalog, normalizesQuotes)
{
    EXPECT_EQ(bundled().find(u"Rick's Portal Gun").size(), 1);
}

TEST(AdaptCardCatalog, unknownNameHasNoCard)
{
    EXPECT_TRUE(bundled().find(u"Definitely Not A Card").empty());
}

TEST(AdaptCardCatalog, learnedCardsRoundTrip)
{
    CardCatalog catalog;
    const Card card{.name = "Chug Jug",
                    .id = "a_card",
                    .art = "a_card",
                    .set = "Fortnite",
                    .aliases = {"jug"}};
    EXPECT_TRUE(catalog.learn(card));
    EXPECT_FALSE(catalog.learn(card));

    CardCatalog restored;
    ASSERT_TRUE(restored.load(catalog.learnedJson(), true));
    EXPECT_EQ(restored.find(u"Jug").size(), 1);
    EXPECT_EQ(restored.learnedJson(), catalog.learnedJson());
}

TEST(AdaptCardCatalog, rejectsUnsafeArtworkIds)
{
    CardCatalog catalog;
    EXPECT_FALSE(catalog.learn(
        {.name = "x", .id = "x", .art = "../x", .set = {}, .aliases = {}}));
    EXPECT_FALSE(catalog.load("not json"));
    EXPECT_EQ(catalog.size(), 0);
}
