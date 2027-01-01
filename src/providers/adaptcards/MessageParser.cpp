#include "providers/adaptcards/MessageParser.hpp"

#include <QRegularExpression>
#include <QSet>

#include <algorithm>

namespace chatterino::adaptcards {

namespace {

// The bot puts invisible characters in names to avoid pinging people
QString stripInvisible(QStringView text)
{
    QString out;
    out.reserve(text.size());
    for (const QChar c : text)
    {
        if (c != u'\u034F' && c.category() != QChar::Other_Format)
        {
            out += c;
        }
    }
    return out;
}

/// Removes the emoji, grade and serial number around a card name
QString cardName(QString field)
{
    static const QRegularExpression grade(
        R"(\s+PSA\s*\d+(\s*→\s*(PSA\s*)?\d+)?\s*$|\s+Black Label\s*$)",
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression serial(R"(\s+#\d+/\d+\s*$)");
    static const QRegularExpression leadingGrade(
        R"(^(PSA\s*\d+|Black Label)\s+)",
        QRegularExpression::CaseInsensitiveOption);

    qsizetype start = 0;
    while (start < field.size() && !field[start].isLetterOrNumber() &&
           field[start] != u'"' && field[start] != u'\'')
    {
        start++;
    }
    field = field.mid(start).trimmed();
    field.remove(leadingGrade);
    field.remove(grade);
    field.remove(serial);
    return field.trimmed();
}

QString findPlayer(const QString &text)
{
    static const QRegularExpression patterns[]{
        QRegularExpression(R"((\w{3,25})\s+(?:MULTI-REGRADE|multi-graded)\b)"),
        QRegularExpression(R"((\w{3,25})\s*·\s*\d+\s+cards\b)",
                           QRegularExpression::CaseInsensitiveOption),
        QRegularExpression(R"(·\s*(\w{3,25})\s*→)"),
    };
    for (const auto &pattern : patterns)
    {
        const auto match = pattern.match(text);
        if (match.hasMatch())
        {
            return match.captured(1).toLower();
        }
    }
    return {};
}

}  // namespace

std::optional<GameMessage> parseGameMessage(QStringView senderLogin,
                                            QStringView rawText,
                                            const CardCatalog &catalog)
{
    if (senderLogin.compare(u"potatbotat", Qt::CaseInsensitive) != 0)
    {
        return std::nullopt;
    }

    static const QRegularExpression rarityTag(
        R"(\[\s*[A-Za-z]+\s*·\s*\$[^\]]*\])");
    static const QRegularExpression strongMarker(
        R"(✦\s*P\d+\s*·|CASH BACK\s+\$)");
    static const QRegularExpression weakMarkers[]{
        QRegularExpression(R"(\bPSA\s*\d)"),
        QRegularExpression(R"(\bBlack Label\b)",
                           QRegularExpression::CaseInsensitiveOption),
        QRegularExpression(R"(#\d+/\d+)"),
        QRegularExpression(R"(\bBAL\b)"),
    };
    static const QRegularExpression separator(
        QStringLiteral("·|→(?!\\s*\\d)"));

    const auto text = stripInvisible(rawText);

    struct Found {
        qsizetype position;
        CardMention mention;
    };
    std::vector<Found> found;

    // Tagged names: everything between the previous separator and the tag
    auto rest = text;
    auto tags = rarityTag.globalMatch(text);
    while (tags.hasNext())
    {
        const auto tag = tags.next();
        const auto head = QStringView(text).left(tag.capturedStart());
        const auto begin = std::max({head.lastIndexOf(u'·'),
                                     head.lastIndexOf(u'→'),
                                     head.lastIndexOf(u']')}) +
                           1;
        const auto name = cardName(head.mid(begin).toString());
        if (!name.isEmpty())
        {
            found.push_back({begin, {name, catalog.find(name)}});
        }
        // blank it out, keeping positions
        rest.replace(begin, tag.capturedEnd() - begin,
                     QString(tag.capturedEnd() - begin, u' '));
    }
    const bool tagged = !found.empty();

    // Untagged names, as in grading and selling responses
    qsizetype begin = 0;
    while (begin <= rest.size())
    {
        const auto match = separator.match(rest, begin);
        const auto end = match.hasMatch() ? match.capturedStart() : rest.size();
        const auto name = cardName(rest.mid(begin, end - begin));
        if (!name.isEmpty())
        {
            auto cards = catalog.find(name);
            if (!cards.empty())
            {
                found.push_back({begin, {name, std::move(cards)}});
            }
        }
        if (!match.hasMatch())
        {
            break;
        }
        begin = match.capturedEnd();
    }

    if (found.empty())
    {
        return std::nullopt;
    }

    if (!tagged && !strongMarker.match(text).hasMatch())
    {
        // A known name alone is not enough
        const bool supported = std::ranges::any_of(
            weakMarkers, [&](const auto &marker) {
                return marker.match(text).hasMatch();
            });
        if (!supported)
        {
            return std::nullopt;
        }
    }

    std::ranges::stable_sort(found, {}, &Found::position);

    GameMessage message{.player = findPlayer(text), .mentions = {}};
    QSet<QString> seen;
    for (auto &[position, mention] : found)
    {
        const auto key = normalizeCardText(mention.name);
        // The player's name is not a card
        if (seen.contains(key) || mention.name.toLower() == message.player)
        {
            continue;
        }
        seen.insert(key);
        message.mentions.push_back(std::move(mention));
    }

    if (message.mentions.empty())
    {
        return std::nullopt;
    }
    return message;
}

}  // namespace chatterino::adaptcards
