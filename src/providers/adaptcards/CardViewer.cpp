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

        // the image does not say when it has loaded
        auto *timer = new QTimer(this);
        QObject::connect(timer, &QTimer::timeout, this, [this] {
            if (!this->artShown_)
            {
                this->update();
            }
        });
        timer->start(200);
    }

protected:
    void paintEvent(QPaintEvent * /*event*/) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.fillRect(this->rect(), getTheme()->window.background);

        const auto pixmap = this->art_->pixmapOrLoad();
        this->artShown_ = pixmap.has_value();
        if (pixmap)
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
    bool artShown_ = false;
};

}  // namespace

void showCardViewer(const QString &art, QWidget *parent)
{
    (new CardViewer(art, parent))->show();
}

}  // namespace chatterino::adaptcards
