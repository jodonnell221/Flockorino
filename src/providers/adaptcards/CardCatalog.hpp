#pragma once

#include <QByteArray>
#include <QHash>
#include <QString>
#include <QStringList>
#include <QStringView>

#include <vector>

namespace chatterino::adaptcards {

/// A card of the Adapt Card Game. `id` and `art` differ for some cards.
struct Card {
    QString name;
    QString id;
    /// Identifier used by the site's `/card-art/` endpoint
    QString art;
    QString set;
    QStringList aliases;
};

/// Lowercases, strips accents and unifies quotes, dashes and spacing, so card
/// names compare equal however they were typed.
QString normalizeCardText(QStringView text);

/// Maps card names and aliases to cards. Bundled entries come from the
/// resource file, learned ones are added while the app runs.
class CardCatalog
{
public:
    /// Merges a catalog document. Invalid entries are skipped.
    /// @return false if the document is not a version 1 catalog
    bool load(const QByteArray &json, bool learned = false);

    /// Adds a card found while running.
    /// @return false if it is invalid or already known
    bool learn(const Card &card);

    /// All cards known by this name or alias. More than one means the name is
    /// ambiguous.
    std::vector<Card> find(QStringView name) const;

    /// Every normalized name and alias
    QStringList names() const;

    /// The learned cards as a catalog document
    QByteArray learnedJson() const;

    qsizetype size() const;

private:
    struct Entry {
        Card card;
        bool learned;
    };

    bool add(const Card &card, bool learned);

    std::vector<Entry> entries_;
    QHash<QString, std::vector<size_t>> byName_;
};

}  // namespace chatterino::adaptcards
