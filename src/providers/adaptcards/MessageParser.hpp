#pragma once

#include "providers/adaptcards/CardCatalog.hpp"

#include <QString>
#include <QStringView>

#include <optional>
#include <vector>

namespace chatterino::adaptcards {

/// The Twitch account that runs the game
inline constexpr QStringView BOT_LOGIN = u"potatbotat";

struct CardMention {
    /// The name as written in chat, without emoji, grade or serial number
    QString name;
    /// Catalog matches. Empty if the card is not in the catalog yet, more than
    /// one if the name is ambiguous.
    std::vector<Card> cards;
};

struct GameMessage {
    /// Lowercase login of the player, empty if the message does not say
    QString player;
    /// In order of appearance, each name once
    std::vector<CardMention> mentions;
};

/// Reads an Adapt Card Game response from PotatBotat.
///
/// A card name counts when it carries a rarity tag such as `[U · $30+]`, or
/// when it is a whole `·`/`→` separated field that the catalog knows.
///
/// @return nothing if this is not a game response or it names no card
std::optional<GameMessage> parseGameMessage(QStringView senderLogin,
                                            QStringView text,
                                            const CardCatalog &catalog);

}  // namespace chatterino::adaptcards
