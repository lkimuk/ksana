#include <ksana/core/moment.h>

#include <sqlite3.h>

#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

class sqlite_fixture {
public:
  explicit sqlite_fixture(const std::filesystem::path& path) {
    sqlite3* handle = nullptr;
    if (sqlite3_open(path.string().c_str(), &handle) != SQLITE_OK) {
      const std::string message = handle != nullptr ? sqlite3_errmsg(handle) : "sqlite open failed";
      if (handle != nullptr) {
        sqlite3_close(handle);
      }
      throw std::runtime_error(message);
    }
    db_.reset(handle);
  }

  void exec(std::string_view sql) const {
    char* error = nullptr;
    if (sqlite3_exec(db_.get(), std::string(sql).c_str(), nullptr, nullptr, &error) != SQLITE_OK) {
      std::string message = error != nullptr ? error : "sqlite exec failed";
      sqlite3_free(error);
      throw std::runtime_error(message);
    }
  }

private:
  struct database_deleter {
    void operator()(sqlite3* db) const noexcept { sqlite3_close(db); }
  };

  std::unique_ptr<sqlite3, database_deleter> db_;
};

std::filesystem::path make_db_path() {
  const auto root =
    std::filesystem::temp_directory_path() / ("ksana-moment-tests-" + std::to_string(std::rand()));
  std::filesystem::remove_all(root);
  std::filesystem::create_directories(root);
  return root / "sns.db";
}

std::string blob_hex(std::string_view text) {
  static constexpr char digits[] = "0123456789ABCDEF";
  std::string output;
  output.reserve(text.size() * 2);
  for (const unsigned char value : text) {
    output.push_back(digits[value >> 4]);
    output.push_back(digits[value & 0x0f]);
  }
  return output;
}

std::string sql_blob(std::string_view text) { return "x'" + blob_hex(text) + "'"; }

std::string moment_xml(std::string_view username, std::string_view body, int create_time) {
  return "<TimelineObject>"
         "<username>" +
         std::string(username) +
         "</username>"
         "<nickname>Alice XML</nickname>"
         "<createTime>" +
         std::to_string(create_time) +
         "</createTime>"
         "<type>2</type>"
         "<contentDesc>" +
         std::string(body) +
         "</contentDesc>"
         "<ContentObject>"
         "<mediaList>"
         "<media>"
         "<url>http://example.test/image/150</url>"
         "<thumb>http://example.test/thumb/150</thumb>"
         "<md5>image_md5</md5>"
         "<token>token123</token>"
         "<key>media_key</key>"
         "<encIdx>7</encIdx>"
         "<type>2</type>"
         "<width>640</width>"
         "<height>480</height>"
         "<size>123456</size>"
         "<live>"
         "<duration>9</duration>"
         "<size>654321</size>"
         "<md5>live_md5</md5>"
         "<fileid>live_file_id</fileid>"
         "<hdsize>765432</hdsize>"
         "<hdmd5>live_hd_md5</hdmd5>"
         "<hdfileid>live_hd_file_id</hdfileid>"
         "<stillimagetimems>1200</stillimagetimems>"
         "<videoUrl>http://example.test/live.mp4</videoUrl>"
         "</live>"
         "</media>"
         "</mediaList>"
         "</ContentObject>"
         "<LikeUserList>"
         "<LikeUser><username>bob</username><nickname>Bob</nickname></LikeUser>"
         "</LikeUserList>"
         "<CommentUserList>"
         "<CommentUser><cmtid>c1</cmtid><username>carol</username><nickname>Carol</nickname>"
         "<content>nice &amp; neat</content>"
         "<emoji cdnurl=\"http://emoji.test/source\" md5=\"emoji_md5\" "
         "encrypturl=\"http://emoji.test/encrypted\" aeskey=\"emoji_key\" "
         "width=\"120\" height=\"80\" />"
         "</CommentUser>"
         "</CommentUserList>"
         "<location latitude=\"31.2\" longitude=\"121.5\" city=\"Shanghai\" "
         "poiName=\"The Bund\" />"
         "</TimelineObject>";
}

void create_sns_db(const std::filesystem::path& path) {
  sqlite_fixture db(path);
  db.exec("create table SnsTimeLine("
          "snsId text,"
          "tid text,"
          "userName text,"
          "nickName text,"
          "createTime integer,"
          "type integer,"
          "contentDesc blob,"
          "objectDesc blob);");
  db.exec("insert into SnsTimeLine values"
          "('1', 't1', 'alice', 'Alice Row', 100, 1, " +
          sql_blob("row body one") + ", " + sql_blob(moment_xml("alice", "xml body one", 100)) +
          "),"
          "('2', 't2', 'bob', 'Bob Row', 300, 1, " +
          sql_blob("row body two") + ", " + sql_blob(moment_xml("bob", "xml body two", 300)) +
          "),"
          "('3', 't3', 'alice', 'Alice Row', 200, 1, " +
          sql_blob("row body three") + ", " + sql_blob(moment_xml("alice", "xml body three", 200)) +
          ");");
}

void create_sns_db_without_username_column(const std::filesystem::path& path) {
  sqlite_fixture db(path);
  db.exec("create table SnsTimeLine("
          "snsId text,"
          "createTime integer,"
          "objectDesc blob);");
  db.exec("insert into SnsTimeLine values"
          "('1', 300, " +
          sql_blob(moment_xml("bob", "xml body two", 300)) +
          "),"
          "('2', 200, " +
          sql_blob(moment_xml("alice", "xml body three", 200)) + ");");
}

void require(bool condition, std::string_view message) {
  if (!condition) {
    throw std::runtime_error(std::string(message));
  }
}

void write_binary_file(const std::filesystem::path& path, std::string_view data) {
  std::filesystem::create_directories(path.parent_path());
  std::ofstream output(path, std::ios::binary | std::ios::trunc);
  if (!output) {
    throw std::runtime_error("failed to create test file");
  }
  output.write(data.data(), static_cast<std::streamsize>(data.size()));
  if (!output) {
    throw std::runtime_error("failed to write test file");
  }
}

std::string file_url(const std::filesystem::path& path) {
  auto text = std::filesystem::absolute(path).generic_string();
  if (text.size() >= 2 && text[1] == ':') {
    return "file:///" + text;
  }
  return "file://" + text;
}

void run_moment_export_tests() {
  const auto db_path = make_db_path();
  create_sns_db(db_path);

  ksana::core::moment_export_options options;
  options.sns_db_path = db_path;
  options.limit = 2;

  const auto posts = ksana::core::export_moments(options);
  require(posts.size() == 2, "limit should cap exported moments");
  require(posts[0].id == "2", "moments should be sorted by create time desc");
  require(posts[0].username == "bob", "row username should be preserved");
  require(posts[0].nickname == "Bob Row", "row nickname should override xml nickname");
  require(posts[0].content_desc == "row body two", "contentDesc should decode blob text");
  require(posts[0].media.size() == 1, "media should be parsed");
  require(posts[0].media[0].url.find("https://") == 0, "media URL should be normalized to https");
  require(posts[0].media[0].url.find("/0") != std::string::npos,
    "image media URL should request original image");
  require(posts[0].media[0].url.find("token=token123") != std::string::npos,
    "media token should be appended");
  require(posts[0].media[0].type == 2, "media type should be parsed");
  require(posts[0].media[0].width == 640, "media width should be parsed");
  require(posts[0].media[0].height == 480, "media height should be parsed");
  require(posts[0].media[0].size == 123456, "media size should be parsed");
  require(posts[0].media[0].live.has_value(), "live photo metadata should be parsed");
  require(posts[0].media[0].live->video_url.find("https://") == 0,
    "live photo video URL should be normalized");
  require(posts[0].media[0].live->md5 == "live_md5", "live photo md5 mismatch");
  require(posts[0].media[0].live->file_id == "live_file_id", "live photo file id mismatch");
  require(posts[0].media[0].live->size == 654321, "live photo size mismatch");
  require(posts[0].media[0].live->hd_md5 == "live_hd_md5", "live photo hd md5 mismatch");
  require(
    posts[0].media[0].live->hd_file_id == "live_hd_file_id", "live photo hd file id mismatch");
  require(posts[0].media[0].live->hd_size == 765432, "live photo hd size mismatch");
  require(posts[0].media[0].live->duration == 9, "live photo duration mismatch");
  require(
    posts[0].media[0].live->still_image_time_ms == 1200, "live photo still image time mismatch");
  require(posts[0].likes.size() == 1, "likes should be parsed");
  require(posts[0].comments.size() == 1, "comments should be parsed");
  require(posts[0].comments[0].content == "nice & neat", "comment XML entities should decode");
  require(posts[0].comments[0].emojis.size() == 1, "comment emojis should be parsed");
  require(
    posts[0].comments[0].emojis[0].url == "http://emoji.test/source", "comment emoji URL mismatch");
  require(posts[0].comments[0].emojis[0].md5 == "emoji_md5", "comment emoji md5 mismatch");
  require(posts[0].comments[0].emojis[0].encrypt_url == "http://emoji.test/encrypted",
    "comment emoji encrypted URL mismatch");
  require(posts[0].comments[0].emojis[0].aes_key == "emoji_key", "comment emoji aes key mismatch");
  require(posts[0].comments[0].emojis[0].width == 120, "comment emoji width mismatch");
  require(posts[0].comments[0].emojis[0].height == 80, "comment emoji height mismatch");
  require(posts[0].location.has_value(), "location should be parsed");
  require(posts[0].location->city == "Shanghai", "location city mismatch");

  options.username = "alice";
  options.limit = 10;
  const auto alice_posts = ksana::core::export_moments(options);
  require(alice_posts.size() == 2, "username filter should return matching posts");
  require(alice_posts[0].username == "alice", "username filter should keep alice");
  require(alice_posts[0].create_time == 200, "filtered posts should stay sorted");

  std::size_t callback_count = 0;
  options.limit = 1;
  ksana::core::export_moments(options, [&](ksana::core::moment_post post) {
    require(post.username == "alice", "callback export should respect username filter");
    ++callback_count;
  });
  require(callback_count == 1, "callback export should respect limit");

  std::filesystem::remove_all(db_path.parent_path());

  const auto no_username_db_path = make_db_path();
  create_sns_db_without_username_column(no_username_db_path);
  options = {};
  options.sns_db_path = no_username_db_path;
  options.username = "alice";
  options.limit = 1;
  const auto xml_filtered_posts = ksana::core::export_moments(options);
  require(xml_filtered_posts.size() == 1, "username filter should fall back to parsed XML");
  require(xml_filtered_posts[0].username == "alice", "XML username fallback mismatch");
  std::filesystem::remove_all(no_username_db_path.parent_path());
}

void run_moment_media_download_tests() {
  const auto root = std::filesystem::temp_directory_path() /
                    ("ksana-moment-media-tests-" + std::to_string(std::rand()));
  std::filesystem::remove_all(root);
  std::filesystem::create_directories(root);

  const auto media_path = root / "source" / "image.jpg";
  const auto thumb_path = root / "source" / "thumb.jpg";
  const auto live_path = root / "source" / "live.mp4";
  write_binary_file(media_path, "image-bytes");
  write_binary_file(thumb_path, "thumb-bytes");
  write_binary_file(live_path, "live-bytes");

  ksana::core::moment_post post;
  post.id = "post:1";
  ksana::core::moment_media media;
  media.url = file_url(media_path);
  media.thumb = file_url(thumb_path);
  media.md5 = "media_md5";
  media.live = ksana::core::moment_live_photo{};
  media.live->video_url = file_url(live_path);
  post.media.push_back(media);

  ksana::core::moment_media_download_options options;
  options.output_dir = root / "downloads";
  options.include_thumbnails = true;
  options.include_live_videos = true;

  const auto downloaded = ksana::core::download_moment_media(post, options);
  require(downloaded.size() == 3, "media download should include media, thumbnail, and live video");
  require(downloaded[0].status == ksana::core::moment_media_download_status::downloaded,
    "media file should be downloaded");
  require(
    downloaded[0].kind == ksana::core::moment_media_download_kind::media, "media kind mismatch");
  require(downloaded[0].byte_size == 11, "media byte size mismatch");
  require(std::filesystem::exists(downloaded[0].path), "media output should exist");
  require(downloaded[1].status == ksana::core::moment_media_download_status::downloaded,
    "thumbnail file should be downloaded");
  require(downloaded[1].kind == ksana::core::moment_media_download_kind::thumbnail,
    "thumbnail kind mismatch");
  require(downloaded[1].byte_size == 11, "thumbnail byte size mismatch");
  require(std::filesystem::exists(downloaded[1].path), "thumbnail output should exist");
  require(downloaded[2].status == ksana::core::moment_media_download_status::downloaded,
    "live video file should be downloaded");
  require(downloaded[2].kind == ksana::core::moment_media_download_kind::live_video,
    "live video kind mismatch");
  require(downloaded[2].byte_size == 10, "live video byte size mismatch");
  require(std::filesystem::exists(downloaded[2].path), "live video output should exist");

  const auto skipped = ksana::core::download_moment_media(post, options);
  require(skipped.size() == 3, "skipped result count mismatch");
  require(skipped[0].status == ksana::core::moment_media_download_status::skipped_existing,
    "existing media should be skipped");
  require(skipped[1].status == ksana::core::moment_media_download_status::skipped_existing,
    "existing thumbnail should be skipped");
  require(skipped[2].status == ksana::core::moment_media_download_status::skipped_existing,
    "existing live video should be skipped");

  post.media[0].url = "unsupported://example.test/image";
  const auto failed = ksana::core::download_moment_media(post, options);
  require(!failed.empty(), "failed download should still return a result");
  require(failed[0].status == ksana::core::moment_media_download_status::failed,
    "unsupported URL should fail per item");
  require(!failed[0].error.empty(), "failed result should include an error");

  std::filesystem::remove_all(root);
}

} // namespace

int main() {
  try {
    run_moment_export_tests();
    run_moment_media_download_tests();
  }
  catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
  return 0;
}
