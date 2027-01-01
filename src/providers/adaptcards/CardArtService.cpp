#include "providers/adaptcards/CardArtService.hpp"

#include "Application.hpp"
#include "common/network/NetworkRequest.hpp"
#include "common/network/NetworkResult.hpp"
#include "messages/Image.hpp"
#include "providers/adaptcards/CollectorPage.hpp"
#include "singletons/Paths.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QPointer>
#include <QRegularExpression>
#include <QSaveFile>
#include <QUrlQuery>

#include <algorithm>

namespace chatterino::adaptcards {

namespace {

const QString SITE =
    QStringLiteral("https://adapt-card-game.besthits.workers.dev");

/// How long a fetched collection, or a failure to fetch one, is reused
constexpr int COLLECTION_LIFETIME_SECONDS = 120;
/// Keeps the decoded artwork small
constexpr int MAX_ART_DIMENSION = 600;

QString learnedPath()
{
    return getApp()->getPaths().miscDirectory + "/AdaptCards/learned.json";
}

QUrl artUrl(const QString &art)
{
    return QUrl(SITE + "/card-art/" + art);
}

}  // namespace

CardArtService &CardArtService::instance()
{
    static auto *service = new CardArtService;
    return *service;
}

CardArtService::CardArtService()
    : QObject(QCoreApplication::instance())
{
    QFile bundled(":/adaptcards/catalog.json");
    if (bundled.open(QIODevice::ReadOnly))
    {
        this->catalog_.load(bundled.readAll());
    }
    QFile learned(learnedPath());
    if (learned.open(QIODevice::ReadOnly))
    {
        this->catalog_.load(learned.readAll(), true);
    }
}

const CardCatalog &CardArtService::catalog() const
{
    return this->catalog_;
}

std::shared_ptr<Image> CardArtService::artwork(const Card &card)
{
    return Image::fromUrlWithMaxFrameDimension({artUrl(card.art).toString()},
                                               MAX_ART_DIMENSION);
}

void CardArtService::resolve(const QString &player, const QStringList &names,
                             const QObject *caller, std::function<void()> done)
{
    static const QRegularExpression login(
        QRegularExpression::anchoredPattern("[a-z0-9_]{1,25}"));

    QStringList unknown;
    for (const auto &name : names)
    {
        if (this->catalog_.find(name).empty())
        {
            unknown.append(name);
        }
    }
    if (unknown.isEmpty() || !login.match(player).hasMatch())
    {
        done();
        return;
    }

    auto finish = [this, player, unknown,
                   caller = QPointer<const QObject>(caller),
                   done = std::move(done)] {
        this->learn(unknown, player, [caller, done] {
            if (caller)
            {
                done();
            }
        });
    };

    const auto now = QDateTime::currentDateTimeUtc();
    this->collections_.removeIf([&](const auto &it) {
        return !it->pending &&
               it->fetched.secsTo(now) >= COLLECTION_LIFETIME_SECONDS;
    });

    auto &collection = this->collections_[player];
    if (collection.pending)
    {
        collection.waiting.emplace_back(std::move(finish));
        return;
    }
    if (collection.fetched.isValid())
    {
        finish();
        return;
    }

    collection.pending = true;
    collection.waiting.emplace_back(std::move(finish));
    this->fetchCollection(player);
}

void CardArtService::fetchCollection(const QString &player)
{
    QUrl url(SITE + "/collector");
    QUrlQuery query;
    query.addQueryItem("user", player);
    url.setQuery(query);

    NetworkRequest(url)
        .caller(this)
        .timeout(15'000)
        .maximumResponseSize(8 * 1024 * 1024)
        .onSuccess([this, player](const NetworkResult &result) {
            this->collections_[player].cards = parseCollectorPage(
                QString::fromUtf8(result.getData()));
        })
        .finally([this, player] {
            auto &collection = this->collections_[player];
            collection.pending = false;
            collection.fetched = QDateTime::currentDateTimeUtc();
            const auto waiting = std::move(collection.waiting);
            collection.waiting.clear();
            for (const auto &callback : waiting)
            {
                callback();
            }
        })
        .execute();
}

void CardArtService::learn(const QStringList &names, const QString &player,
                           std::function<void()> done)
{
    std::vector<Card> wanted;
    for (const auto &card : this->collections_.value(player).cards)
    {
        const auto matches = std::ranges::any_of(names, [&](const auto &name) {
            return normalizeCardText(name) == normalizeCardText(card.name);
        });
        const auto repeated =
            std::ranges::any_of(wanted, [&](const auto &other) {
                return other.art == card.art;
            });
        if (matches && !repeated)
        {
            wanted.push_back(card);
        }
    }
    if (wanted.empty())
    {
        done();
        return;
    }

    // Only keep cards whose art really is a picture
    auto remaining = std::make_shared<size_t>(wanted.size());
    for (const auto &card : wanted)
    {
        NetworkRequest(artUrl(card.art))
            .caller(this)
            .timeout(15'000)
            .maximumResponseSize(8 * 1024 * 1024)
            .onSuccess([this, card](const NetworkResult &result) {
                if (isRealCardArt(result.getData()) &&
                    this->catalog_.learn(card))
                {
                    this->save();
                }
            })
            .finally([remaining, done] {
                if (--*remaining == 0)
                {
                    done();
                }
            })
            .execute();
    }
}

void CardArtService::save() const
{
    const auto path = learnedPath();
    QDir().mkpath(QFileInfo(path).path());
    QSaveFile file(path);
    if (file.open(QIODevice::WriteOnly))
    {
        file.write(this->catalog_.learnedJson());
        file.commit();
    }
}

}  // namespace chatterino::adaptcards
