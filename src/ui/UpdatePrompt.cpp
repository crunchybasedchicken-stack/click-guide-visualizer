#include "UpdatePrompt.hpp"

#include "core/Compat.hpp"
#include "online/UpdateCheck.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/FLAlertLayer.hpp>
#include <Geode/loader/Dirs.hpp>
#include <Geode/loader/Mod.hpp>
#include <Geode/ui/Notification.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/utils/web.hpp>
#include <string>

#if CGV_GEODE_V5
#include <Geode/utils/async.hpp>
#endif

using namespace geode::prelude;

namespace cgv {

namespace {

constexpr const char* kReleasesApi =
    "https://api.github.com/repos/ohiorizzgod67mango-a11y/click-guide-visualizer/releases/latest";
constexpr const char* kUserAgent = "ClickGuideVisualizer";
constexpr unsigned char kZipFirstByte = 'P';
constexpr unsigned char kZipSecondByte = 'K';

bool g_checked = false;

std::string packageFileName() {
    return Mod::get()->getID() + ".geode";
}

#if CGV_GEODE_V5

void writeUpdate(ByteVector const& data) {
    if (!downloadedPackageLooksValid(data.size(), data.size() > 0 ? data[0] : 0,
                                     data.size() > 1 ? data[1] : 0)) {
        Notification::create("Update file looked wrong, nothing was changed",
                             NotificationIcon::Error)
            ->show();
        return;
    }

    auto target = dirs::getModsDir() / packageFileName();
    auto staging = target;
    staging += ".new";

    auto written = file::writeBinary(staging, data);
    if (!written) {
        Notification::create("Could not save the update", NotificationIcon::Error)->show();
        return;
    }

    std::error_code code;
    std::filesystem::rename(staging, target, code);
    if (code) {
        std::filesystem::remove(staging, code);
        Notification::create("Could not replace the old file", NotificationIcon::Error)->show();
        return;
    }

    Notification::create("Updated, restart the game to finish", NotificationIcon::Success)->show();
}

void startDownload(std::string url) {
    Notification::create("Downloading the update", NotificationIcon::Info)->show();

    async::spawn(
        [url]() -> web::WebFuture {
            return web::WebRequest().userAgent(kUserAgent).get(url);
        },
        [](web::WebResponse response) {
            if (!response.ok()) {
                Notification::create("Download failed", NotificationIcon::Error)->show();
                return;
            }
            writeUpdate(response.data());
        });
}

void offerUpdate(UpdateVerdict verdict, std::string url) {
    createQuickPopup(
        "Click Guide Visualizer",
        fmt::format("Version <cy>{}</c> is out, you have <cr>{}</c>. Update now?",
                    verdict.latest, verdict.current),
        "Later", "Update",
        [url](FLAlertLayer*, bool confirmed) {
            if (confirmed) startDownload(url);
        });
}

std::string assetUrlFor(matjson::Value const& payload) {
    auto assets = payload["assets"].asArray();
    if (!assets) return {};

    std::string wanted = packageFileName();
    for (auto const& asset : assets.unwrap()) {
        auto name = asset["name"].asString().unwrapOr("");
        if (name != wanted) continue;
        return asset["browser_download_url"].asString().unwrapOr("");
    }
    return {};
}

#endif

} // namespace

bool downloadedPackageLooksValid(size_t byteCount, unsigned char first, unsigned char second) {
    if (byteCount < kMinimumUpdateBytes) return false;
    if (byteCount > kMaximumUpdateBytes) return false;
    return first == kZipFirstByte && second == kZipSecondByte;
}

void checkForUpdateOnce() {
#if CGV_GEODE_V5
    if (g_checked) return;
    g_checked = true;

    async::spawn(
        []() -> web::WebFuture {
            return web::WebRequest().userAgent(kUserAgent).get(kReleasesApi);
        },
        [](web::WebResponse response) {
            if (!response.ok()) return;

            auto payload = response.json();
            if (!payload) return;

            auto tag = payload.unwrap()["tag_name"].asString().unwrapOr("");
            if (tag.empty()) return;

            auto verdict = compareVersions(tag, Mod::get()->getVersion().toNonVString());
            if (!verdict.newer) return;

            auto url = assetUrlFor(payload.unwrap());
            if (url.empty()) return;

            offerUpdate(verdict, url);
        });
#endif
}

} // namespace cgv
