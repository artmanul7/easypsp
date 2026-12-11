#pragma once
#include <string>
#include <vector>
#include <atomic>
struct CheatCode;
namespace easyaspect {
struct Edition;
const Edition *FindEdition(const std::string &id, const std::string &revision);
std::string Url(const Edition &e);
std::string SourceKey(const Edition &e);
bool Install(const Edition &e, std::string data);
bool Cached(const Edition &e);
void ProbeBadge(const Edition *e);
bool BadgeInstalled(const Edition &e);
struct CleanupResult { int removed = 0, failed = 0; };
CleanupResult RemoveDownloads();
std::vector<std::string> Choices(const Edition &e);
std::string Preference(const Edition *e);
bool SetPreference(const Edition *e, const std::string &value);
std::string Effective(const Edition &e, const std::string &choice);
bool CheatsFor(const Edition &e);
bool EnableFor(const Edition &e);
void Prepare(const Edition *e, const std::string &ratio);
void Append(const std::string &id, const std::string &revision, std::vector<CheatCode> &codes);
extern std::atomic<float> activeRatio;
}

