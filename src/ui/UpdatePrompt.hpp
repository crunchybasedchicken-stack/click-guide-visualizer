#pragma once

#include <string>

namespace cgv {

constexpr size_t kMinimumUpdateBytes = 4096;
constexpr size_t kMaximumUpdateBytes = 64u * 1024u * 1024u;

void checkForUpdateOnce();

bool downloadedPackageLooksValid(size_t byteCount, unsigned char first, unsigned char second);

} // namespace cgv
