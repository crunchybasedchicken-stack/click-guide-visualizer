#pragma once

#include <string>

namespace cgv {

struct UpdateVerdict {
    bool newer = false;
    std::string latest;
    std::string current;
};

UpdateVerdict compareVersions(std::string latestTag, std::string currentVersion);

} // namespace cgv
