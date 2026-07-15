#include "bridge_router.h"

#include <utility>

namespace ksana::bridge {

bridge_router::bridge_router(std::string self_username,
  std::string room_a,
  std::string room_b,
  std::string room_a_label,
  std::string room_b_label)
  : self_username_(std::move(self_username)),
    room_a_(std::move(room_a)),
    room_b_(std::move(room_b)),
    room_a_label_(std::move(room_a_label)),
    room_b_label_(std::move(room_b_label)) {}

std::optional<route_decision> bridge_router::route(
  const ksana::core::chat_message& message) const {
  if (!message.is_group || message.kind != ksana::core::chat_message_kind::text ||
      message.content.empty() || message.is_outgoing || message.sender == self_username_) {
    return std::nullopt;
  }

  std::string target;
  std::string source_label;
  if (message.conversation == room_a_) {
    target = room_b_;
    source_label = room_a_label_;
  } else if (message.conversation == room_b_) {
    target = room_a_;
    source_label = room_b_label_;
  } else {
    return std::nullopt;
  }

  const auto sender = message.sender.empty() ? std::string("未知成员") : message.sender;
  return route_decision{
    .identity = message_identity(message),
    .source_room = message.conversation,
    .target_room = std::move(target),
    .relay_content = "[来自" + source_label + " · " + sender + "]\n" + message.content,
  };
}

std::string bridge_router::message_identity(const ksana::core::chat_message& message) {
  if (message.server_id != 0) {
    return "server:" + std::to_string(message.server_id);
  }
  return "local:" + message.source_database + ':' + message.source_table + ':' +
         std::to_string(message.local_id) + ':' + std::to_string(message.create_time);
}

} // namespace ksana::bridge
