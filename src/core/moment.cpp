#include <ksana/core/moment.h>

#include <algorithm>
#include <charconv>
#include <cctype>
#include <cstdint>
#include <regex>
#include <utility>

namespace ksana::core {

namespace {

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

std::string regex_first(std::string_view text, const std::regex& pattern) {
  std::cmatch match;
  if (!std::regex_search(text.data(), text.data() + text.size(), match, pattern) ||
      match.size() < 2) {
    return {};
  }
  return decode_xml_text(match[1].str());
}

std::string tag_value(std::string_view xml, std::string_view name) {
  const std::regex pattern(
    "<" + std::string(name) + R"(\b[^>]*>([^<]*?)</)" + std::string(name) + ">",
    std::regex::icase);
  return trim(regex_first(xml, pattern));
}

std::string attr_value(std::string_view text, std::string_view name) {
  const std::regex pattern(
    std::string(name) + R"(\s*=\s*["']([\s\S]*?)["'])", std::regex::icase);
  return trim(regex_first(text, pattern));
}

std::string first_present(std::initializer_list<std::string> values) {
  for (auto value : values) {
    value = trim(value);
    if (!value.empty()) {
      return value;
    }
  }
  return {};
}

template <typename Number>
std::optional<Number> parse_number(std::string_view text) {
  const auto value = trim(text);
  if (value.empty()) {
    return std::nullopt;
  }

  Number number {};
  const auto* begin = value.data();
  const auto* end = value.data() + value.size();
  const auto result = std::from_chars(begin, end, number);
  if (result.ec != std::errc{} || result.ptr != end) {
    return std::nullopt;
  }
  return number;
}

template <typename Number>
Number parse_number_or(std::string_view text, Number fallback) {
  return parse_number<Number>(text).value_or(fallback);
}

std::optional<double> parse_double(std::string_view text) {
  return parse_number<double>(text);
}

int parse_int(std::string_view text) {
  return parse_number_or<int>(text, 0);
}

std::int64_t parse_i64(std::string_view text) {
  return parse_number_or<std::int64_t>(text, 0);
}

class xml_reader {
public:
  explicit xml_reader(std::string_view xml) : xml_(xml) {}

  std::string tag(std::string_view name) const { return tag_value(xml_, name); }
  std::string_view view() const noexcept { return xml_; }

  std::string first_tag(std::initializer_list<std::string_view> names) const {
    for (const auto name : names) {
      auto value = trim(tag(name));
      if (!value.empty()) {
        return value;
      }
    }
    return {};
  }

private:
  std::string_view xml_;
};

class attribute_reader {
public:
  explicit attribute_reader(std::string_view attrs) : attrs_(attrs) {}

  std::string get(std::string_view name) const { return attr_value(attrs_, name); }

private:
  std::string_view attrs_;
};

std::vector<std::string> collect_blocks(
  std::string_view xml, std::string_view list_name, std::string_view item_names) {
  std::vector<std::string> blocks;
  const std::regex list_pattern(
    "<" + std::string(list_name) + R"(\b[^>]*>([\s\S]*?)</)" + std::string(list_name) + ">",
    std::regex::icase);
  const auto list_xml = regex_first(xml, list_pattern);
  if (list_xml.empty()) {
    return blocks;
  }

  const std::regex item_pattern(
    "<(?:" + std::string(item_names) + R"()\b[^>]*>([\s\S]*?)</(?:)" +
      std::string(item_names) + ")>",
    std::regex::icase);
  for (std::sregex_iterator iter(list_xml.begin(), list_xml.end(), item_pattern), end; iter != end;
       ++iter) {
    if (iter->size() >= 2) {
      blocks.push_back((*iter)[1].str());
    }
  }
  return blocks;
}

std::vector<std::string> collect_blocks(
  const xml_reader& xml, std::string_view list_name, std::string_view item_names) {
  return collect_blocks(xml.view(), list_name, item_names);
}

class moment_post_parser {
public:
  static moment_post parse(std::string_view raw_xml) {
    const xml_reader reader(raw_xml);
    moment_post post {};
    post.raw_xml = std::string(raw_xml);
    post.content_desc =
      reader.first_tag({ "contentDesc", "ContentDesc", "content", "desc" });
    post.link_title = reader.first_tag({ "title", "linkTitle" });
    post.link_url =
      reader.first_tag({ "contentUrl", "linkUrl", "linkUrl2", "objectUrl" });
    post.username = reader.tag("username");
    post.create_time = parse_i64(reader.tag("createTime"));
    post.type = parse_int(reader.tag("type"));
    post.nickname = reader.first_tag({ "nickname", "nickName" });
    parse_media(post, raw_xml);
    parse_likes(post, raw_xml);
    parse_comments(post, raw_xml);
    parse_location(post, raw_xml);
    return post;
  }

private:
  static void parse_media(moment_post& post, std::string_view xml) {
  const std::regex pattern(R"(<media\b([^>]*)>([\s\S]*?)</media>)", std::regex::icase);
  for (std::cregex_iterator iter(xml.data(), xml.data() + xml.size(), pattern), end; iter != end;
       ++iter) {
    const auto attrs = (*iter)[1].str();
    const auto body = (*iter)[2].str();
    const xml_reader body_xml(body);
    const attribute_reader media_attrs(attrs);

    moment_media media{};
    media.url = first_present({body_xml.tag("url"), media_attrs.get("url")});
    media.thumb = first_present(
      {body_xml.tag("thumb"), body_xml.tag("thumburl"), media_attrs.get("thumb")});
    media.md5 = first_present({body_xml.tag("md5"), media_attrs.get("md5")});
    media.token = first_present({body_xml.tag("token"), media_attrs.get("token")});
    media.key = first_present({body_xml.tag("key"), media_attrs.get("key")});
    media.enc_idx = first_present(
      {body_xml.tag("encIdx"), body_xml.tag("enc_idx"), media_attrs.get("encIdx")});

    if (!media.url.empty()) {
      media.url = normalize_sns_media_url(media.url, media.token, post.type == 15);
    }
    if (!media.thumb.empty()) {
      media.thumb = normalize_sns_media_url(media.thumb, media.token, false);
    }

    if (!media.url.empty() || !media.thumb.empty() || !media.md5.empty()) {
      post.media.push_back(std::move(media));
    }
  }
}

  static void parse_likes(moment_post& post, std::string_view xml) {
  const xml_reader reader(xml);
  for (const auto* list_name : {"LikeUserList", "likeUserList", "likeList", "like_user_list"}) {
    const auto blocks = collect_blocks(reader, list_name, "LikeUser|likeUser|user_comment");
    if (blocks.empty()) {
      continue;
    }
    for (const auto& block : blocks) {
      const xml_reader like_xml(block);
      moment_like like{};
      like.username = like_xml.tag("username");
      like.nickname = like_xml.first_tag({"nickname", "nickName"});
      if (!like.username.empty() || !like.nickname.empty()) {
        post.likes.push_back(std::move(like));
      }
    }
    return;
  }
}

  static void parse_comments(moment_post& post, std::string_view xml) {
  const xml_reader reader(xml);
  for (const auto* list_name :
    {"CommentUserList", "commentUserList", "commentList", "comment_user_list"}) {
    const auto blocks =
      collect_blocks(reader, list_name, "CommentUser|commentUser|comment|user_comment");
    if (blocks.empty()) {
      continue;
    }
    for (const auto& block : blocks) {
      const xml_reader comment_xml(block);
      moment_comment comment{};
      comment.id = comment_xml.first_tag({"cmtid", "commentId", "id"});
      comment.username = comment_xml.tag("username");
      comment.nickname = comment_xml.first_tag({"nickname", "nickName"});
      comment.content = comment_xml.first_tag({"content", "comment"});
      comment.ref_comment_id = comment_xml.first_tag({"refCommentId", "ref_cmtid"});
      comment.ref_username = comment_xml.first_tag({"refUsername", "replyUsername"});
      comment.ref_nickname = comment_xml.first_tag({"refNickname", "replyNickname"});
      if (!comment.id.empty() || !comment.nickname.empty() || !comment.content.empty()) {
        post.comments.push_back(std::move(comment));
      }
    }
    return;
  }
}

  static void parse_location(moment_post& post, std::string_view xml) {
  const std::regex pattern(R"(<location\b([^>]*)>)", std::regex::icase);
  std::cmatch match;
  const bool has_location_tag =
    std::regex_search(xml.data(), xml.data() + xml.size(), match, pattern);
  const std::string attrs = has_location_tag && match.size() >= 2 ? match[1].str() : std::string{};
  const xml_reader reader(xml);
  const attribute_reader location_attrs(attrs);

  moment_location location{};
  location.latitude = parse_double(first_present(
    {location_attrs.get("latitude"), location_attrs.get("x"), reader.tag("latitude"),
      reader.tag("x")}));
  location.longitude = parse_double(first_present(
    {location_attrs.get("longitude"), location_attrs.get("y"), reader.tag("longitude"),
      reader.tag("y")}));
  location.city = first_present({location_attrs.get("city"), reader.tag("city")});
  location.country = first_present({location_attrs.get("country"), reader.tag("country")});
  location.poi_name =
    first_present({location_attrs.get("poiName"), location_attrs.get("poiname"),
      reader.tag("poiName"), reader.tag("poiname")});
  location.poi_address =
    first_present({location_attrs.get("poiAddress"), location_attrs.get("poiaddress"),
      reader.tag("poiAddress"), reader.tag("poiaddress")});
  location.poi_address_name =
    first_present({location_attrs.get("poiAddressName"), location_attrs.get("poiaddressname"),
      reader.tag("poiAddressName"), reader.tag("poiaddressname")});
  location.label = first_present({location_attrs.get("label"), reader.tag("label")});

  if (location.latitude || location.longitude || !location.city.empty() ||
      !location.country.empty() || !location.poi_name.empty() || !location.label.empty()) {
    post.location = std::move(location);
  }
}

};

} // namespace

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
  return output;
}

std::string normalize_sns_media_url(
  std::string_view url, std::string_view token, bool is_video) {
  std::string fixed(url);
  if (fixed.empty()) {
    return fixed;
  }

  if (fixed.rfind("http://", 0) == 0) {
    fixed.replace(0, 7, "https://");
  }
  if (!is_video) {
    fixed = std::regex_replace(fixed, std::regex(R"(/150($|\?))"), "/0$1");
  }
  if (token.empty() || fixed.find("token=") != std::string::npos) {
    return fixed;
  }

  if (is_video) {
    const auto query = fixed.find('?');
    if (query == std::string::npos) {
      return fixed + "?token=" + std::string(token) + "&idx=1";
    }
    return fixed.substr(0, query) + "?token=" + std::string(token) + "&idx=1&" +
           fixed.substr(query + 1);
  }

  return fixed + (fixed.find('?') == std::string::npos ? "?" : "&") + "token=" +
         std::string(token) + "&idx=1";
}

moment_post parse_moment_xml(std::string_view raw_xml) {
  return moment_post_parser::parse(raw_xml);
}

moment_post parse_moment_row(const moment_row& row) {
  auto post = parse_moment_xml(row.raw_xml);
  post.id = !row.id.empty() ? row.id : row.tid;
  post.tid = row.tid;
  if (!row.username.empty()) {
    post.username = row.username;
  }
  if (!row.nickname.empty()) {
    post.nickname = row.nickname;
  }
  if (row.create_time != 0) {
    post.create_time = row.create_time;
  }
  if (row.type != 0) {
    post.type = row.type;
  }
  if (!row.content_desc.empty() &&
      (post.content_desc.empty() || row.content_desc.find('<') == std::string::npos)) {
    post.content_desc = decode_xml_text(row.content_desc);
  }
  if (post.raw_xml.empty()) {
    post.raw_xml = row.raw_xml;
  }
  return post;
}

} // namespace ksana::core
