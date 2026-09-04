#include "UpdateCheck.hpp"

#include <Geode/utils/VersionInfo.hpp>

using namespace geode::prelude;

namespace cgv {

namespace {

std::string stripLeadingV(std::string text) {
    if (!text.empty() && (text.front() == 'v' || text.front() == 'V')) {
        return text.substr(1);
    }
    return text;
}

} // namespace

UpdateVerdict compareVersions(std::string latestTag, std::string currentVersion) {
    UpdateVerdict verdict;
    verdict.latest = latestTag;
    verdict.current = currentVersion;

    auto latest = VersionInfo::parse(stripLeadingV(latestTag));
    auto current = VersionInfo::parse(stripLeadingV(currentVersion));

    if (!latest || !current) return verdict;

    verdict.newer = latest.unwrap() > current.unwrap();
    return verdict;
}

} // namespace cgv
