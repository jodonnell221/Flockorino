#include "providers/adaptcards/CollectorPage.hpp"

#include <gtest/gtest.h>

using namespace chatterino::adaptcards;

TEST(AdaptCollectorPage, pairsNamesWithArtwork)
{
    const auto cards = parseCollectorPage(QString::fromUtf8(
        R"(<a class="x" data-detail-name="Jack Sparrow&#39;s Compass" )"
        R"(data-detail-category="Movies" data-detail-art="/card-art/art_id?rev=1" )"
        R"(data-detail-href="/cards/card_id?user=someone">)"
        R"(<a data-detail-name="No Art"><a data-detail-name="Bad" )"
        R"(data-detail-art="https://example.com/x.png">)"));

    ASSERT_EQ(cards.size(), 1);
    EXPECT_EQ(cards[0].name, "Jack Sparrow's Compass");
    EXPECT_EQ(cards[0].art, "art_id");
    EXPECT_EQ(cards[0].id, "card_id");
    EXPECT_EQ(cards[0].set, "Movies");
}

TEST(AdaptCollectorPage, rejectsPlaceholderArt)
{
    EXPECT_TRUE(isRealCardArt(QByteArray("\x89PNG\r\n")));
    EXPECT_TRUE(isRealCardArt(QByteArray("\xFF\xD8\xFF\xE0")));
    EXPECT_TRUE(isRealCardArt(QByteArray("RIFF0000WEBPVP8 ")));
    EXPECT_FALSE(isRealCardArt(QByteArray("<svg></svg>")));
    EXPECT_FALSE(isRealCardArt({}));
}
