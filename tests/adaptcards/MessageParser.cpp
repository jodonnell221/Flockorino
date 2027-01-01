#include "providers/adaptcards/MessageParser.hpp"

#include <gtest/gtest.h>
#include <QFile>

using namespace chatterino::adaptcards;

namespace {

const CardCatalog &catalog()
{
    static const auto instance = [] {
        QFile file(CATALOG_PATH);
        CardCatalog c;
        EXPECT_TRUE(file.open(QIODevice::ReadOnly));
        EXPECT_TRUE(c.load(file.readAll()));
        return c;
    }();
    return instance;
}

std::optional<GameMessage> parse(const QString &text,
                                 const QString &sender = "potatbotat")
{
    return parseGameMessage(sender, text, catalog());
}

QStringList names(const QString &text)
{
    QStringList out;
    if (const auto message = parse(text))
    {
        for (const auto &mention : message->mentions)
        {
            out.append(mention.name);
        }
    }
    return out;
}

// Real responses from chat, with the player renamed
const QString PACK =
    u"\u034F✦ P1 · 📦 FORTNITE · Player_1 → Bushranger [U · $30+] · Chug Jug "
    u"[U · $35+] · Brite Bomber [U · $30+] · 💵 CASH BACK $55+ (16%) · ROUGH "
    u"· $255,941 BAL"_qs;

}  // namespace

TEST(AdaptMessageParser, packOpening)
{
    EXPECT_EQ(names(PACK),
              (QStringList{"Bushranger", "Chug Jug", "Brite Bomber"}));
    EXPECT_EQ(parse(PACK)->player, "player_1");
    // not in the catalog yet, still reported
    EXPECT_TRUE(parse(PACK)->mentions[1].cards.empty());
    EXPECT_EQ(parse(PACK)->mentions[0].cards.size(), 1);
}

TEST(AdaptMessageParser, otherSendersAreIgnored)
{
    EXPECT_FALSE(parse(PACK, "someone_else"));
}

TEST(AdaptMessageParser, emojiAndSerialNumbers)
{
    EXPECT_EQ(
        names(u"✦ P1 · 🚨 FORTNITE · Player_1 → 💎 The Devourer [M · $250K+] · "
              u"💠 The Origin #20/25 [L · $150K+] · 💵 CASH BACK $5.6K+ "
              u"(1593%) · JACKPOT"_qs),
        (QStringList{"The Devourer", "The Origin"}));
}

TEST(AdaptMessageParser, fullRarityWordWithoutPrefix)
{
    EXPECT_EQ(names(u"🎴 PULL · Player_1 → Derek Jeter Base [COMMON · $5+]"_qs),
              QStringList{"Derek Jeter Base"});
}

TEST(AdaptMessageParser, gradingAndSelling)
{
    EXPECT_EQ(names(u"✦ P1 · 📈 REGRADE UP · Player_1 → Nolan Ryan · PSA 6 → "
                    u"PSA 9 · $750K+ value · Fee $1,601"_qs),
              QStringList{"Nolan Ryan"});
    EXPECT_EQ(names(u"✦ P1 · 💵 SOLD · Player_1 · 3 cards · +$15,000 · PSA 8 "
                    u"Brainiac #21/25 · PSA 9 Roberto Carlos #8/25"_qs),
              (QStringList{"Brainiac", "Roberto Carlos"}));
    const auto regrade =
        u"✦ P1 · 🔨 Player_1 MULTI-REGRADE · 2 slabs · Johan Cruyff PSA 6→8 · "
        u"Hank Aaron PSA 7→7 · -$3,275 FEE"_qs;
    EXPECT_EQ(names(regrade), (QStringList{"Johan Cruyff", "Hank Aaron"}));
    EXPECT_EQ(parse(regrade)->player, "player_1");
}

TEST(AdaptMessageParser, repeatedNamesShowOnce)
{
    EXPECT_EQ(names(u"✦ P1 · 📦 FORTNITE · Player_1 → Midas [R · $180+] · "
                    u"Midas [R · $180+]"_qs),
              QStringList{"Midas"});
}

TEST(AdaptMessageParser, unrelatedRepliesHaveNoCards)
{
    for (const auto &text : {
             u"⏳ Player_1 · !pack in 42s"_qs,
             u"(Trivia): 🎉 Correct! The answer was: Midas [+6🥔]"_qs,
             u"✦ P1 · 💎 BULK GRADING · Player_1 · 9 CARDS · PSA 6 ×0 · "
             u"$245,258 BAL"_qs,
             u"✦ P1 · Player_1 · Unknown pack. Use !packstore to see available "
             u"packs."_qs,
             u"Midas"_qs,
         })
    {
        EXPECT_FALSE(parse(text)) << text.toStdString();
    }
}

TEST(AdaptMessageParser, overlappingNamesStayApart)
{
    EXPECT_EQ(names(u"✦ P1 · 📦 WHALE · Player_1 → Ken Griffey Jr. Rookie "
                    u"[E · $1+] · Ken Griffey Jr. Holo [E · $1+]"_qs),
              (QStringList{"Ken Griffey Jr. Rookie", "Ken Griffey Jr. Holo"}));
    const auto message = parse(
        u"✦ P1 · 📦 WHALE · Player_1 → Ken Griffey Jr. Rookie [E · $1+]"_qs);
    ASSERT_EQ(message->mentions.size(), 1);
    ASSERT_EQ(message->mentions[0].cards.size(), 1);
    EXPECT_EQ(message->mentions[0].cards[0].name, "Ken Griffey Jr. Rookie");
}
