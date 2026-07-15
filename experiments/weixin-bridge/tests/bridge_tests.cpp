#include "bridge_protocol.h"
#include "bridge_config.h"
#include "bridge_router.h"
#include "bridge_state.h"
#include "adapter_client.h"
#include "database_change_monitor.h"
#include "named_pipe.h"

#include <ksana/core/message.h>

#include <windows.h>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <exception>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>

namespace {

void require(bool condition, const std::string& message) {
  if (!condition) {
    throw std::runtime_error(message);
  }
}

ksana::core::chat_message text_message(
  std::int64_t server_id, std::string room, std::string sender, std::string content) {
  return {
    .source_database = "message_1.db.sqlite",
    .source_table = "Msg_test",
    .local_id = server_id,
    .server_id = server_id,
    .is_outgoing = false,
    .is_group = true,
    .create_time = 123456,
    .kind = ksana::core::chat_message_kind::text,
    .conversation = std::move(room),
    .sender = std::move(sender),
    .content = std::move(content),
  };
}

void protocol_round_trip() {
  const ksana::bridge::packet original{
    .type = ksana::bridge::packet_type::send_text,
    .request_id = 42,
    .payload = ksana::bridge::encode_send_text_request({
      .room_id = "room-a@chatroom",
      .content = "hello",
    }),
  };
  const auto decoded = ksana::bridge::decode_packet(ksana::bridge::encode_packet(original));
  require(decoded.type == original.type, "packet type mismatch");
  require(decoded.request_id == 42, "packet request id mismatch");
  const auto request = ksana::bridge::decode_send_text_request(decoded.payload);
  require(request.room_id == "room-a@chatroom", "room id mismatch");
  require(request.content == "hello", "content mismatch");

  const auto hello = ksana::bridge::decode_adapter_hello(
    ksana::bridge::encode_adapter_hello({
      .profile_id = "profile",
      .module_path = "Weixin.dll",
      .module_sha256 = "abc",
      .fingerprint_match = true,
      .send_available = false,
    }));
  require(hello.fingerprint_match, "hello fingerprint mismatch");
  require(!hello.send_available, "hello send availability mismatch");
}

void named_pipe_round_trip() {
  const auto pipe_name = LR"(\\.\pipe\ksana-bridge-test-)" +
                         std::to_wstring(GetCurrentProcessId());
  auto server = ksana::bridge::create_current_user_pipe_server(pipe_name);
  std::exception_ptr server_error;
  std::jthread worker([handle = server.release(), &server_error] {
    ksana::bridge::win_handle pipe(handle);
    try {
      const BOOL connected = ConnectNamedPipe(pipe.get(), nullptr)
                               ? TRUE
                               : GetLastError() == ERROR_PIPE_CONNECTED;
      require(connected == TRUE, "test pipe failed to connect");
      ksana::bridge::write_pipe_packet(pipe.get(), {
        .type = ksana::bridge::packet_type::hello,
        .payload = ksana::bridge::encode_adapter_hello({
          .profile_id = "test-profile",
          .module_path = "Weixin.dll",
          .module_sha256 = "test",
          .fingerprint_match = true,
          .send_available = true,
        }),
      });
      const auto request = ksana::bridge::read_pipe_packet(pipe.get());
      require(request.type == ksana::bridge::packet_type::send_text, "unexpected pipe request");
      const auto message = ksana::bridge::decode_send_text_request(request.payload);
      require(message.room_id == "room-b@chatroom", "pipe room mismatch");
      require(message.content == "pipe message", "pipe content mismatch");
      ksana::bridge::write_pipe_packet(pipe.get(), {
        .type = ksana::bridge::packet_type::send_result,
        .request_id = request.request_id,
        .payload = ksana::bridge::encode_send_text_result({.code = 0, .detail = "accepted"}),
      });
      FlushFileBuffers(pipe.get());
      DisconnectNamedPipe(pipe.get());
    }
    catch (...) {
      server_error = std::current_exception();
    }
  });

  ksana::bridge::adapter_client client(pipe_name);
  const auto result = client.send_text("room-b@chatroom", "pipe message");
  require(result.ok(), "pipe send result should succeed");
  require(result.detail == "accepted", "pipe send detail mismatch");
  worker.join();
  if (server_error) {
    std::rethrow_exception(server_error);
  }
}

void router_contract() {
  const ksana::bridge::bridge_router router(
    "self", "room-a@chatroom", "room-b@chatroom", "A群", "B群");

  auto incoming = text_message(1, "room-a@chatroom", "member", "message");
  const auto route = router.route(incoming);
  require(route.has_value(), "incoming room A text should be routed");
  require(route->target_room == "room-b@chatroom", "room A target mismatch");
  require(route->relay_content.find("A群") != std::string::npos, "source label missing");
  require(route->relay_content.find("member") != std::string::npos, "sender missing");

  incoming.conversation = "room-b@chatroom";
  require(router.route(incoming)->target_room == "room-a@chatroom", "room B target mismatch");

  incoming.is_outgoing = true;
  require(!router.route(incoming), "outgoing message must be ignored");
  incoming.is_outgoing = false;
  incoming.sender = "self";
  require(!router.route(incoming), "self message must be ignored");
  incoming.sender = "member";
  incoming.kind = ksana::core::chat_message_kind::image;
  require(!router.route(incoming), "non-text message must be ignored");
  incoming.kind = ksana::core::chat_message_kind::text;
  incoming.conversation = "other@chatroom";
  require(!router.route(incoming), "non-allowlisted room must be ignored");
}

void state_contract() {
  const auto root = std::filesystem::temp_directory_path() /
                    ("ksana-bridge-tests-" + std::to_string(GetCurrentProcessId()));
  std::error_code ignored;
  std::filesystem::remove_all(root, ignored);
  std::filesystem::create_directories(root);
  const auto path = root / "state.sqlite";

  {
    ksana::bridge::bridge_state state(path);
    require(!state.source_initialized("source"), "source should start uninitialized");
    state.mark_source_initialized("source");
    require(state.source_initialized("source"), "source initialization should persist");

    auto message = text_message(7, "room-a@chatroom", "member", "secret content");
    const ksana::bridge::route_decision decision{
      .identity = "server:7",
      .source_room = "room-a@chatroom",
      .target_room = "room-b@chatroom",
      .relay_content = "relayed secret content",
    };
    require(state.observe(decision, message, false), "new delivery should be inserted");
    require(!state.observe(decision, message, false), "duplicate delivery should be ignored");
    const auto pending = state.pending(10);
    require(pending.size() == 1, "one delivery should be pending");
    require(pending.front().content == "relayed secret content", "DPAPI content round trip failed");
    state.mark_delivered("server:7", "test");
    require(state.pending(10).empty(), "delivered message must leave pending queue");

    message.server_id = 8;
    const ksana::bridge::route_decision baseline{
      .identity = "server:8",
      .source_room = "room-a@chatroom",
      .target_room = "room-b@chatroom",
      .relay_content = "old message",
    };
    require(state.observe(baseline, message, true), "baseline should be recorded");
    require(state.pending(10).empty(), "baseline must not enter pending queue");
  }

  {
    ksana::bridge::bridge_state state(path);
    require(state.source_initialized("source"), "source state should survive reopen");
    require(state.pending(10).empty(), "delivery state should survive reopen");
  }

  std::filesystem::remove_all(root, ignored);
}

void database_change_monitor_contract() {
  const auto root = std::filesystem::temp_directory_path() /
                    ("ksana-bridge-monitor-tests-" + std::to_string(GetCurrentProcessId()));
  std::error_code ignored;
  std::filesystem::remove_all(root, ignored);
  std::filesystem::create_directories(root);
  const auto database_a = root / "message_0.db";
  const auto database_b = root / "message_1.db";
  {
    std::ofstream(database_a, std::ios::binary).put('a');
    std::ofstream(database_b, std::ios::binary).put('b');
  }

  {
    ksana::bridge::database_change_monitor monitor({database_a, database_b});
    require(monitor.active(), "directory change monitor should be active");
    require(monitor.watched_directory_count() == 1,
      "databases in one directory should share one watch");

    {
      std::ofstream output(database_b, std::ios::binary | std::ios::app);
      output.put('x');
    }
    const auto database_changes = monitor.wait_for_changes(std::chrono::seconds(3));
    require(std::ranges::find(database_changes, std::size_t{1}) != database_changes.end(),
      "database write should report its source index");
    require(std::ranges::find(database_changes, std::size_t{0}) == database_changes.end(),
      "database write should not report another source index");

    while (!monitor.wait_for_changes(std::chrono::milliseconds(100)).empty()) {
    }
    {
      std::ofstream output(database_a.string() + "-wal", std::ios::binary);
      output.put('w');
    }
    const auto wal_changes = monitor.wait_for_changes(std::chrono::seconds(3));
    require(std::ranges::find(wal_changes, std::size_t{0}) != wal_changes.end(),
      "WAL creation should report its database source index");

    while (!monitor.wait_for_changes(std::chrono::milliseconds(100)).empty()) {
    }
    {
      std::ofstream output(root / "unrelated.tmp", std::ios::binary);
      output.put('z');
    }
    require(monitor.wait_for_changes(std::chrono::milliseconds(250)).empty(),
      "unrelated files must not trigger a database scan");
  }

  std::filesystem::remove_all(root, ignored);
}

void config_receive_timing_contract() {
  const auto path = std::filesystem::temp_directory_path() /
                    ("ksana-bridge-config-test-" + std::to_string(GetCurrentProcessId()) + ".conf");
  {
    std::ofstream output(path, std::ios::binary);
    output << "message_db=C:\\test\\message_0.db\n"
              "key_cache=C:\\test\\keys.txt\n"
              "work_dir=C:\\test\\bridge\n"
              "self_username=wxid_self\n"
              "room_a=room-a@chatroom\n"
              "room_b=room-b@chatroom\n"
              "poll_ms=900\n"
              "receive_debounce_ms=360\n"
              "receive_rescan_ms=520\n";
  }
  const auto config = ksana::bridge::load_bridge_config(path);
  require(config.poll_ms == 900, "poll interval configuration mismatch");
  require(config.receive_debounce_ms == 360, "receive debounce configuration mismatch");
  require(config.receive_rescan_ms == 520, "receive rescan configuration mismatch");
  std::error_code ignored;
  std::filesystem::remove(path, ignored);
}

} // namespace

int main() try {
  protocol_round_trip();
  named_pipe_round_trip();
  router_contract();
  state_contract();
  database_change_monitor_contract();
  config_receive_timing_contract();
  std::cout << "bridge tests passed\n";
  return 0;
} catch (const std::exception& error) {
  std::cerr << "bridge tests failed: " << error.what() << '\n';
  return 1;
}
