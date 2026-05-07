#include <ksana/core/moment.h>

#include <algorithm>
#include <charconv>
#include <cctype>
#include <cstdint>
#include <regex>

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

std::optional<double> parse_double(std::string_view text) {
  const auto value = trim(text);
  if (value.empty()) {
    return std::nullopt;
  }

  double number = 0;
  const auto* begin = value.data();
  const auto* end = value.data() + value.size();
  const auto result = std::from_chars(begin, end, number);
  if (result.ec != std::errc{} || result.ptr != end) {
    return std::nullopt;
  }
  return number;
}

int parse_int(std::string_view text) {
  const auto value = trim(text);
  if (value.empty()) {
    return 0;
  }

  int number = 0;
  const auto* begin = value.data();
  const auto* end = value.data() + value.size();
  const auto result = std::from_chars(begin, end, number);
  return result.ec == std::errc{} ? number : 0;
}

std::int64_t parse_i64(std::string_view text) {
  const auto value = trim(text);
  if (value.empty()) {
    return 0;
  }

  std::int64_t number = 0;
  const auto* begin = value.data();
  const auto* end = value.data() + value.size();
  const auto result = std::from_chars(begin, end, number);
  return result.ec == std::errc{} ? number : 0;
}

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

void parse_media(moment_post& post, std::string_view xml) {
  const std::regex pattern(R"(<media\b([^>]*)>([\s\S]*?)</media>)", std::regex::icase);
  for (std::cregex_iterator iter(xml.data(), xml.data() + xml.size(), pattern), end; iter != end;
       ++iter) {
    const auto attrs = (*iter)[1].str();
    const auto body = (*iter)[2].str();

    moment_media media{};
    media.url = first_present({tag_value(body, "url"), attr_value(attrs, "url")});
    media.thumb = first_present(
      {tag_value(body, "thumb"), tag_value(body, "thumburl"), attr_value(attrs, "thumb")});
    media.md5 = first_present({tag_value(body, "md5"), attr_value(attrs, "md5")});
    media.token = first_present({tag_value(body, "token"), attr_value(attrs, "token")});
    media.key = first_present({tag_value(body, "key"), attr_value(attrs, "key")});
    media.enc_idx = first_present(
      {tag_value(body, "encIdx"), tag_value(body, "enc_idx"), attr_value(attrs, "encIdx")});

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

void parse_likes(moment_post& post, std::string_view xml) {
  for (const auto* list_name : {"LikeUserList", "likeUserList", "likeList", "like_user_list"}) {
    const auto blocks = collect_blocks(xml, list_name, "LikeUser|likeUser|user_comment");
    if (blocks.empty()) {
      continue;
    }
    for (const auto& block : blocks) {
      moment_like like{};
      like.username = tag_value(block, "username");
      like.nickname =
        first_present({tag_value(block, "nickname"), tag_value(block, "nickName")});
      if (!like.username.empty() || !like.nickname.empty()) {
        post.likes.push_back(std::move(like));
      }
    }
    return;
  }
}

void parse_comments(moment_post& post, std::string_view xml) {
  for (const auto* list_name :
    {"CommentUserList", "commentUserList", "commentList", "comment_user_list"}) {
    const auto blocks = collect_blocks(xml, list_name, "CommentUser|commentUser|comment|user_comment");
    if (blocks.empty()) {
      continue;
    }
    for (const auto& block : blocks) {
      moment_comment comment{};
      comment.id = first_present(
        {tag_value(block, "cmtid"), tag_value(block, "commentId"), tag_value(block, "id")});
      comment.username = tag_value(block, "username");
      comment.nickname =
        first_present({tag_value(block, "nickname"), tag_value(block, "nickName")});
      comment.content =
        first_present({tag_value(block, "content"), tag_value(block, "comment")});
      comment.ref_comment_id =
        first_present({tag_value(block, "refCommentId"), tag_value(block, "ref_cmtid")});
      comment.ref_username =
        first_present({tag_value(block, "refUsername"), tag_value(block, "replyUsername")});
      comment.ref_nickname =
        first_present({tag_value(block, "refNickname"), tag_value(block, "replyNickname")});
      if (!comment.id.empty() || !comment.nickname.empty() || !comment.content.empty()) {
        post.comments.push_back(std::move(comment));
      }
    }
    return;
  }
}

void parse_location(moment_post& post, std::string_view xml) {
  const std::regex pattern(R"(<location\b([^>]*)>)", std::regex::icase);
  std::cmatch match;
  const bool has_location_tag =
    std::regex_search(xml.data(), xml.data() + xml.size(), match, pattern);
  const std::string attrs = has_location_tag && match.size() >= 2 ? match[1].str() : std::string{};

  moment_location location{};
  location.latitude = parse_double(first_present(
    {attr_value(attrs, "latitude"), attr_value(attrs, "x"), tag_value(xml, "latitude"),
      tag_value(xml, "x")}));
  location.longitude = parse_double(first_present(
    {attr_value(attrs, "longitude"), attr_value(attrs, "y"), tag_value(xml, "longitude"),
      tag_value(xml, "y")}));
  location.city = first_present({attr_value(attrs, "city"), tag_value(xml, "city")});
  location.country = first_present({attr_value(attrs, "country"), tag_value(xml, "country")});
  location.poi_name =
    first_present({attr_value(attrs, "poiName"), attr_value(attrs, "poiname"),
      tag_value(xml, "poiName"), tag_value(xml, "poiname")});
  location.poi_address =
    first_present({attr_value(attrs, "poiAddress"), attr_value(attrs, "poiaddress"),
      tag_value(xml, "poiAddress"), tag_value(xml, "poiaddress")});
  location.poi_address_name =
    first_present({attr_value(attrs, "poiAddressName"), attr_value(attrs, "poiaddressname"),
      tag_value(xml, "poiAddressName"), tag_value(xml, "poiaddressname")});
  location.label = first_present({attr_value(attrs, "label"), tag_value(xml, "label")});

  if (location.latitude || location.longitude || !location.city.empty() ||
      !location.country.empty() || !location.poi_name.empty() || !location.label.empty()) {
    post.location = std::move(location);
  }
}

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
  moment_post post{};
  post.raw_xml = std::string(raw_xml);
  post.content_desc = first_present(
    {tag_value(raw_xml, "contentDesc"), tag_value(raw_xml, "ContentDesc"),
      tag_value(raw_xml, "content"), tag_value(raw_xml, "desc")});
  post.link_title = first_present({tag_value(raw_xml, "title"), tag_value(raw_xml, "linkTitle")});
  post.link_url = first_present(
    {tag_value(raw_xml, "contentUrl"), tag_value(raw_xml, "linkUrl"), tag_value(raw_xml, "linkUrl2"),
      tag_value(raw_xml, "objectUrl")});
  post.username = tag_value(raw_xml, "username");
  post.create_time = parse_i64(tag_value(raw_xml, "createTime"));
  post.type = parse_int(tag_value(raw_xml, "type"));
  post.nickname = first_present({tag_value(raw_xml, "nickname"), tag_value(raw_xml, "nickName")});
  parse_media(post, raw_xml);
  parse_likes(post, raw_xml);
  parse_comments(post, raw_xml);
  parse_location(post, raw_xml);
  return post;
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
