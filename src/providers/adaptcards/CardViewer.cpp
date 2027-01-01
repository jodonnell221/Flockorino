#include "providers/adaptcards/CardViewer.hpp"

#include "Application.hpp"
#include "messages/Image.hpp"
#include "providers/adaptcards/CardArtService.hpp"
#include "singletons/Theme.hpp"
#include "widgets/BasePopup.hpp"

#include <QPainter>
#include <QTimer>

namespace chatterino::adaptcards {

namespace {

class CardViewer : public BasePopup
{
public:
    CardViewer(const QString &art, QWidget *parent)
        : BasePopup({}, parent)
        , art_(CardArtService::artwork({.art = art}))
    {
        this->setAttribute(Qt::WA_DeleteOnClose);
        this->setWindowTitle("Card");
        this->resize(420, 580);

        // repaint while the art is still loading
        auto *timer = new QTimer(this);
        QObject::connect(timer, &QTimer::timeout, this, [this, timer] {
            if (this->art_->loaded() || this->art_->isEmpty())
            {
                timer->stop();
            }
            this->update();
        });
        timer->start(100);
    }

protected:
    void paintEvent(QPaintEvent * /*event*/) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.fillRect(this->rect(), getTheme()->window.background);

        if (const auto pixmap = this->art_->pixmapOrLoad())
        {
            const auto size = pixmap->size().toSizeF().scaled(
                this->size().toSizeF(), Qt::KeepAspectRatio);
            QRectF target(QPointF{}, size);
            target.moveCenter(QRectF(this->rect()).center());
            painter.drawPixmap(target, *pixmap, pixmap->rect());
            return;
        }

        painter.setPen(getTheme()->window.text);
        painter.drawText(this->rect(), Qt::AlignCenter,
                         this->art_->isEmpty() ? "Art unavailable"
                                               : "Loading…");
    }

private:
    ImagePtr art_;
};

}  // namespace

void showCardViewer(const QString &art, QWidget *parent)
{
    (new CardViewer(art, parent))->show();
}

}  // namespace chatterino::adaptcards
