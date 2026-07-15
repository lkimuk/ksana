#ifndef KSANA_EXPERIMENTAL_ADAPTER_CLIENT_H
#define KSANA_EXPERIMENTAL_ADAPTER_CLIENT_H

#include "bridge_protocol.h"

#include <string>

namespace ksana::bridge {

class adapter_client {
public:
  explicit adapter_client(std::wstring pipe_name);

  send_text_result send_text(const std::string& room_id, const std::string& content);

private:
  std::wstring pipe_name_;
  std::uint64_t next_request_id_ = 1;
};

} // namespace ksana::bridge

#endif
