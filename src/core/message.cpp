#include <ksana/core/message.h>

#include <zstd.h>

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstring>
#include <limits>
#include <regex>
#include <string>

namespace ksana::core {

namespace {

std::string lower_copy(std::string_view text) {
  std::string output;
  output.reserve(text.size());
  for (const char value : text) {
    output.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(value))));
  }
  return output;
}

bool contains_ignore_case(std::string_view text, std::string_view token) {
  return lower_copy(text).find(lower_copy(token)) != std::string::npos;
}

std::string trim(std::string_view text) {
  const auto first = std::find_if_not(text.begin(), text.end(), [](char value) {
    return std::isspace(static_cast<unsigned char>(value)) != 0;
  });
  const auto last = std::find_if_not(text.rbegin(), text.rend(), [](char value) {
    return std::isspace(static_cast<unsigned char>(value)) != 0;
  }).base();
  if (first >= last) {
    return {};
  }
  return std::string(first, last);
}

std::string decode_xml_text(std::string_view text) {
  std::string output(text);
  const auto replace_all = [&](std::string_view from, std::string_view to) {
    std::size_t position = 0;
    while ((position = output.find(from, position)) != std::string::npos) {
      output.replace(position, from.size(), to);
      position += to.size();
    }
  };

  output = std::regex_replace(output, std::regex(R"(<!\[CDATA\[([\s\S]*?)\]\]>)"), "$1");
  replace_all("&amp;", "&");
  replace_all("&lt;", "<");
  replace_all("&gt;", ">");
  replace_all("&quot;", "\"");
  replace_all("&#39;", "'");
  replace_all("&apos;", "'");
  replace_all("&#x0A;", "\n");
  replace_all("&#x0a;", "\n");
  return output;
}

std::string regex_first(std::string_view text, const std::regex& pattern) {
  std::cmatch match;
  if (!std::regex_search(text.data(), text.data() + text.size(), match, pattern) ||
      match.size() < 2) {
    return {};
  }
  return trim(decode_xml_text(match[1].str()));
}

std::string attr_value(std::string_view text, std::string_view name) {
  const std::regex pattern(
    R"((?:^|\s))" + std::string(name) + R"(\s*=\s*["']([\s\S]*?)["'])", std::regex::icase);
  return regex_first(text, pattern);
}

std::string tag_value(std::string_view xml, std::string_view name) {
  const std::regex pattern(
    "<" + std::string(name) + R"(\b(?![^>]*\/\s*>)[^>]*>([\s\S]*?)</)" + std::string(name) + ">",
    std::regex::icase);
  return regex_first(xml, pattern);
}

std::string tag_attrs(std::string_view xml, std::string_view name) {
  const std::regex pattern("<" + std::string(name) + R"(\b([^>]*)>)", std::regex::icase);
  return regex_first(xml, pattern);
}

std::string tag_block(std::string_view xml, std::string_view name) {
  const std::regex pattern(
    "<" + std::string(name) + R"(\b(?![^>]*\/\s*>)[^>]*>([\s\S]*?)</)" + std::string(name) + ">",
    std::regex::icase);
  return regex_first(xml, pattern);
}

bool has_tag(std::string_view xml, std::string_view name) {
  const std::regex pattern("<" + std::string(name) + R"(\b)", std::regex::icase);
  return std::regex_search(xml.data(), xml.data() + xml.size(), pattern);
}

template<typename Number>
std::optional<Number> parse_number(std::string_view text) {
  const auto value = trim(text);
  if (value.empty()) {
    return std::nullopt;
  }

  Number number{};
  const auto* begin = value.data();
  const auto* end = value.data() + value.size();
  const auto result = std::from_chars(begin, end, number);
  if (result.ec != std::errc{} || result.ptr != end) {
    return std::nullopt;
  }
  return number;
}

int parse_int_or(std::string_view text, int fallback = 0) {
  return parse_number<int>(text).value_or(fallback);
}

std::int64_t parse_i64_or(std::string_view text, std::int64_t fallback = 0) {
  return parse_number<std::int64_t>(text).value_or(fallback);
}

std::optional<double> parse_double(std::string_view text) { return parse_number<double>(text); }

chat_message_app_kind classify_app_message(int type) {
  switch (type) {
  case 5:
    return chat_message_app_kind::link;
  case 6:
    return chat_message_app_kind::file;
  case 8:
    return chat_message_app_kind::sticker;
  case 19:
    return chat_message_app_kind::record;
  case 24:
    return chat_message_app_kind::note;
  case 33:
  case 36:
    return chat_message_app_kind::mini_program;
  case 57:
    return chat_message_app_kind::reference;
  case 62:
    return chat_message_app_kind::pat;
  default:
    return chat_message_app_kind::unknown;
  }
}

std::optional<chat_message_image> parse_image(std::string_view content) {
  const auto attrs = tag_attrs(content, "img");
  if (attrs.empty()) {
    return std::nullopt;
  }

  chat_message_image image{};
  image.aes_key = attr_value(attrs, "aeskey");
  image.thumb_aes_key = attr_value(attrs, "cdnthumbaeskey");
  image.thumb_url = attr_value(attrs, "cdnthumburl");
  image.mid_url = attr_value(attrs, "cdnmidimgurl");
  image.md5 = attr_value(attrs, "md5");
  image.origin_source_md5 = attr_value(attrs, "originsourcemd5");
  image.length = parse_i64_or(attr_value(attrs, "length"));
  image.thumb_width = parse_int_or(attr_value(attrs, "cdnthumbwidth"));
  image.thumb_height = parse_int_or(attr_value(attrs, "cdnthumbheight"));
  return image;
}

std::optional<chat_message_video> parse_video(std::string_view content) {
  const auto attrs = tag_attrs(content, "videomsg");
  if (attrs.empty()) {
    return std::nullopt;
  }

  chat_message_video video{};
  video.aes_key = attr_value(attrs, "aeskey");
  video.video_url = attr_value(attrs, "cdnvideourl");
  video.thumb_aes_key = attr_value(attrs, "cdnthumbaeskey");
  video.thumb_url = attr_value(attrs, "cdnthumburl");
  video.md5 = attr_value(attrs, "md5");
  video.new_md5 = attr_value(attrs, "newmd5");
  video.raw_md5 = attr_value(attrs, "rawmd5");
  video.length = parse_i64_or(attr_value(attrs, "length"));
  video.raw_length = parse_i64_or(attr_value(attrs, "rawlength"));
  video.play_length = parse_int_or(attr_value(attrs, "playlength"));
  video.thumb_width = parse_int_or(attr_value(attrs, "cdnthumbwidth"));
  video.thumb_height = parse_int_or(attr_value(attrs, "cdnthumbheight"));
  return video;
}

std::optional<chat_message_app> parse_app(std::string_view content) {
  const auto app_xml = tag_block(content, "appmsg");
  if (app_xml.empty()) {
    return std::nullopt;
  }

  chat_message_app app{};
  app.type = parse_int_or(tag_value(app_xml, "type"));
  app.kind = classify_app_message(app.type);
  app.sdk_version = parse_int_or(tag_value(app_xml, "sdkver"));
  app.title = tag_value(app_xml, "title");
  app.description = tag_value(app_xml, "des");
  app.action = tag_value(app_xml, "action");
  app.url = tag_value(app_xml, "url");
  app.low_url = tag_value(app_xml, "lowurl");
  app.data_url = tag_value(app_xml, "dataurl");
  app.low_data_url = tag_value(app_xml, "lowdataurl");
  app.source_username = tag_value(app_xml, "sourceusername");
  app.source_display_name = tag_value(app_xml, "sourcedisplayname");
  app.app_name = tag_value(content, "appname");
  app.app_id = tag_value(content, "appid");
  app.message_action = tag_value(content, "messageaction");
  app.media_tag_name = tag_value(app_xml, "mediatagname");

  const auto attach_xml = tag_block(app_xml, "appattach");
  app.thumb_url = tag_value(attach_xml, "cdnthumburl");
  app.thumb_md5 = tag_value(attach_xml, "cdnthumbmd5");
  app.thumb_aes_key = tag_value(attach_xml, "cdnthumbaeskey");
  app.file_extension = tag_value(attach_xml, "fileext");
  app.file_md5 = tag_value(attach_xml, "filemd5");
  app.file_name = tag_value(attach_xml, "filename");
  app.file_uploading_url = tag_value(attach_xml, "fileuploadurl");
  app.file_aes_key = tag_value(attach_xml, "aeskey");
  app.file_size = parse_i64_or(tag_value(attach_xml, "totallen"));

  const auto webview_xml = tag_block(app_xml, "webviewshared");
  app.webview_share_url_original = tag_value(webview_xml, "shareUrlOriginal");
  app.webview_share_url_open = tag_value(webview_xml, "shareUrlOpen");

  const auto weapp_xml = tag_block(app_xml, "weappinfo");
  app.mini_program_username = tag_value(weapp_xml, "username");
  app.mini_program_app_id = tag_value(weapp_xml, "appid");
  app.mini_program_page_path = tag_value(weapp_xml, "pagepath");
  app.mini_program_service_type = parse_int_or(tag_value(weapp_xml, "appservicetype"));

  const auto pat_xml = tag_block(app_xml, "patinfo");
  app.pat_from_username = tag_value(pat_xml, "fromusername");
  app.pat_chat_username = tag_value(pat_xml, "chatusername");
  app.pat_patted_username = tag_value(pat_xml, "pattedusername");
  app.pat_suffix = tag_value(pat_xml, "patsuffix");
  app.pat_template = tag_value(pat_xml, "template");
  return app;
}

std::optional<chat_message_location> parse_location(std::string_view content) {
  const auto attrs = tag_attrs(content, "location");
  if (attrs.empty()) {
    return std::nullopt;
  }

  chat_message_location location{};
  location.latitude = parse_double(attr_value(attrs, "x"));
  location.longitude = parse_double(attr_value(attrs, "y"));
  location.scale = parse_int_or(attr_value(attrs, "scale"));
  location.label = attr_value(attrs, "label");
  location.poi_name = attr_value(attrs, "poiname");
  location.poi_id = attr_value(attrs, "poiid");
  location.city_name = attr_value(attrs, "cityname");
  location.from_label = attr_value(attrs, "fromlabel");
  location.map_type = attr_value(attrs, "maptype");
  return location;
}

std::optional<chat_message_contact> parse_contact(std::string_view content) {
  const auto attrs = tag_attrs(content, "msg");
  if (attrs.empty() || attr_value(attrs, "username").empty()) {
    return std::nullopt;
  }

  chat_message_contact contact{};
  contact.username = attr_value(attrs, "username");
  contact.nickname = attr_value(attrs, "nickname");
  contact.alias = attr_value(attrs, "alias");
  contact.province = attr_value(attrs, "province");
  contact.city = attr_value(attrs, "city");
  contact.signature = attr_value(attrs, "sign");
  contact.big_head_url = attr_value(attrs, "bigheadimgurl");
  contact.small_head_url = attr_value(attrs, "smallheadimgurl");
  contact.brand_icon_url = attr_value(attrs, "brandIconUrl");
  contact.cert_info = attr_value(attrs, "certinfo");
  contact.antispam_ticket = attr_value(attrs, "antispamticket");
  contact.encrypt_username = attr_value(attrs, "encryptusername");
  contact.openim_appid = attr_value(attrs, "openimappid");
  contact.sex = parse_int_or(attr_value(attrs, "sex"));
  return contact;
}

std::optional<chat_message_reference> parse_reference(std::string_view content) {
  const auto refer_xml = tag_block(content, "refermsg");
  if (refer_xml.empty()) {
    return std::nullopt;
  }

  chat_message_reference reference{};
  reference.source_display_name = tag_value(refer_xml, "displayname");
  reference.source_username = tag_value(refer_xml, "fromusr");
  if (is_chat_room_username(reference.source_username) || reference.source_username.empty()) {
    const auto member = tag_value(refer_xml, "chatusr");
    if (!member.empty()) reference.source_username = member;
  }
  reference.source_content = tag_value(refer_xml, "content");
  reference.source_create_time = tag_value(refer_xml, "createtime");
  reference.source_server_id = tag_value(refer_xml, "svrid");
  reference.source_type = parse_int_or(tag_value(refer_xml, "type"));
  return reference;
}

std::optional<chat_message_system> parse_system(std::string_view content) {
  if (!has_tag(content, "sysmsg")) {
    return std::nullopt;
  }

  const auto attrs = tag_attrs(content, "sysmsg");
  const auto revoke_xml = tag_block(content, "revokemsg");
  const auto pat_xml = tag_block(content, "pat");

  chat_message_system system{};
  system.type = attr_value(attrs, "type");
  system.title = tag_value(content, "title");
  system.description = tag_value(content, "des");
  system.revoke_session = tag_value(revoke_xml, "session");
  system.revoke_message_id = tag_value(revoke_xml, "msgid");
  system.revoke_replace_message = tag_value(revoke_xml, "replacemsg");
  if (system.title.empty()) {
    system.title = tag_value(pat_xml, "template");
  }
  return system;
}

void parse_structured_content(chat_message& message) {
  message.image = parse_image(message.content);
  message.video = parse_video(message.content);
  message.app = parse_app(message.content);
  message.location = parse_location(message.content);
  message.contact = parse_contact(message.content);
  message.reference = parse_reference(message.content);
  message.system = parse_system(message.content);
}

void remove_group_sender_prefix(chat_message& message) {
  if (!message.is_group || message.sender.empty() || message.content.empty()) {
    return;
  }

  const auto prefix = message.sender + ":\n";
  if (message.content.starts_with(prefix)) {
    message.content.erase(0, prefix.size());
  }
}

} // namespace

bool is_chat_room_username(std::string_view username) {
  return username.size() >= 9 && username.ends_with("@chatroom");
}

bool is_zstd_message_content(std::span<const std::byte> content) {
  constexpr unsigned char zstd_magic[] = {0x28, 0xb5, 0x2f, 0xfd};
  return content.size() >= sizeof(zstd_magic) &&
         std::memcmp(content.data(), zstd_magic, sizeof(zstd_magic)) == 0;
}

std::optional<std::string> decompress_zstd_message_content(
  std::span<const std::byte> content, std::size_t max_output_size) {
  if (!is_zstd_message_content(content)) {
    return std::nullopt;
  }

  const auto frame_size = ZSTD_getFrameContentSize(content.data(), content.size());
  if (frame_size == ZSTD_CONTENTSIZE_ERROR) {
    return std::nullopt;
  }
  if (frame_size != ZSTD_CONTENTSIZE_UNKNOWN && frame_size > max_output_size) {
    return std::nullopt;
  }

  std::size_t capacity = frame_size == ZSTD_CONTENTSIZE_UNKNOWN
                           ? content.size() * 4
                           : static_cast<std::size_t>(frame_size);
  capacity = std::max<std::size_t>(capacity, 256);

  while (capacity <= max_output_size) {
    std::string output(capacity, '\0');
    const auto decompressed_size =
      ZSTD_decompress(output.data(), output.size(), content.data(), content.size());
    if (!ZSTD_isError(decompressed_size)) {
      output.resize(decompressed_size);
      return output;
    }

    const auto error_code = ZSTD_getErrorCode(decompressed_size);
    if (frame_size != ZSTD_CONTENTSIZE_UNKNOWN || error_code != ZSTD_error_dstSize_tooSmall) {
      return std::nullopt;
    }
    if (capacity > std::numeric_limits<std::size_t>::max() / 2) {
      return std::nullopt;
    }
    capacity *= 2;
  }

  return std::nullopt;
}

chat_message_kind classify_chat_message(int local_type, int subtype, std::string_view content) {
  if (contains_ignore_case(content, "<img ")) {
    return chat_message_kind::image;
  }
  if (contains_ignore_case(content, "<videomsg")) {
    return chat_message_kind::video;
  }
  if (contains_ignore_case(content, "<emoji") || contains_ignore_case(content, "<emoticon")) {
    return chat_message_kind::emoticon;
  }
  if (contains_ignore_case(content, "<appmsg")) {
    if (subtype == 6 || contains_ignore_case(content, "<type>6</type>")) {
      return chat_message_kind::file;
    }
    return chat_message_kind::app;
  }
  if (contains_ignore_case(content, "<location ")) {
    return chat_message_kind::location;
  }

  switch (local_type) {
  case 1:
    return chat_message_kind::text;
  case 3:
    return chat_message_kind::image;
  case 34:
    return chat_message_kind::voice;
  case 42:
    return chat_message_kind::contact;
  case 43:
  case 62:
    return chat_message_kind::video;
  case 48:
    return chat_message_kind::location;
  case 47:
    return chat_message_kind::emoticon;
  case 49:
    if (subtype == 6 || contains_ignore_case(content, "<type>6</type>")) {
      return chat_message_kind::file;
    }
    return chat_message_kind::app;
  case 10000:
  case 10002:
    return chat_message_kind::system;
  default:
    return chat_message_kind::unknown;
  }
}

std::string_view chat_message_kind_name(chat_message_kind kind) {
  switch (kind) {
  case chat_message_kind::text:
    return "text";
  case chat_message_kind::image:
    return "image";
  case chat_message_kind::voice:
    return "voice";
  case chat_message_kind::video:
    return "video";
  case chat_message_kind::emoticon:
    return "emoticon";
  case chat_message_kind::app:
    return "app";
  case chat_message_kind::file:
    return "file";
  case chat_message_kind::location:
    return "location";
  case chat_message_kind::contact:
    return "contact";
  case chat_message_kind::system:
    return "system";
  case chat_message_kind::unknown:
  default:
    return "unknown";
  }
}

std::string_view chat_message_app_kind_name(chat_message_app_kind kind) {
  switch (kind) {
  case chat_message_app_kind::link:
    return "link";
  case chat_message_app_kind::file:
    return "file";
  case chat_message_app_kind::sticker:
    return "sticker";
  case chat_message_app_kind::record:
    return "record";
  case chat_message_app_kind::note:
    return "note";
  case chat_message_app_kind::mini_program:
    return "mini_program";
  case chat_message_app_kind::reference:
    return "reference";
  case chat_message_app_kind::pat:
    return "pat";
  case chat_message_app_kind::unknown:
  default:
    return "unknown";
  }
}

chat_message normalize_chat_message(const chat_message_row& row) {
  chat_message message{};
  message.source_database = row.source_database;
  message.source_table = row.source_table;
  message.local_id = row.local_id;
  message.server_id = row.server_id;
  message.conversation_id = row.conversation_id;
  message.sender_id = row.sender_id;
  message.is_outgoing = row.is_outgoing;
  message.create_time = row.create_time;
  message.local_type = row.local_type;
  message.subtype = row.subtype;
  message.conversation = row.conversation;
  message.sender = row.sender;
  message.content = row.content;
  message.raw_content_hex = row.raw_content_hex;
  message.bytes_extra_hex = row.bytes_extra_hex;
  message.is_group = is_chat_room_username(message.conversation);
  remove_group_sender_prefix(message);
  message.kind = classify_chat_message(message.local_type, message.subtype, message.content);
  parse_structured_content(message);
  return message;
}

} // namespace ksana::core
