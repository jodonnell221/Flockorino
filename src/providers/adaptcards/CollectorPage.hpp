#pragma once

#include "providers/adaptcards/CardCatalog.hpp"

#include <QByteArray>
#include <QString>

#include <vector>

namespace chatterino::adaptcards {

/// Reads the cards of a collector page. Only entries that pair a name with an
/// artwork link are returned; nothing is derived from a name.
std::vector<Card> parseCollectorPage(const QString &html);

/// Whether a `/card-art/` response is a picture. Cards without art are served
/// an SVG placeholder.
bool isRealCardArt(const QByteArray &data);

}  // namespace chatterino::adaptcards
