#pragma once

#include "providers/adaptcards/CardCatalog.hpp"

#include <QDateTime>
#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>

#include <functional>
#include <memory>
#include <vector>

namespace chatterino {

class Image;

}  // namespace chatterino

namespace chatterino::adaptcards {

/// Owns the card catalog of the running app and fills its gaps from the
/// player's collection page. Only use it from the GUI thread.
class CardArtService : public QObject
{
public:
    static CardArtService &instance();

    const CardCatalog &catalog() const;

    /// The artwork of a card. It loads in the background once it is painted.
    static std::shared_ptr<Image> artwork(const Card &card);

    /// Tries to add the unknown ones of `names` from the collection of
    /// `player`. `done` is called once, possibly right away, and not at all if
    /// `caller` is destroyed first.
    void resolve(const QString &player, const QStringList &names,
                 const QObject *caller, std::function<void()> done);

private:
    struct Collection {
        std::vector<Card> cards;
        QDateTime fetched;
        bool pending = false;
        std::vector<std::function<void()>> waiting;
    };

    CardArtService();

    void fetchCollection(const QString &player);
    void learn(const QStringList &names, const QString &player,
               std::function<void()> done);
    void save() const;

    CardCatalog catalog_;
    QHash<QString, Collection> collections_;
};

}  // namespace chatterino::adaptcards
