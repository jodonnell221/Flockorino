#include "providers/adaptcards/CardCatalog.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

#include <algorithm>

namespace chatterino::adaptcards {

QString normalizeCardText(QStringView text)
{
    const auto decomposed =
        text.toString().normalized(QString::NormalizationForm_KD);

    QString out;
    out.reserve(decomposed.size());
    for (const QChar c : decomposed)
    {
        if (c.category() == QChar::Mark_NonSpacing)
        {
            continue;
        }
        if (c == u'\u2018' || c == u'\u2019')
        {
            out += u'\'';
        }
        else if (c == u'\u201C' || c == u'\u201D')
        {
            out += u'"';
        }
        else if (c.category() == QChar::Punctuation_Dash)
        {
            out += u'-';
        }
        else
        {
            out += c;
        }
    }
    return out.toCaseFolded().simplified();
}

bool CardCatalog::load(const QByteArray &json, bool learned)
{
    const auto root = QJsonDocument::fromJson(json).object();
    if (root["version"].toInt() != 1 || !root["cards"].isArray())
    {
        return false;
    }

    for (const auto &value : root["cards"].toArray())
    {
        const auto object = value.toObject();
        Card card{
            .name = object["name"].toString(),
            .id = object["id"].toString(),
            .art = object["art"].toString(),
            .set = object["set"].toString(),
            .aliases = {},
        };
        for (const auto &alias : object["aliases"].toArray())
        {
            card.aliases.append(alias.toString());
        }
        this->add(card, learned);
    }
    return true;
}

bool CardCatalog::learn(const Card &card)
{
    return this->add(card, true);
}

bool CardCatalog::add(const Card &card, bool learned)
{
    // `art` ends up in a URL path
    static const QRegularExpression validArt(
        QRegularExpression::anchoredPattern("[a-z0-9_]+"));

    const auto name = normalizeCardText(card.name);
    if (name.isEmpty() || !validArt.match(card.art).hasMatch())
    {
        return false;
    }

    for (const auto index : this->byName_.value(name))
    {
        if (this->entries_[index].card.art == card.art)
        {
            return false;
        }
    }

    const auto index = this->entries_.size();
    this->entries_.push_back({card, learned});
    this->byName_[name].push_back(index);
    for (const auto &alias : card.aliases)
    {
        const auto key = normalizeCardText(alias);
        auto &indices = this->byName_[key];
        if (!key.isEmpty() &&
            std::find(indices.begin(), indices.end(), index) == indices.end())
        {
            indices.push_back(index);
        }
    }
    return true;
}

std::vector<Card> CardCatalog::find(QStringView name) const
{
    std::vector<Card> cards;
    for (const auto index : this->byName_.value(normalizeCardText(name)))
    {
        cards.push_back(this->entries_[index].card);
    }
    return cards;
}

QStringList CardCatalog::names() const
{
    return this->byName_.keys();
}

QByteArray CardCatalog::learnedJson() const
{
    QJsonArray cards;
    for (const auto &[card, learned] : this->entries_)
    {
        if (!learned)
        {
            continue;
        }
        cards.append(QJsonObject{
            {"name", card.name},
            {"id", card.id},
            {"art", card.art},
            {"set", card.set},
            {"aliases", QJsonArray::fromStringList(card.aliases)},
        });
    }
    return QJsonDocument(QJsonObject{{"version", 1}, {"cards", cards}}).toJson();
}

qsizetype CardCatalog::size() const
{
    return static_cast<qsizetype>(this->entries_.size());
}

}  // namespace chatterino::adaptcards
