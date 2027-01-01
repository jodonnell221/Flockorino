#pragma once

#include <QString>

class QWidget;

namespace chatterino::adaptcards {

/// Opens a window with the large artwork of a card
void showCardViewer(const QString &art, QWidget *parent);

}  // namespace chatterino::adaptcards
