#pragma once
#include <vector>

namespace bingo::tracks {

constexpr int kBuiltInCount = 3;

// Name shown in Settings for built-in track 0..kBuiltInCount-1.
const char* name(int index);

// Renders a built-in track as mono samples. Each one loops without a gap.
std::vector<float> render(int index);

} // namespace bingo::tracks
