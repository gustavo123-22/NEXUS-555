#pragma once
#include <string>
#include <cstdint>

namespace video_border {
enum Palette { RGB = 0, VIOLET, BLUE, CYAN, GREEN, ORANGE, WHITE, COUNT };

inline constexpr uint32_t colorRgb(int palette) {
  switch (palette) {
    case VIOLET: return 0xc084fc;
    case BLUE: return 0x60a5fa;
    case CYAN: return 0x22d3ee;
    case GREEN: return 0x4ade80;
    case ORANGE: return 0xfb923c;
    case WHITE: return 0xf4f4f5;
    default: return 0;
  }
}
inline constexpr const char* name(int palette) {
  switch (palette) {
    case VIOLET: return "violet";
    case BLUE: return "blue";
    case CYAN: return "cyan";
    case GREEN: return "green";
    case ORANGE: return "orange";
    case WHITE: return "white";
    default: return "rgb";
  }
}
inline int fromName(const std::string& value) {
  for (int i = 0; i < COUNT; ++i) if (value == name(i)) return i;
  return -1;
}
}  // namespace video_border
