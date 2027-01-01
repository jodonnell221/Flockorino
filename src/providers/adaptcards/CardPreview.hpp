#pragma once

#include "providers/adaptcards/MessageParser.hpp"

#include <map>
#include <memory>
#include <vector>

namespace chatterino {

struct Message;
class MessageElement;
struct MessageLayoutContainer;
struct MessageLayoutContext;
class Image;

}  // namespace chatterino

namespace chatterino::adaptcards {

/// The messages whose cards one view currently shows
class ExpandedMessages
{
public:
    bool contains(const Message &message) const;
    /// @return whether the message is expanded now
    bool toggle(const std::shared_ptr<const Message> &message);

private:
    // the weak pointer tells a message from a newer one at the same address
    std::map<const Message *, std::weak_ptr<const Message>> messages_;
};

/// The arrow and card row added to a card game message. Each view's layout of a
/// message has its own, which must outlive the layout elements it adds.
class CardPreview
{
public:
    CardPreview();
    ~CardPreview();

    CardPreview(const CardPreview &) = delete;
    CardPreview &operator=(const CardPreview &) = delete;

    /// A cheap check, so that other messages need no preview object
    static bool isCandidate(const Message &message);

    /// @return the parsed message, or nullptr for any other message
    const GameMessage *game(const Message &message);

    /// Appends the arrow and, if expanded, the cards. Call after all of the
    /// message's own elements.
    void addToContainer(const Message &message,
                        MessageLayoutContainer &container,
                        const MessageLayoutContext &ctx);

private:
    bool parsed_ = false;
    std::optional<GameMessage> game_;
    std::vector<std::unique_ptr<MessageElement>> elements_;
    /// Keeps the shown art alive: a relayout drops the old layout elements,
    /// and an unreferenced image would be loaded from scratch again
    std::vector<std::shared_ptr<Image>> art_;
};

}  // namespace chatterino::adaptcards
