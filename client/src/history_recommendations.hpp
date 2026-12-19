#pragma once
#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace history_recommendations {
inline std::string normalizeChannel(std::string_view value) {
  std::string out;
  bool pendingSpace = false;
  for (unsigned char c : value) {
    if (std::isspace(c)) { pendingSpace = !out.empty(); continue; }
    if (pendingSpace) out.push_back(' ');
    out.push_back(c < 0x80 ? char(std::tolower(c)) : char(c));
    pendingSpace = false;
  }
  return out;
}

template <class Candidate, class HistoryEntry>
void prioritizeByRecentChannels(std::vector<Candidate>& candidates, const std::vector<HistoryEntry>& history) {
  if (candidates.size() < 2 || history.empty()) return;
  const size_t limit = std::min<size_t>(history.size(), 24);
  std::unordered_map<std::string, unsigned> score;
  for (size_t i = 0; i < limit; ++i) {
    const auto channel = normalizeChannel(history[i].channel);
    if (!channel.empty()) score[channel] += unsigned(limit - i);
  }
  if (score.empty()) return;
  auto points = [&](const Candidate& item) {
    const auto it = score.find(normalizeChannel(item.channel));
    return it == score.end() ? 0u : it->second;
  };
  std::stable_sort(candidates.begin(), candidates.end(), [&](const Candidate& a, const Candidate& b) {
    return points(a) > points(b);
  });
}
}  // namespace history_recommendations
