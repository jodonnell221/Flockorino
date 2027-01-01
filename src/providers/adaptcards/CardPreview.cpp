#include "providers/adaptcards/CardPreview.hpp"

#include "messages/Image.hpp"
#include "messages/layouts/MessageLayoutContainer.hpp"
#include "messages/layouts/MessageLayoutContext.hpp"
#include "messages/layouts/MessageLayoutElement.hpp"
#include "messages/Message.hpp"
#include "messages/MessageElement.hpp"
#include "providers/adaptcards/CardArtService.hpp"

#include <QJsonObject>
#include <QPainter>
#include <QPainterPath>

namespace chatterino::adaptcards {

namespace {

// Logical pixels. The slot has a fixed size, so loading art never moves chat.
constexpr QSizeF CARD_SIZE{96, 134};
constexpr qreal ARROW_SIZE = 16;

/// A part of the preview. It takes no part in copying text.
class PreviewLayoutElement : public MessageLayoutElement
{
public:
    using MessageLayoutElement::MessageLayoutElement;

    void addCopyTextToString(QString & /*str*/, uint32_t /*from*/,
                             uint32_t /*to*/) const override
    {
    }

    size_t getSelectionIndexCount() const override
    {
        return this->trailingSpace ? 2 : 1;
    }

    QRegion paintAnimated(QPainter & /*painter*/, qreal /*yOffset*/,
                          const AnimatedMessageShadow * /*shadow*/) override
    {
        return {};
    }

    int getMouseOverIndex(QPointF abs) const override
    {
        return abs.x() >= this->getRect().center().x()
                   ? static_cast<int>(this->getSelectionIndexCount())
                   : 0;
    }

    qreal getXFromIndex(size_t index) override
    {
        return index == 0 ? this->getRect().left() : this->getRect().right();
    }
};

class ArrowLayoutElement : public PreviewLayoutElement
{
public:
    ArrowLayoutElement(MessageElement &creator, QSizeF size, bool expanded)
        : PreviewLayoutElement(creator, size)
        , expanded_(expanded)
    {
    }

    void paint(QPainter &painter, const MessageColors &colors) override
    {
        const auto rect = this->getRect();
        const auto r = rect.height() * 0.3;
        const auto c = rect.center();

        QPainterPath path;
        if (this->expanded_)
        {
            path.moveTo(c.x() - r, c.y() - r * 0.6);
            path.lineTo(c.x() + r, c.y() - r * 0.6);
            path.lineTo(c.x(), c.y() + r * 0.8);
        }
        else
        {
            path.moveTo(c.x() - r * 0.6, c.y() - r);
            path.lineTo(c.x() - r * 0.6, c.y() + r);
            path.lineTo(c.x() + r * 0.8, c.y());
        }
        path.closeSubpath();

        painter.save();
        painter.setRenderHint(QPainter::Antialiasing);
        painter.fillPath(path, colors.linkText);
        painter.restore();
    }

private:
    bool expanded_;
};

class CardLayoutElement : public PreviewLayoutElement
{
public:
    CardLayoutElement(MessageElement &creator, QSizeF size, QString name,
                      ImagePtr art)
        : PreviewLayoutElement(creator, size)
        , name_(std::move(name))
        , art_(std::move(art))
    {
    }

    void paint(QPainter &painter, const MessageColors &colors) override
    {
        const auto rect = this->getRect();

        painter.save();
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);

        if (this->art_)
        {
            if (const auto pixmap = this->art_->pixmapOrLoad())
            {
                const auto size = pixmap->size().toSizeF().scaled(
                    rect.size(), Qt::KeepAspectRatio);
                QRectF target(QPointF{}, size);
                target.moveCenter(rect.center());
                painter.drawPixmap(target, *pixmap, pixmap->rect());
                painter.restore();
                return;
            }
        }

        // placeholder for art that is loading, failed or unknown
        const auto frame = rect.adjusted(1, 1, -1, -1);
        painter.setPen(colors.systemText);
        painter.drawRoundedRect(frame, 6, 6);

        const QString status = !this->art_             ? "No art yet"
                               : this->art_->isEmpty() ? "Art unavailable"
                                                       : "Loading…";
        auto font = painter.font();
        font.setPixelSize(std::max(8, static_cast<int>(rect.width() / 9)));
        painter.setFont(font);
        painter.setPen(colors.regularText);
        painter.drawText(frame.adjusted(4, 4, -4, -4),
                         Qt::AlignCenter | Qt::TextWordWrap,
                         this->name_ + "\n\n" + status);
        painter.restore();
    }

private:
    QString name_;
    ImagePtr art_;
};

class PreviewElement : public MessageElement
{
public:
    static constexpr std::string_view TYPE = "adapt-card-preview";

    PreviewElement()
        : MessageElement(MessageElementFlag::Text)
    {
    }

    std::string_view type() const override
    {
        return TYPE;
    }
};

class ArrowElement : public PreviewElement
{
public:
    explicit ArrowElement(bool expanded)
        : expanded_(expanded)
    {
        this->setLink({Link::ToggleCardPreview, {}});
        this->setTooltip(expanded ? "Hide cards" : "Show cards");
    }

    void addToContainer(MessageLayoutContainer &container,
                        const MessageLayoutContext & /*ctx*/) override
    {
        const auto side = ARROW_SIZE * container.getScale();
        container.addElement((new ArrowLayoutElement(*this, {side, side},
                                                     this->expanded_))
                                 ->setLink(this->getLink()));
    }

    std::unique_ptr<MessageElement> clone() const override
    {
        return std::make_unique<ArrowElement>(this->expanded_);
    }

private:
    bool expanded_;
};

class CardElement : public PreviewElement
{
public:
    CardElement(QString name, std::optional<Card> card, ImagePtr art)
        : name_(std::move(name))
        , card_(std::move(card))
        , art_(std::move(art))
    {
        this->setTooltip(this->name_);
        if (this->card_)
        {
            this->setLink({Link::ViewCard, this->card_->art});
        }
    }

    void addToContainer(MessageLayoutContainer &container,
                        const MessageLayoutContext & /*ctx*/) override
    {
        auto *element = new CardLayoutElement(
            *this, CARD_SIZE * container.getScale(), this->name_, this->art_);
        container.addElement(element->setLink(this->getLink()));
    }

    std::unique_ptr<MessageElement> clone() const override
    {
        return std::make_unique<CardElement>(this->name_, this->card_,
                                             this->art_);
    }

private:
    QString name_;
    std::optional<Card> card_;
    ImagePtr art_;
};

}  // namespace

bool ExpandedMessages::contains(const Message &message) const
{
    const auto it = this->messages_.find(&message);
    return it != this->messages_.end() && !it->second.expired();
}

bool ExpandedMessages::toggle(const std::shared_ptr<const Message> &message)
{
    std::erase_if(this->messages_, [](const auto &entry) {
        return entry.second.expired();
    });

    if (this->messages_.erase(message.get()) > 0)
    {
        return false;
    }
    this->messages_.emplace(message.get(), message);
    return true;
}

CardPreview::CardPreview() = default;
CardPreview::~CardPreview() = default;

bool CardPreview::isCandidate(const Message &message)
{
    return message.platform == MessagePlatform::AnyOrTwitch &&
           message.loginName.compare(BOT_LOGIN, Qt::CaseInsensitive) == 0;
}

const GameMessage *CardPreview::game(const Message &message)
{
    if (!this->parsed_)
    {
        this->parsed_ = true;
        if (CardPreview::isCandidate(message))
        {
            this->game_ = parseGameMessage(
                message.loginName, message.messageText,
                CardArtService::instance().catalog());
        }
    }
    return this->game_ ? &*this->game_ : nullptr;
}

void CardPreview::addToContainer(const Message &message,
                                 MessageLayoutContainer &container,
                                 const MessageLayoutContext &ctx)
{
    // the container holds no layout elements of ours at this point
    const auto *game = this->game(message);
    if (game == nullptr)
    {
        return;
    }

    const bool expanded = ctx.cardPreviewExpanded;
    this->elements_.clear();

    this->elements_.push_back(std::make_unique<ArrowElement>(expanded));
    this->elements_.back()->addToContainer(container, ctx);

    if (!expanded)
    {
        this->art_.clear();
        return;
    }

    container.breakLine();
    const auto &catalog = CardArtService::instance().catalog();
    std::vector<ImagePtr> art;
    for (const auto &mention : game->mentions)
    {
        // looked up again, as the catalog grows while the app runs
        auto cards = catalog.find(mention.name);
        std::optional<Card> card;
        if (cards.size() == 1)
        {
            card = std::move(cards.front());
        }
        auto image = card ? CardArtService::artwork(*card) : nullptr;
        art.push_back(image);
        this->elements_.push_back(std::make_unique<CardElement>(
            mention.name, std::move(card), std::move(image)));
        this->elements_.back()->addToContainer(container, ctx);
    }
    this->art_ = std::move(art);
}

}  // namespace chatterino::adaptcards
