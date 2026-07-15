#ifndef KSANA_EXPERIMENTAL_BRIDGE_ROUTER_H
#define KSANA_EXPERIMENTAL_BRIDGE_ROUTER_H

#include <ksana/core/message.h>

#include <optional>
#include <string>

namespace ksana::bridge {

struct route_decision {
  std::string identity;
  std::string source_room;
  std::string target_room;
  std::string relay_content;
};

class bridge_router {
public:
  bridge_router(std::string self_username,
    std::string room_a,
    std::string room_b,
    std::string room_a_label,
    std::string room_b_label);

  [[nodiscard]] std::optional<route_decision> route(
    const ksana::core::chat_message& message) const;

  [[nodiscard]] static std::string message_identity(const ksana::core::chat_message& message);

private:
  std::string self_username_;
  std::string room_a_;
  std::string room_b_;
  std::string room_a_label_;
  std::string room_b_label_;
};

} // namespace ksana::bridge

#endif
