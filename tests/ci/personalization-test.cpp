#include "history_recommendations.hpp"
#include "local_library.hpp"
#include "settings.hpp"
#include "video_border.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_set>
#include <unistd.h>
#include <vector>

namespace {
struct Item { std::string channel; int id = 0; };
bool check(bool value, const char* label) {
  if (value) return true;
  std::cerr << "FAIL " << label << '\n';
  return false;
}
}

// Settings also serializes SponsorBlock preferences; this test only needs its stable name table.
namespace yt::sponsorblock {
const char* categoryName(unsigned category) {
  static const char* const names[CATEGORY_COUNT] = {"sponsor", "selfpromo", "interaction", "intro", "outro", "preview", "hook", "filler", "music_offtopic"};
  return category < CATEGORY_COUNT ? names[category] : "";
}
int categoryFromName(const std::string& name) {
  for (unsigned category = 0; category < CATEGORY_COUNT; ++category) if (name == categoryName(category)) return int(category);
  return -1;
}
}

int main() {
  bool ok = true;
  const std::vector<Item> history = {{"Canal B"}, {"Canal B"}, {"Canal A"}};
  std::vector<Item> feed = {{"Canal A", 1}, {"Canal B", 2}, {"Outro", 3}, {"CANAL B", 4}};
  history_recommendations::prioritizeByRecentChannels(feed, history);
  ok &= check(feed[0].id == 2 && feed[1].id == 4 && feed[2].id == 1 && feed[3].id == 3,
              "recent channel affinity boosts matching videos and keeps stable order");
  std::vector<Item> untouched = {{"A", 1}, {"B", 2}};
  history_recommendations::prioritizeByRecentChannels(untouched, std::vector<Item>{});
  ok &= check(untouched[0].id == 1 && untouched[1].id == 2, "empty history preserves feed order");

  std::unordered_set<uint32_t> colors;
  for (int i = video_border::VIOLET; i < video_border::COUNT; ++i)
    colors.insert(video_border::colorRgb(i));
  ok &= check(video_border::COUNT == 7 && colors.size() == 6, "six static border colors are distinct");
  ok &= check(video_border::fromName("cyan") == video_border::CYAN && video_border::fromName("invalid") < 0,
              "border names parse with invalid values rejected");
  ok &= check(std::string(i18n::get(i18n::Lang::PT, i18n::Key::SettingVideoBorder)) == "Bordas dos vídeos",
              "Portuguese UI names the independent video border option");
  ok &= check(std::string(i18n::get(i18n::Lang::ES, i18n::Key::SettingVideoBorder)).size() > 0,
              "Spanish UI has a translated border option");

  const auto dir = std::filesystem::temp_directory_path() / ("nexus-personalization-" + std::to_string(getpid()));
  std::error_code ec;
  std::filesystem::remove_all(dir, ec);
  std::filesystem::create_directories(dir, ec);
  const std::string prefix = dir.string() + "/";
  local::Library localHistory;
  local::Entry viewed{"abcdefghijk", "Video complete", "Canal B", 100, 20};
  localHistory.record(viewed);
  viewed.position = 100;
  localHistory.record(viewed, true);
  ok &= check(localHistory.history.empty() && localHistory.recent.size() == 1 && localHistory.recent[0].channel == "Canal B",
              "completed videos remain available for local recommendations but not resume");
  const std::string libraryPath = (dir / "local-library.json").string();
  ok &= check(localHistory.save(libraryPath), "recent viewing history saves to the local library");
  local::Library restoredHistory;
  ok &= check(restoredHistory.load(libraryPath) == local::Library::Loaded && restoredHistory.recent.size() == 1 &&
                  restoredHistory.recent[0].id == "abcdefghijk",
              "recent viewing history survives a v2 reload");
  local::Library migratedHistory;
  const std::string legacyLibrary = R"json({"version":1,"later":[],"history":[{"id":"abcdefghijk","title":"Video","channel":"Canal B","duration":100,"position":20,"order":1}]})json";
  ok &= check(migratedHistory.decode(legacyLibrary) && migratedHistory.recent.size() == 1 &&
                  migratedHistory.recent[0].channel == "Canal B",
              "v1 resumable history migrates into recent viewing history");
  std::string largeLegacy = R"json({"version":1,"later":[],"history":[)json";
  for (int i = 1; i <= 205; ++i) {
    if (i > 1) largeLegacy += ',';
    const std::string number = std::to_string(i);
    const std::string id = std::string(11 - number.size(), '0') + number;
    largeLegacy += "{\"id\":\"" + id + "\",\"title\":\"Video\",\"channel\":\"Canal\",\"duration\":100,\"position\":20,\"order\":" + number + "}";
  }
  largeLegacy += "]}";
  local::Library limitedMigration, migrationRoundTrip;
  const bool largeMigrationOk = limitedMigration.decode(largeLegacy);
  ok &= check(largeMigrationOk && limitedMigration.history.size() == 205 && limitedMigration.recent.size() == local::Library::recentLimit,
              "v1 migration caps recent recommendations at the v2 limit");
  ok &= check(migrationRoundTrip.decode(limitedMigration.encode()) && migrationRoundTrip.recent.size() == local::Library::recentLimit,
              "large migrated history remains readable after v2 save");
  restoredHistory.clear(true);
  ok &= check(restoredHistory.history.empty() && restoredHistory.recent.empty(),
              "clear watch history also clears local recommendation data");

  Settings saved;
  saved.videoBorder = video_border::CYAN;
  ok &= check(!ec && saved.save(prefix), "settings save the selected border palette");
  Settings loaded;
  loaded.load(prefix);
  ok &= check(loaded.videoBorder == video_border::CYAN, "border palette survives settings reload");
  {
    std::ofstream old(dir / "settings.txt", std::ios::trunc);
    old << "lang=pt\n";
  }
  Settings legacy;
  legacy.load(prefix);
  ok &= check(legacy.videoBorder == video_border::RGB, "older settings default to the existing RGB selector");
  {
    std::ofstream invalid(dir / "settings.txt", std::ios::trunc);
    invalid << "video_border=invalid\n";
  }
  Settings rejected;
  rejected.load(prefix);
  ok &= check(rejected.videoBorder == video_border::RGB, "unknown persisted border value falls back safely");
  std::filesystem::remove_all(dir, ec);
  return ok ? 0 : 1;
}
