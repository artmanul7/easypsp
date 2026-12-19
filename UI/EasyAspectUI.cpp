#include "UI/EasyAspectUI.h"
#include "Common/Common.h"
#include "UI/GameInfoCache.h"
#include "UI/EasyGameFormats.h"
#include "Core/Config.h"
#include "Core/Util/RecentFiles.h"
#include "Common/File/DirListing.h"
#include "Common/File/FileUtil.h"
#include "Common/Net/HTTPClient.h"
#include "Common/System/System.h"
#include "Common/Thread/ThreadUtil.h"
#include "Common/UI/PopupScreens.h"
#include "Common/UI/ScreenManager.h"
#include "Common/UI/ViewGroup.h"
#include <algorithm>
#include <deque>
#include <future>
#include <set>

namespace easyaspect {
Path afterPause;
static std::string Label(const std::string &key) {
	if (key == "global") return "Use global setting";
	if (key == "16:9") return "16:9 (Original PSP)";
	return key;
}
static void Notice(ScreenManager *sm, const std::string &message) {
	sm->push(new UI::MessagePopupScreen("Aspect ratio", message, "OK", ""));
}
static void Choose(ScreenManager *sm, const Edition *e, std::vector<std::string> keys) {
	auto current = Preference(e);
	auto pos = std::find(keys.begin(), keys.end(), current);
	std::vector<std::string> labels;
	for (const auto &key : keys) labels.push_back(Label(key));
	sm->push(new UI::ListPopupScreen(e ? "Aspect ratio" : "Global Aspect Ratio", labels,
		pos == keys.end() ? -1 : (int)(pos - keys.begin()), [sm, e, keys](int i) {
			auto save = [sm, e, key = keys.at(i)] {
				if (!SetPreference(e, key)) Notice(sm, "Could not save this aspect ratio.");
			};
			const std::string effective = e ? Effective(*e, keys[i]) : "16:9";
			if (e && effective != "16:9" && !CheatsFor(*e)) {
				sm->push(new UI::MessagePopupScreen("Enable cheats?",
					"The " + effective + " format needs PPSSPP cheats. Enable cheats and apply " + effective + "?",
					"Enable and apply", "Cancel", [save, e, sm](bool yes) {
						if (!yes) return;
						if (EnableFor(*e)) save();
						else Notice(sm, "Could not enable cheats for this game.");
					}));
			} else save();
		}));
}
void OpenGlobal(ScreenManager *sm) { Choose(sm, nullptr, {"16:9", "5:3", "3:2", "4:3", "8:7"}); }
void OpenPicker(ScreenManager *sm, const Edition *e) {
	if (!e) { Notice(sm, "No compatible aspect ratio patch for this edition. Original PSP is used."); return; }
	Choose(sm, e, Choices(*e));
}

void ConfirmRemoveDownloads(ScreenManager *sm) {
	sm->push(new UI::MessagePopupScreen("Remove all aspect ratio patches?",
		"Remove all downloaded aspect ratio patches from this device? Your games, cheats and format choices will be kept.",
		"Remove patches", "Cancel", [sm](bool yes) {
			if (!yes) return;
			const auto result = RemoveDownloads();
			std::string message = "Downloaded patches removed: " + std::to_string(result.removed) + ".";
			if (result.failed) message += " Some files could not be removed.";
			Notice(sm, message);
		}));
}

class Scanner final : public UI::PopupScreen {
public:
	Scanner() : PopupScreen("Find aspect ratio patches", "Close") {
		std::deque<Path> roots{g_Config.currentDirectory};
		for (const auto &p : g_Config.vPinnedPaths) roots.emplace_back(p);
		auto recent = g_recentFiles.GetRecentFiles();
		listing_ = std::async(std::launch::async, [this, roots = std::move(roots), recent = std::move(recent)]() mutable {
			SetCurrentThreadName("EasyPSP Scan");
			AndroidJNIThreadContext jniContext;
			std::set<std::string> visited;
			std::set<Path> paths;
			while (!roots.empty() && !cancel_) {
				Path dir = roots.front();
				roots.pop_front();
				if (!dir.Valid() || !dir.IsLocalType() || dir.IsRoot()) continue;
				auto key = dir.Type() == PathType::NATIVE ? File::ResolvePath(dir.ToString()) : dir.ToString();
				if (!visited.insert(key).second) continue;
				++folderCount_;
				std::vector<File::FileInfo> files;
				if (!File::GetFilesInDir(dir, &files, kGameBrowserExtensions)) continue;
				for (const auto &file : files) {
					if (!file.isDirectory) paths.insert(file.fullName);
					else if (file.name == "PSP_GAME" && File::Exists(file.fullName / "SYSDIR")) paths.insert(dir);
					else roots.push_back(file.fullName);
				}
			}
			for (const auto &name : recent) {
				Path path(name);
				if (!cancel_ && path.IsLocalType() && !paths.count(path) && File::Exists(path)) paths.insert(path);
			}
			return std::deque<Path>(paths.begin(), paths.end());
		});
	}
	~Scanner() override {
		cancel_ = true;
		if (listing_.valid()) listing_.wait();
		if (validation_.valid()) validation_.wait();
		if (request_) request_->Cancel();
	}
	const char *tag() const override { return "EasyPSPAspectScanner"; }
	void CreatePopupContents(UI::ViewGroup *parent) override {
		UI::ViewGroup *row = parent;
		if (phase_ != Phase::Review) {
			row = parent->Add(new UI::LinearLayout(ORIENT_HORIZONTAL));
			row->Add(new UI::Spinner(nullptr, 0, new UI::LinearLayoutParams(32, 32)));
		}
		label_ = row->Add(new UI::TextView(status_, phase_ == Phase::Review ? new UI::LinearLayoutParams(UI::FILL_PARENT, UI::WRAP_CONTENT) : new UI::LinearLayoutParams(1.0f)));
		label_->SetWordWrap();
		if (phase_ == Phase::Review && !missing_.empty())
			parent->Add(new UI::Choice("Download patches"))->OnClick.Add([this](UI::EventParams &) { Confirm(); });
	}
	void update() override {
		PopupScreen::update();
		if (screenManager()->topScreen() != this) return;
		if (phase_ == Phase::Scan) ScanStep();
		else if (phase_ == Phase::Download) DownloadStep();
	}
private:
	enum class Phase { Scan, Review, Download };
	Phase phase_ = Phase::Scan;
	std::string status_ = "Scanning the current games folder, pinned folders and recent games...";
	UI::TextView *label_ = nullptr;
	std::atomic<bool> cancel_{false};
	std::atomic<unsigned> folderCount_{0};
	size_t total_ = 0, done_ = 0;
	std::future<std::deque<const Edition *>> validation_;
	std::set<const Edition *> found_;
	std::deque<Path> games_;
	std::deque<std::shared_ptr<GameInfo>> pending_;
	std::deque<const Edition *> missing_;
	std::future<std::deque<Path>> listing_;
	std::shared_ptr<http::Request> request_;
	void Progress(std::string text) {
		if (text == status_) return;
		status_ = std::move(text);
		if (label_) label_->SetText(status_);
	}
	void ScanStep() {
		if (listing_.valid()) {
			if (listing_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
				Progress("Scanning folders: " + std::to_string(folderCount_.load()));
				return;
			}
			games_ = listing_.get();
			total_ = games_.size();
		}
		// Prime a few metadata reads together. Ready entries reuse PPSSPP's game-info cache.
		for (int budget = 32; budget > 0; --budget) {
			while (pending_.size() < 4 && !games_.empty()) {
				pending_.push_back(g_gameInfoCache->GetInfo(nullptr, games_.front(), GameInfoFlags::PARAM_SFO));
				games_.pop_front();
			}
			if (pending_.empty() || !pending_.front()->Ready(GameInfoFlags::PARAM_SFO)) break;
			auto info = std::move(pending_.front());
			pending_.pop_front();
			++done_;
			const auto &sfo = info->GetParamSFO();
			if (auto *e = FindEdition(sfo.GetValueString("DISC_ID"), sfo.GetValueString("DISC_VERSION"))) found_.insert(e);
		}
		if (!games_.empty() || !pending_.empty()) {
			Progress("Checking games: " + std::to_string(done_) + " / " + std::to_string(total_));
		} else {
			if (!validation_.valid()) {
				Progress("Checking downloaded patches...");
				validation_ = std::async(std::launch::async, [this, editions = found_] {
					SetCurrentThreadName("EasyPSP Cache");
					AndroidJNIThreadContext context;
					std::set<std::string> checked;
					std::deque<const Edition *> missing;
					for (auto *e : editions) {
						if (cancel_) break;
						if (checked.insert(SourceKey(*e)).second && !Cached(*e)) missing.push_back(e);
					}
					return missing;
				});
				return;
			}
			if (validation_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
			missing_ = validation_.get();
			phase_ = Phase::Review;
			status_ = "Matching game editions: " + std::to_string(found_.size()) + ". ";
			status_ += missing_.empty() ? (found_.empty() ? "Open your games folder in Games and scan again." : "Patches are available offline.") :
				std::to_string(missing_.size()) + (missing_.size() == 1 ? " patch file is available to download." : " patch files are available to download.");
			RecreateViews();
		}
	}
	void Confirm() {
		bool enable = !g_Config.bEnableCheats;
		auto message = std::to_string(found_.size()) + " matching game editions. Download missing patches";
		message += enable ? " and enable cheats in PPSSPP?" : "?";
		screenManager()->push(new UI::MessagePopupScreen("Download aspect ratio patches", message,
			enable ? "Download and enable" : "Download", "Cancel", [this, enable](bool yes) {
				if (!yes) return;
				enableAfterDownload_ = enable;
				status_ = "Downloading patches...";
				phase_ = Phase::Download;
				RecreateViews();
			}));
	}
	bool enableAfterDownload_ = false;
	void DownloadStep() {
		auto &e = *missing_.front();
		if (!request_) {
			if (!System_GetPropertyBool(SYSPROP_SUPPORTS_HTTPS)) {
				status_ = g_Config.bDisableHTTPS ? "HTTPS is disabled. Enable HTTPS and try again." :
					"HTTPS is unavailable in this build. Check the EasyPSP installation.";
				phase_ = Phase::Review;
				RecreateViews();
				return;
			}
			request_ = g_DownloadManager.StartDownload(Url(e), Path(), http::RequestFlags::KeepInMemory, nullptr, "easypsp-aspect");
			return;
		}
		if (!request_->Done()) return;
		int result = request_->ResultCode();
		std::string data;
		request_->buffer().TakeAll(&data);
		request_.reset();
		if (result != 200 || !Install(e, std::move(data))) {
			status_ = result <= 0 ? "Patch server connection failed (" + std::to_string(result) + "). Check the network and system clock." :
				"Could not download or verify the source patch (HTTP " + std::to_string(result) + "). Retry the download.";
			phase_ = Phase::Review;
		} else {
			if (enableAfterDownload_) {
				g_Config.bEnableCheats = true;
				g_Config.Save("EasyPSP patch download");
				enableAfterDownload_ = false;
			}
			missing_.pop_front();
			if (!missing_.empty()) return;
			status_ = "Patches are available offline. Open Game info > Aspect ratio to choose a format.";
			phase_ = Phase::Review;
		}
		RecreateViews();
	}
};
void OpenScanner(ScreenManager *sm) { sm->push(new Scanner()); }
}

