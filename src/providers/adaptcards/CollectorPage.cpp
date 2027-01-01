#include "providers/adaptcards/CollectorPage.hpp"

#include <QHash>
#include <QRegularExpression>
#include <QUrl>

namespace chatterino::adaptcards {

namespace {

QString unescapeHtml(QString text)
{
    text.replace("&quot;", "\"");
    text.replace("&#39;", "'");
    text.replace("&#x27;", "'");
    text.replace("&lt;", "<");
    text.replace("&gt;", ">");
    // last, so "&amp;lt;" stays "&lt;"
    text.replace("&amp;", "&");
    return text;
}

}  // namespace

std::vector<Card> parseCollectorPage(const QString &html)
{
    static const QRegularExpression tag(R"(<a\s(?:[^>"]|"[^"]*")*>)");
    static const QRegularExpression attribute(
        R"re(\s(data-detail-[a-z]+)="([^"]*)")re");
    static const QRegularExpression validId(
        QRegularExpression::anchoredPattern("[a-z0-9_]+"));

    std::vector<Card> cards;
    auto tags = tag.globalMatch(html);
    while (tags.hasNext())
    {
        QHash<QString, QString> values;
        auto attributes = attribute.globalMatch(tags.next().captured());
        while (attributes.hasNext())
        {
            const auto match = attributes.next();
            values.insert(match.captured(1), unescapeHtml(match.captured(2)));
        }

        const auto idAfter = [&](const QString &key, const QString &prefix) {
            const auto path = QUrl(values.value(key)).path();
            const auto id = path.mid(prefix.size());
            return path.startsWith(prefix) && validId.match(id).hasMatch()
                       ? id
                       : QString();
        };

        const auto name = values.value("data-detail-name").trimmed();
        const auto art = idAfter("data-detail-art", "/card-art/");
        if (name.isEmpty() || art.isEmpty())
        {
            continue;
        }
        const auto id = idAfter("data-detail-href", "/cards/");
        cards.push_back({
            .name = name,
            .id = id.isEmpty() ? art : id,
            .art = art,
            .set = values.value("data-detail-category").trimmed(),
            .aliases = {},
        });
    }
    return cards;
}

bool isRealCardArt(const QByteArray &data)
{
    return data.startsWith("\x89PNG") || data.startsWith("\xFF\xD8\xFF") ||
           (data.startsWith("RIFF") && data.mid(8, 4) == "WEBP");
}

}  // namespace chatterino::adaptcards
