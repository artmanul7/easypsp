#include "Core/EasyAspect.h"
#include "Core/EasyAspectData.h"
#include "Core/Config.h"
#include "Core/CwCheat.h"
#include "Core/Util/PathUtil.h"
#include "Common/Crypto/sha256.h"
#include "Common/File/FileUtil.h"
#include "Common/Data/Format/IniFile.h"
#include "Common/File/DirListing.h"
#include <mutex>

namespace easyaspect {
std::atomic<float> activeRatio{0};
static std::mutex selectionLock;
static const Edition *selected;
static std::string selectedRatio;
static std::vector<Words> selectedCode;

const Edition *FindEdition(const std::string &id, const std::string &revision) { return Find(id, revision); }
static Path Directory() { return GetSysDirectory(DIRECTORY_SYSTEM) / "EasyPSP-Aspect"; }
std::string SourceKey(const Edition &e) { return sources[e.source].digest; }
std::string Url(const Edition &e) {
	return std::string("https://raw.githubusercontent.com/MarsInsanity/PPSSPP-Aspect-Ratio-Mods/d2ec3ef27946e1e3d1b2a6f7167ced68d148e7d5/") + sources[e.source].path;
}
static bool Verified(const Edition &e, const std::string &text) {
	unsigned char hash[32];
	sha256_context ctx;
	sha256_starts(&ctx);
	sha256_update(&ctx, reinterpret_cast<const uint8_t *>(text.data()), (uint32_t)text.size());
	sha256_finish(&ctx, hash);
	const char hex[] = "0123456789abcdef";
	std::string digest;
	for (auto b : hash) { digest += hex[b >> 4]; digest += hex[b & 15]; }
	return digest == sources[e.source].digest;
}
static bool Read(const Edition &e, std::string *data) {
	return File::ReadBinaryFileToString(Directory() / SourceKey(e), data) && Verified(e, *data);
}
// Game metadata workers probe once per source. Drawing covers only reads atomics.
enum class CacheState : uint8_t { Unknown, Missing, Installed };
static std::atomic<CacheState> states[std::size(sources)]{};
static std::mutex cacheLock;
static Path cacheDirectory;
static void SelectCacheDirectory() {
	const Path current = Directory();
	if (cacheDirectory == current) return;
	cacheDirectory = current;
	for (auto &state : states) state = CacheState::Unknown;
}
static bool CheckFile(const Edition &e) {
	std::string text;
	bool valid = Read(e, &text);
	states[e.source] = valid ? CacheState::Installed : CacheState::Missing;
	return valid;
}
bool Cached(const Edition &e) {
	std::lock_guard<std::mutex> guard(cacheLock);
	SelectCacheDirectory();
	return CheckFile(e);
}
void ProbeBadge(const Edition *e) {
	if (!e) return;
	std::lock_guard<std::mutex> guard(cacheLock);
	SelectCacheDirectory();
	if (states[e->source] == CacheState::Unknown) CheckFile(*e);
}
bool BadgeInstalled(const Edition &e) { return states[e.source] == CacheState::Installed; }
CleanupResult RemoveDownloads() {
	std::lock_guard<std::mutex> guard(cacheLock);
	SelectCacheDirectory();
	CleanupResult result;
	const Path dir = Directory();
	if (!File::Exists(dir)) {
		for (auto &state : states) state = CacheState::Missing;
		return result;
	}
	std::vector<File::FileInfo> files;
	if (!File::GetFilesInDir(dir, &files)) { result.failed = 1; return result; }
	for (const auto &file : files) {
		if (file.isDirectory || file.name.size() != 64 || file.name.find_first_not_of("0123456789abcdef") != std::string::npos) continue;
		if (File::Delete(file.fullName)) {
			++result.removed;
			for (size_t i = 0; i < std::size(sources); ++i)
				if (file.name == sources[i].digest) states[i] = CacheState::Missing;
		} else ++result.failed;
	}
	if (!result.failed) for (auto &state : states) state = CacheState::Missing;
	return result;
}
bool Install(const Edition &e, std::string data) {
	for (size_t pos = 0; (pos = data.find("\r\n", pos)) != std::string::npos; ++pos) data.erase(pos, 1);
	if (!Verified(e, data) || Parse(e, data).empty()) return false;
	std::lock_guard<std::mutex> guard(cacheLock);
	SelectCacheDirectory();
	File::CreateFullPath(Directory());
	// Entries are content addressed. A partial write is rejected and retried on the next scan.
	return File::WriteStringToFile(false, data, Directory() / SourceKey(e)) && CheckFile(e);
}
static Formats Available(const Edition &e) {
	std::string text;
	return Read(e, &text) ? Parse(e, text) : Formats{};
}
std::vector<std::string> Choices(const Edition &e) {
	std::vector<std::string> choices{"global", "16:9"};
	for (const auto &entry : Available(e)) choices.push_back(entry.first);
	return choices;
}
static Path ChoicePath(const Edition *e) {
	return Directory() / (e ? std::string(e->id) + "-" + e->revision + ".choice" : "global.choice");
}
std::string Preference(const Edition *e) {
	std::string value;
	if (File::ReadBinaryFileToString(ChoicePath(e), &value) && (value == "global" || Fraction(value) > 0)) return value;
	return e ? "global" : "16:9";
}
bool SetPreference(const Edition *e, const std::string &value) {
	File::CreateFullPath(Directory());
	return File::WriteStringToFile(false, value, ChoicePath(e));
}
std::string Effective(const Edition &e, const std::string &choice) {
	return Resolve(choice, Preference(nullptr), Available(e));
}
bool CheatsFor(const Edition &e) {
	bool enabled = g_Config.bEnableCheats, exists;
	const auto path = GetGameConfigFilePath(GetSysDirectory(DIRECTORY_SYSTEM), e.id, &exists);
	IniFile ini;
	if (exists && ini.Load(path))
		if (auto *section = ini.GetSection("General")) section->Get("EnableCheats", &enabled);
	return enabled;
}
bool EnableFor(const Edition &e) {
	bool exists;
	const auto path = GetGameConfigFilePath(GetSysDirectory(DIRECTORY_SYSTEM), e.id, &exists);
	if (exists) {
		IniFile ini;
		if (!ini.Load(path)) return false;
		ini.GetOrCreateSection("General")->Set("EnableCheats", true);
		return ini.Save(path);
	}
	g_Config.bEnableCheats = true;
	g_Config.Save("EasyPSP aspect ratio");
	return true;
}
void Prepare(const Edition *e, const std::string &ratio) {
	std::lock_guard<std::mutex> guard(selectionLock);
	activeRatio.store(0);
	selected = e;
	selectedRatio = ratio;
	selectedCode.clear();
	if (e && ratio != "16:9") selectedCode = Available(*e)[ratio];
}
void Append(const std::string &id, const std::string &revision, std::vector<CheatCode> &codes) {
	std::lock_guard<std::mutex> guard(selectionLock);
	if (!selected || selectedCode.empty() || id != selected->id || revision != selected->revision) return;
	CheatCode code;
	code.name = "EasyPSP " + selectedRatio;
	for (auto [addr, value] : selectedCode) code.lines.push_back({addr, value});
	codes.push_back(std::move(code));
	activeRatio.store(Fraction(selectedRatio));
}
}

