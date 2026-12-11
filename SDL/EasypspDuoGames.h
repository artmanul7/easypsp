// SPDX-License-Identifier: GPL-2.0-or-later
// Game-memory layouts adapted from mkaflowski/PPSSPP-Duo 0.13.0 and EasyPSP Android Duo.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <optional>
#include <unordered_set>
#include <string>
#include <utility>
#include <vector>

#include "Common/Crypto/sha256.h"
#include "Common/StringUtils.h"
#include "Core/FileSystems/MetaFileSystem.h"
#include "Core/HLE/sceCtrl.h"
#include "Core/MemMap.h"
#include "UI/EasypspDuoCatalog.h"

namespace easypsp_duo {

struct Metric {
	std::string label;
	std::string value;
};

using Point = std::pair<float, float>;

struct RaceData {
	float speed = 0, shield = 0, time = -1, lapTime = -1, lastLap = -1, bestLap = -1, topSpeed = 600;
	unsigned position = 0, lap = 0, ships = 0;
	std::vector<Point> rivals;
	Point player{};
};

struct GtData {
	float speed = 0, rpm = 0, throttle = 0, brake = 0;
	unsigned redline = 0, limit = 0;
	char gear = '-';
};

struct CityData {
	Point player;
	float heading = 0;
	std::vector<Point> markers;
	std::vector<uint32_t> colors;
	std::vector<bool> dest;
};

struct UnitData {
	std::string name;
	unsigned hp = 0, maxHP = 0, sp = 0, maxSP = 0, level = 0;
	bool enemy = false;
	unsigned portrait = 0, character = 0, slot = 0;
	bool guest = false;
	unsigned arcana = 0;
	std::array<uint16_t,10> affinities{};
};

struct CardData { unsigned id = 0, cost = 0; int type=-1,art=0; };

struct DuelData {
	unsigned player = 0, opponent = 0, phase = 0, card = 0, attack = 0, defense = 0;
	bool opponentTurn = false;
};

struct DrumPattern { const char *name; std::array<int,5> hits; int length; };
static DrumPattern DrumSong(int i,bool sequel) {
	static constexpr DrumPattern patterns[]={
		{"March",{0,0,0,1},4},{"Attack",{1,1,0,1},4},{"Defend",{2,2,0,1},4},{"Charge",{1,1,2,2},4},
		{"Retreat",{1,0,1,0},4},{"Jump",{3,3,2,2},4},{"Party",{0,1,3,3},4},{"Miracle",{3,3,3,3,3},5}};
	auto p=patterns[i]; if(i==6 && sequel)p.hits[3]=2; return p;
}
static bool DrumPrefix(const DrumPattern &pattern,const std::vector<int> &hits) {
	return int(hits.size())<=pattern.length && std::equal(hits.begin(),hits.end(),pattern.hits.begin());
}
struct DrumRhythm {
	std::vector<int> sequence, missed;
	std::array<bool,4> flash{};
	int song=-1;
};
struct DungeonMap {
    unsigned id, floor, x, y;
    float angle;
    std::array<uint8_t,72> seen{};
    bool Explored(int col,int row) const {
        if(col<0 || row<0 || col>=24 || row>=24)return false;
        return (unsigned(col)==x && unsigned(row)==y) || (seen[row*3+col/8] & (128>>(col%8)));
    }
};
struct PanelData {
	DrumRhythm rhythm;
	std::vector<Metric> metrics;
	std::vector<Point> trail;
	std::array<uint8_t, 12> blocks{};
	int drum = -1;
	std::string sequence;
	std::string hint;
	std::optional<RaceData> race;
	std::optional<GtData> telemetry;
	std::optional<Point> gtCar;
	Point direction{1,0};
	std::vector<Point> gtRivals;
	std::string carName,trackKey;
	std::optional<std::array<unsigned,5>> snake;
	bool handPhase=false;
	std::optional<CityData> city;
	std::optional<DuelData> duel;
	std::optional<DungeonMap> dungeon;
	std::vector<UnitData> units;
	std::vector<CardData> hand;
	unsigned turn = 0;
	unsigned boardFill = 0;
	int selected = -1;
};

constexpr uint32_t kRamStart = 0x08804000;
constexpr uint32_t kRamEnd = 0x0A000000;

struct RaceMapData {
	std::unordered_set<uint64_t> keys;
	std::vector<Point> points;
	float minX=0,maxX=0,minZ=0,maxZ=0;
	void Add(float x,float z) {
		if (keys.size() >= 30000) return;
		int cx=int(std::floor(x/3)), cz=int(std::floor(z/3));
		if (!keys.insert((uint64_t(uint32_t(cx))<<32) | uint32_t(cz)).second) return;
		if (points.empty()) { minX=maxX=x; minZ=maxZ=z; }
		minX=std::min(minX,x); maxX=std::max(maxX,x);
		minZ=std::min(minZ,z); maxZ=std::max(maxZ,z);
		points.emplace_back(cx*3+1.5f,cz*3+1.5f);
	}
};
struct GameState {
	PanelData panel;
	double lastLivePanel = -1;
	RaceMapData raceMap;
	uint32_t object = 0;
	uint32_t scan = 0;
	uint32_t scan2 = 0;
	uint32_t object2 = 0,object3=0,object4=0,scan3=0,scan4=0;
	std::vector<uint32_t> cars;
	bool scannedCars=false;
	uint32_t previousButtons = 0;
	double drumTime = 0,lastPersonaBattle=-10;
	std::vector<UnitData> lastPersonaUnits;
	DrumRhythm rhythm;
	double songUntil=0,missUntil=0;
	std::array<double,4> flashUntil{};
	int drum = -1;
	std::vector<Point> trail;
	int fingerprint = 0;
	double nextFingerprint = 0;
	float lastRaceTime = -1, lapStart = -1, lastLap = -1, bestLap = -1, topSpeed = 600;
	unsigned lastLapNumber = 0;
};

static const uint8_t *Ram(uint32_t address, uint32_t bytes) {
	return address >= 0x08800000 && address < kRamEnd && bytes <= kRamEnd - address && Memory::IsValidRange(address, bytes)
		? Memory::GetPointerUnchecked(address) : nullptr;
}

template <typename T>
static T Read(const uint8_t *data, size_t offset = 0) {
	T value{};
	memcpy(&value, data + offset, sizeof(value));
	return value;
}

static uint32_t Word(const uint8_t *data, size_t offset = 0) { return Read<uint32_t>(data, offset); }
static uint16_t Half(const uint8_t *data, size_t offset = 0) { return Read<uint16_t>(data, offset); }
static float Float(const uint8_t *data, size_t offset = 0) { return Read<float>(data, offset); }

static bool Matches(const uint8_t *data, std::initializer_list<std::pair<uint32_t, uint32_t>> words) {
	for (auto [offset, value] : words) if (Word(data, offset) != value) return false;
	return true;
}

// Small bounded pieces of RAM per update. No extra reads racing the PSP CPU.
template <typename Validator>
static uint32_t Scan(uint32_t &cursor, uint32_t start, uint32_t end, uint32_t span, Validator valid) {
	if (cursor < start || cursor + span > end) cursor = start;
	const uint32_t chunkEnd = std::min(cursor + 0x100000, end - span + 4);
	const uint8_t *chunk = Ram(cursor, chunkEnd - cursor + span - 4);
	if (!chunk) {
		cursor = chunkEnd;
		return 0;
	}
	for (uint32_t address = cursor; address < chunkEnd; address += 4) {
		if (valid(chunk + address - cursor)) {
			cursor = address + 4;
			return address;
		}
	}
	cursor = chunkEnd;
	return 0;
}

static void MetricValue(PanelData &out, const char *label, int value) { out.metrics.push_back({label, std::to_string(value)}); }

static void Trail(GameState &state, PanelData &out, float x, float y) {
	if (!std::isfinite(x) || !std::isfinite(y) || std::abs(x) > 1e6f || std::abs(y) > 1e6f) return;
	if (state.trail.empty() || std::hypot(state.trail.back().first - x, state.trail.back().second - y) > 1.0f) {
		if (state.trail.size() >= 360) state.trail.erase(state.trail.begin(), state.trail.begin() + 30);
		state.trail.emplace_back(x, y);
	}
	out.trail = state.trail;
}

static void DrumHit(GameState &state,int key,double now,bool sequel) {
	auto &r=state.rhythm;
	if (now-state.drumTime>1.2) r.sequence.clear();
	state.drumTime=now;state.flashUntil[key]=now+.16;
	r.sequence.push_back(key);
	bool prefix=false;
	for(int i=0;i<8;++i) {
		auto song=DrumSong(i,sequel);
		if (!DrumPrefix(song,r.sequence)) continue;
		prefix=true;
		if (int(r.sequence.size())==song.length) {
			r.song=i;state.songUntil=now+2;r.sequence.clear();return;
		}
	}
	if (!prefix) {r.missed=r.sequence;state.missUntil=now+.5;r.sequence={key};}
}
static void SampleDrums(GameState &state,double now,bool sequel) {
	constexpr std::array<uint32_t,4> keys{CTRL_SQUARE,CTRL_CIRCLE,CTRL_TRIANGLE,CTRL_CROSS};
	const uint32_t mask=__CtrlPeekButtons(), pressed=mask & ~state.previousButtons;
	state.previousButtons=mask;
	for(size_t i=0;i<keys.size();++i) if(pressed & keys[i]) DrumHit(state,i,now,sequel);
}
static void Drums(GameState &state,PanelData &out,double now) {
	auto &r=state.rhythm;
	if(now>=state.songUntil)r.song=-1;
	if(now>=state.missUntil)r.missed.clear();
	if(now-state.drumTime>1.2)r.sequence.clear();
	for(int i=0;i<4;++i)r.flash[i]=now<state.flashUntil[i];
	out.rhythm=r;
}

static void GT(GameState &state, PanelData &out, const Edition &edition) {
	auto validMap = [](const uint8_t *p) { return Matches(p, {{0, 0x4D435447}, {0x80, 0x33535854}}); };
	const auto *map = Ram(state.object2, 0x84);
	if (!map || !validMap(map)) {
		state.trail.clear();
		state.object2 = Scan(state.scan2, kRamStart, kRamEnd, 0x84, validMap);
	} else if (state.trail.empty()) {
		const uint32_t count = Word(map, 0x2C), offset = Word(map, 0x30);
		if (count >= 2 && offset >= 0x40 && offset < 0x4000 && count <= (0x4000 - offset) / 16) {
			const auto *edges = Ram(state.object2 + offset, count * 16);
			for (uint32_t i = 0; edges && i < count; ++i) {
				const auto *e = edges + i * 16;
				const float x = (Float(e) + Float(e, 8)) / 2, z = (Float(e, 4) + Float(e, 12)) / 2;
				if (std::abs(x) < 1e6f && std::abs(z) < 1e6f) state.trail.emplace_back(x, z);
			}
		}
	}
	if(map && validMap(map))out.trackKey.assign(reinterpret_cast<const char*>(map+16),20);
	out.trail = state.trail;
	// Wheel and telemetry type pointers move independently between these executables.
	const bool europe101 = strcmp(edition.id, "UCES01245") == 0 && strcmp(edition.version, "1.01") == 0;
	const unsigned carTag = europe101 ? 0x08cc27e8 : 0x08cc2e48;
	auto carValid=[=](const uint8_t *p){return Matches(p,{{0x24,carTag},{0x30,carTag},{0x3c,carTag},{0x48,carTag},{0x34,1},{0x40,2},{0x4c,3}});};
	if(state.cars.size()<8 && !state.scannedCars){
		auto prev=state.scan3;auto addr=Scan(state.scan3,kRamStart,kRamEnd,0x330,carValid);
		if(addr && std::find(state.cars.begin(),state.cars.end(),addr)==state.cars.end())state.cars.push_back(addr);
		if(prev && state.scan3<prev && !state.cars.empty())state.scannedCars=true;
	}
	for(auto addr:state.cars){
		const auto *p=Ram(addr,0x330);
		if(!p || !carValid(p)){state.cars.clear();state.scannedCars=false;state.scan3=kRamStart;break;}
		float x=Float(p,0x90),z=Float(p,0x98);
		if(!(std::abs(x)<1e5f && std::abs(z)<1e5f))continue;
		if(Word(p,0x320)==0 && !out.gtCar){
			out.gtCar=Point{x,z};out.direction={-Float(p,0x80),-Float(p,0x88)};
			out.carName.assign(reinterpret_cast<const char*>(p+0xd8),strnlen(reinterpret_cast<const char*>(p+0xd8),64));
			if(!state.object2)Trail(state,out,x,z);
		}else out.gtRivals.emplace_back(x,z);
	}
	const uint32_t holderTag = europe101 ? 0x08cc5470 : 0x08cc5ad0;
	const uint32_t gaugeTag = europe101 ? 0x08d75830 : 0x08d75eb0;
	auto valid = [=](const uint8_t *p) { return Matches(p, {{0, holderTag}, {0x1C, gaugeTag}}); };
	const auto *holder = Ram(state.object, 0x20);
	if (!holder || !valid(holder)) {
		state.object = Scan(state.scan, kRamStart, kRamEnd, 0x20, valid);
		return;
	}
	const auto *telemetry = Ram(Word(holder, 0x18), 0x14C * 3);
	if (!telemetry) return;
	uint32_t active = 0;
	char gear = '-';
	for (uint32_t offset : {0u, 0x14Cu, 0x298u}) {
		if (Float(telemetry, offset + 0x40) > Float(telemetry, active + 0x40)) active = offset;
		const uint8_t c = telemetry[offset + 0x24];
		if ((c >= '1' && c <= '9') || c == 'N' || c == 'R' || c == 'D') gear = c;
	}
	const float rpm = Float(telemetry, active + 0x40), speed = Float(telemetry, active + 0x48);
	if (!(rpm >= 0 && rpm < 30000 && speed > -50 && speed < 1000)) return;
	out.metrics = {{"Speed", StringFromFormat("%.0f km/h", speed)}, {"Engine", StringFromFormat("%.0f rpm", rpm)}, {"Gear", std::string(1, gear)}};
	const float throttle = Float(telemetry, active + 0x54), brake = Float(telemetry, active + 0x50);
	out.telemetry = GtData{std::abs(speed), rpm, std::isfinite(throttle) ? std::clamp(throttle, 0.0f, 1.0f) : 0.0f,
		std::isfinite(brake) ? std::clamp(brake, 0.0f, 1.0f) : 0.0f,
		Half(telemetry, active + 0x44), Half(telemetry, active + 0x46), gear};
	if (throttle >= 0 && throttle <= 1 && brake >= 0 && brake <= 1) {
		out.metrics.push_back({"Throttle", StringFromFormat("%.0f%%", 100 * throttle)});
		out.metrics.push_back({"Brake", StringFromFormat("%.0f%%", 100 * brake)});
	}
}

static void GTA(GameState &state, PanelData &out) {
	constexpr std::array<uint32_t, 13> pattern{0, 0, 1, 0x3fa66666, 0, 0x40000000, 0x3e4ccccd, 0x3f4ccccd, 0x3e8, 0, 0x3f800000, 0x190, 1};
	auto valid = [&](const uint8_t *p) { return memcmp(p, pattern.data(), sizeof(pattern)) == 0; };
	const auto *base = Ram(state.object, 0x3C);
	if (!base || !valid(base)) {
		state.object = Scan(state.scan, kRamStart, 0x09800000, 0x3C, valid);
		return;
	}
	const auto *matrix = Ram(Word(base, 0x38), 0x40);
	if (!matrix) return;
	const float x = Float(matrix, 0x30), y = Float(matrix, 0x34);
	const float fx = Float(matrix, 0x10), fy = Float(matrix, 0x14);
	if (!(std::abs(x) <= 5000 && std::abs(y) <= 5000 && std::abs(fx) <= 2 && std::abs(fy) <= 2)) return;
	out.metrics = {{"City X", StringFromFormat("%.1f", x)}, {"City Y", StringFromFormat("%.1f", y)}, {"Heading", StringFromFormat("%.0f deg", std::atan2(fx, fy) * 57.2958f)}};
	// The yellow line records movement. A respawn or distant save starts a new trail.
	// The original companion samples every three map pixels and breaks at sixty.
	constexpr float mapScale = 1024.0f / 4000.0f;
	float distance = 0.0f;
	if (!state.trail.empty()) {
		const Point &last = state.trail.back();
		distance = std::hypot(last.first - x, last.second - y) * mapScale;
		if (distance > 60.0f)
			state.trail.clear();
	}
	if (state.trail.empty() || distance >= 3.0f)
		Trail(state, out, x, y);
	else
		out.trail = state.trail;
	out.city = CityData{{x, y}, std::atan2(fx, fy), {}};
	constexpr unsigned count = 75, size = 0x50;
	auto validBlips = [](const uint8_t *p) {
		for (unsigned i = 0; i < count; ++i) if (Word(p, i * size + 0x34) != 0xFF00) return false;
		return true;
	};
	const auto *blips = Ram(state.object2, count * size);
	if (!blips || !validBlips(blips)) {
		state.object2 = Scan(state.scan2, kRamStart, 0x09800000, count * size, validBlips);
		return;
	}
	for (unsigned i = 0; i < count; ++i) {
		const uint8_t *blip = blips + size * i;
		const float bx = Float(blip, 0x0C), by = Float(blip, 0x10);
		if (!blip[0x33] || (bx==0 && by==0) || Word(blip, 4) == 0 || !Half(blip, 0x3E) || !(std::abs(bx) < 4000 && std::abs(by) < 4000)) continue;
		out.city->markers.emplace_back(bx, by);
		constexpr uint32_t colors[]={0xe04848,0x5cd15c,0x5e8bf2,0xf2f2f2,0xf5d547,0xd45cd8,0x4cd9e6};
		auto idx=Word(blip);
		out.city->colors.push_back(idx<std::size(colors)?colors[idx]:idx>>8);
		out.city->dest.push_back(Word(blip,4)==4);
	}
}

static void Lumines(GameState &state, PanelData &out) {
	auto valid = [](const uint8_t *p) { return Matches(p, {{0x38, 0x0880C488}, {0x40, 0x0880C5E4}}); };
	const auto *session = Ram(state.object, 0x44);
	if (!session || !valid(session)) {
		out = {};  // The old Lumines session ended. Never reuse its preview.
		state.object = Scan(state.scan, kRamStart, kRamEnd, 0x44, valid);
		return;
	}
	const auto *queue = Ram(Word(session, 0x30), 0x30), *stats = Ram(Word(session, 0x34), 0x30);
	if (!queue || !stats) return;
	const uint32_t next = Word(queue, 0x24);
	const auto *ring = Ram(Word(queue, 0x2C), 100);
	if (next >= 5 || !ring) return;
	std::array<uint8_t, 12> preview{};
	for (unsigned n = 0; n < 16; ++n) {
		const uint32_t block = Word(ring, ((next + n / 4) % 5) * 20 + 4 + (n % 4) * 4);
		if (block != 1 && block != 2) return;
		if (n >= 4) preview[n - 4] = static_cast<uint8_t>(block);
	}
	out = {};  // Commit only after the whole queue has been read.
	out.blocks = preview;
	MetricValue(out, "Score", Word(stats, 0x08));
	MetricValue(out, "Best", Word(stats, 0x0C));
	MetricValue(out, "Squares", Word(stats, 0x14));
	const unsigned seconds = Word(stats, 4) / 60;
	out.metrics.push_back({"Time", StringFromFormat("%u:%02u", seconds / 60, seconds % 60)});
	out.boardFill = ((160u - std::min(160u, Word(stats, 0x2C))) * 100 + 80) / 160;
}

static void Jeanne(PanelData &out) {
	const auto *turn = Ram(0x08ABA500, 2), *units = Ram(0x08ABA6E0, 64 * 0x140);
	if (!turn || !units || Half(turn) == 0 || Half(turn) > 999) return;
	out.turn = Half(turn);
	for (int i = 0; i < 64; ++i) {
		const uint8_t *unit = units + i * 0x140;
		const int maxHP = Half(unit, 0x36), hp = Half(unit, 0x8E), mp = Half(unit, 0x90), level = Half(unit, 0x94);
		if (maxHP < 1 || maxHP > 9999 || hp > maxHP || level > 99 || mp > 9999) continue;
		if (out.metrics.empty()) MetricValue(out, "Turn", Half(turn));
		std::string name;
		for (unsigned c = 0x0C; c < 0x2C && unit[c] >= 32 && unit[c] < 127; ++c) name += unit[c];
		if (name.empty()) name = StringFromFormat("%s %d", unit[0x30] == 2 ? "Ally" : "Enemy", i + 1);
		out.metrics.push_back({name, StringFromFormat("HP %d/%d   MP %d   Lv %d", hp, maxHP, mp, level)});
		out.units.push_back({name, static_cast<unsigned>(hp), static_cast<unsigned>(maxHP), static_cast<unsigned>(mp), Half(unit, 0x38), static_cast<unsigned>(level), unit[0x30] == 3, Half(unit,0x34),unit[0x2d],unsigned(i),unit[0x30]!=2 && unit[0x30]!=3});
	}
}

static void Persona(GameState &state,PanelData &out,double now) {
	const auto *flag = Ram(0x08B967BC, 4), *battle = Ram(0x08D03DC8, 13 * 0x118), *party = Ram(0x08CC51F8, 5 * 0x80);
	if (!flag || !battle || !party) return;
	bool field = Word(flag) == 8;
    if(!field){
        bool alive=false;
        for(int i=5;i<13;++i){
            const auto *e=battle+i*0x118;
            if(Half(e,0x3e) && Half(e,0x3e)<=2048 && Word(e)>0 && Word(e)<=Word(e,4) && Word(e,4)<=99999){alive=true;break;}
        }
        field=!alive;
    }
    if(field && now-state.lastPersonaBattle<1.5){out.units=state.lastPersonaUnits;return;}
    const auto *ptr=field?Ram(0x08CCBD5C,4):nullptr;
    const auto *object=ptr?Ram(Word(ptr),0x50):nullptr;
    const auto *table=Ram(0x08A92AD4,64),*facing=Ram(0x08CCD8CC,4);
    if(object && table && facing){
        DungeonMap map{Half(object,0x46),Half(object,0x48),object[0x2a],object[0x2c],Float(facing)};
        if(map.id<64 && map.floor<16 && map.x<24 && map.y<24 && std::isfinite(map.angle)){
            unsigned block=table[map.id]+map.floor;
            auto bits=block<168?Ram(0x08CC689C+72*block,72):nullptr;
            if(bits){std::copy_n(bits,72,map.seen.begin());out.dungeon=map;}
        }
    }
	for (int i = 0; i < (field ? 5 : 13); ++i) {
		const auto *unit = field ? party + i * 0x80 : battle + i * 0x118;
		const unsigned hp = Word(unit), maxHP = Word(unit, 4), sp = Word(unit, 8), maxSP = Word(unit, 12);
		const unsigned id = Half(unit, 0x3E);
		if (!id || id > 2048 || !maxHP || maxHP > 99999 || hp > maxHP || sp > maxSP || maxSP > 99999) continue;
		const char *side = i < 5 ? "Party" : "Enemy";
		out.metrics.push_back({StringFromFormat("%s %d", side, i < 5 ? i + 1 : i - 4), StringFromFormat("HP %u/%u   SP %u/%u", hp, maxHP, sp, maxSP)});
		std::string name;
		for(int j=0x40;j<0x64;j+=2){
			unsigned c=unit[j]*256u+unit[j+1];
			if(!c || c==65535)break;
			if(c==0x8140)name+=' ';
			else if(c>=0x101 && c<=0x11a)name+=char(c-0xa0);
			else if(c>=0xbf && c<0x100)name+=char(c-0x9f);
		}
		out.units.push_back({name, hp, maxHP, sp, maxSP, unit[0x6A], i >= 5,id,0,unsigned(i)});
	}
	if(!field){state.lastPersonaBattle=now;state.lastPersonaUnits=out.units;}
}

static void Persona3(GameState &state,PanelData &out) {
	const auto *flag=Ram(0x08c3bdb8,12);
	if(!flag || Word(flag)==UINT32_MAX || !Ram(Word(flag,8),4))return;
	unsigned tail=0x10000|(Word(flag)&65535);
	auto valid=[&](const uint8_t *p){
		if(Word(p,28)!=tail || !Ram(Word(p,8),8) || !Ram(Word(p,24),0xc+5*0x3c))return false;
		bool end=false;
		for(int i=0;i<4;i++){unsigned a=Word(p,8+4*i);if(!a)end=true;else if(end || !Ram(a,8))return false;}
		return true;
	};
	const uint8_t *group=Ram(Word(flag,8)-0xffc,32);
	if(!group || !valid(group)){
		group=Ram(state.object,32);
		if(!group || !valid(group)){state.object=Scan(state.scan,0x08800000,kRamEnd,32,valid);return;}
	}
	std::vector<UnitData> party;
	const char *names[]={"","","Yukari","Aigis","Mitsuru","Junpei","Fuuka","Akihiko","Ken","Shinjiro","Koromaru"};
	for(int i=0;i<4 && Word(group,8+4*i);++i){
		const auto *wrap=Ram(Word(group,8+4*i),8);if(!wrap || Word(wrap)!=0x10000)return;
		unsigned addr=Word(wrap,4);
		bool hero=addr==0x08e63bf0;
		if(!hero && (addr<0x08e68bb8 || addr>=0x08e68bb8+9*0x118 || (addr-0x08e68bb8)%0x118))return;
		auto p=Ram(addr,hero?16:0x118);if(!p)return;
		unsigned id=Half(p,2);if(id<1 || id>10)return;
		unsigned lv=std::clamp(hero?unsigned(Half(p,6)):unsigned(p[0x8c]),1u,99u);
		auto cap=Ram(0x08bb9148+(lv-1)*0x2c+id*4,4);if(!cap)return;
		std::string name=names[id];
		if(id==1){auto b=Ram(0x08e63bc0,0x30);for(int o=0x1e;b && o+1<0x30 && b[o]==0x80 && b[o+1]>=0x80;o+=2)name+=char(b[o+1]-0x60);if(name.empty())name="Hero";}
		party.push_back({name,Half(p,8),Half(cap),Half(p,10),Half(cap,2),lv,false,id});
	}
	auto enemies=Ram(Word(group,24),0xc+5*0x3c);unsigned n=Half(enemies,2);if(n<1 || n>5)return;
	for(unsigned i=0;i<n;++i){
		auto p=enemies+12+i*0x3c;unsigned id=Half(p,2);if(id>=336)return;
		auto row=Ram(0x08c45b50+id*0x3e,0x3e),af=Ram(0x08c4acb0+id*0x22,20),name=Ram(0x08c4fdf0+(624+id)*19,19);
		if(!row || !af || !name)return;
		UnitData u{std::string(reinterpret_cast<const char*>(name),strnlen(reinterpret_cast<const char*>(name),19)),Half(p,8),Half(row,4),Half(p,10),0,Half(p,6),true,id};
		u.arcana=row[2];
		for(unsigned k=0;k<10;++k)u.affinities[k]=Half(af,k*2);
		party.push_back(std::move(u));
	}
	out.units=std::move(party);
}
static void TagForce(PanelData &out) {
	const auto *state = Ram(0x09E64180, 0x3C), *card = Ram(0x09E4D1A0, 0x28);
	if (!state || !card) return;
	const unsigned player = Word(state, 0x0C), opponent = Word(state, 0x10), side = Word(state, 0x2C), phase = Word(state, 0x38);
	if (player > 99999 || opponent > 99999 || player + opponent == 0 || side > 1) return;
	constexpr const char *phases[] = {"Draw", "Standby", "Main 1", "Battle", "Main 2", "End"};
	MetricValue(out, "Your Life Points", player);
	MetricValue(out, "Opponent Life Points", opponent);
	out.metrics.push_back({side ? "Opponent turn" : "Your turn", phase < 6 ? phases[phase] : ""});
	const unsigned id = Word(card), attack = Word(card, 0x14), defense = Word(card, 0x18);
	out.duel = DuelData{player, opponent, phase, id <= 0x1FFF ? id : 0, attack <= 99999 ? attack : 0, defense <= 99999 ? defense : 0, side == 1};
	if (id && id <= 0x1FFF && attack <= 99999 && defense <= 99999)
		out.metrics.push_back({StringFromFormat("Card %u", id), StringFromFormat("ATK %u   DEF %u", attack, defense)});
}

static void MGA(GameState &state, PanelData &out) {
	auto valid = [](const uint8_t *p) { return Word(p, 4) == 0x0881A048; };
	const auto *hand = Ram(state.object, 0xA0);
	if (!hand || !valid(hand)) {
		state.object = Scan(state.scan, kRamStart, kRamEnd, 0xA0, valid);
		return;
	}
	const unsigned count = Half(hand, 0x98);
	const auto *cards = count <= 32 ? Ram(Word(hand, 0x9C), count * 4) : nullptr;
	if (!count || !cards) return;
	for (unsigned i = 0; i < count; ++i) if (Half(cards, 4 * i) >= 251) return;
	MetricValue(out, "Hand", count);
	for (unsigned i = 0; i < count; ++i) {
		const unsigned id = Half(cards, 4 * i);
		const auto *definition = Ram(0x089C9984 + id * 0x28, 0x28);
		std::string value = StringFromFormat("Card %u", id);
		if (definition && Word(definition) == id) value += StringFromFormat("   Cost %u", Half(definition, 0x12));
		out.metrics.push_back({StringFromFormat("Slot %u", i + 1), value});
		out.hand.push_back({id, (definition && Word(definition) == id) ? Half(definition, 0x12) : 0u, (definition && Word(definition)==id)?int(Word(definition,0x20)):-1, definition?int(Word(definition,0x24)):0});
	}
	auto linked=[&](const uint8_t *p){return Word(p,4)==0x088aa284 && Word(p,0x14)==0x088aa5b4 && Word(p,0x50)==state.object;};
	auto isStatus=[](const uint8_t *p){return Word(p,4)==0x0885ed04 && Word(p,0x14)==0x0885f200;};
	auto unit=Ram(state.object3,0x60),status=Ram(state.object4,0x90);
	if(!unit || !linked(unit))state.object3=Scan(state.scan3,kRamStart,kRamEnd,0x60,linked);
	if(!status || !isStatus(status))state.object4=Scan(state.scan4,kRamStart,kRamEnd,0x90,isStatus);
	if(unit && status && linked(unit) && isStatus(status))out.snake=std::array<unsigned,5>{Half(unit,0x54),Half(unit,0x56),Word(status,0x78),Word(status,0x84),Word(status,0x88)};
	const auto *phase=Ram(0x089e1764,4);out.handPhase=phase && Word(phase)==16;
	auto listPattern = [](const uint8_t *p) { return Word(p, 4) == 0x08859EAC && Word(p, 0x48) < 32; };
	const auto *list = Ram(state.object2, 0x4C);
	if (!list || !listPattern(list)) state.object2 = Scan(state.scan2, kRamStart, kRamEnd, 0x4C, listPattern);
	else if (Word(list, 0x48) < count) out.selected = Word(list, 0x48);
}

#include "EasypspDuoWipeout.inc"

static bool MatchesDisc(const WipeoutEdition &edition) {
	std::vector<uint8_t> header(64 * 1024);
	const int fd = pspFileSystem.OpenFile("disc0:/PSP_GAME/SYSDIR/EBOOT.BIN", FILEACCESS_READ);
	if (fd < 0) return false;
	const size_t size = pspFileSystem.ReadFile(fd, header.data(), header.size());
	pspFileSystem.CloseFile(fd);
	if (size != header.size()) return false;
	sha256_context ctx;
	uint8_t digest[32];
	sha256_starts(&ctx);
	sha256_update(&ctx, header.data(), static_cast<uint32_t>(size));
	sha256_finish(&ctx, digest);
	return memcmp(digest, edition.codePrefixHash, sizeof(digest)) == 0;
}

static const uint8_t *WipeoutPlayer(const uint8_t *table, bool verifyTable, unsigned shipState = 0) {
	constexpr unsigned stride = 0x1C0;
	if (!table || (verifyTable && (Word(table) != 0 || Word(table, stride) != 1))) return nullptr;
	unsigned racers = 0;
	const uint8_t *player = nullptr;
	for (unsigned i = 0; i < 8; ++i) {
		const uint8_t *ship = table + stride * i;
		if (Word(ship) != i || !(std::abs(Float(ship, 0x9C)) < 1e6f && std::abs(Float(ship, 0xA4)) < 1e6f)) continue;
		++racers;
		if (Word(ship, 0x84) != shipState) continue;
		const auto *ctl = Ram(Word(ship, 0x144), 0x100);
		if (ctl && !verifyTable) return ship;
		const auto *phys = ctl ? Ram(Word(ctl, 0xF0), 0x178) : nullptr;
		if (!phys) continue;
		const float speed = Float(phys, 0x174), shield = Float(ctl, 0xF8), time = Float(ship, 8);
		if (!(speed >= 0 && speed < 5000 && shield >= 0 && shield <= 100.1f && time >= 0 && time <= 7200 && Word(ship, 0x110) <= 8 && Word(ship, 0x11C) <= 15)) continue;
		if (player) return nullptr;
		player = ship;
	}
	return !verifyTable || racers >= 3 ? player : nullptr;
}

static void Wipeout(GameState &state, PanelData &out, const Edition &release, double now) {
	const auto edition = std::find_if(std::begin(kWipeoutEditions), std::end(kWipeoutEditions), [&](const auto &row) {
		return strcmp(release.id, row.id) == 0 && strcmp(release.version, row.version) == 0;
	});
	if (edition == std::end(kWipeoutEditions)) return;
	if (state.fingerprint <= 0 && now >= state.nextFingerprint) {
		state.fingerprint = MatchesDisc(*edition) ? 1 : -1;
		state.nextFingerprint = now + 5.0;
	}
	if (state.fingerprint < 0) {
		out.hint = "This executable does not match the Race profile.";
		return;
	}
	constexpr unsigned span = 8 * 0x1C0;
	const bool asia100 = strcmp(release.id, "UCAS40012") == 0 && strcmp(release.version, "1.00") == 0;
	auto findPlayer = [asia100](const uint8_t *table, bool verifyTable) {
		const auto *player = WipeoutPlayer(table, verifyTable);
		// In the captured Asian race the player transitions to state 1. Accept
		// that state only with a unique controller and a fully validated table.
		return player || !asia100 ? player : WipeoutPlayer(table, true, 1);
	};
	if (!state.object) {
		state.object = edition->knownShipTable;
		if (!state.object) {
			state.object = Scan(state.scan, edition->bssStart, edition->bssEnd, span,
				[&](const uint8_t *candidate) { return findPlayer(candidate, true) != nullptr; });
		}
	}
	const uint8_t *table = Ram(state.object, span);
	const uint8_t *player = findPlayer(table, false);
	if (!player) return;
	const auto *ctl = Ram(Word(player, 0x144), 0x100);
	const auto *phys = ctl ? Ram(Word(ctl, 0xF0), 0x178) : nullptr;
	if (!ctl) return;
	const float measured = phys ? Float(phys, 0x174) : 0;
	const float speed = measured >= 0 && measured <= 5000 ? measured : 0;
	if (!std::isfinite(Float(ctl, 0xF8)) || !std::isfinite(Float(player, 8))) return;
	out.metrics = {{"Speed", StringFromFormat("%.0f km/h", speed)}, {"Shield", StringFromFormat("%.0f%%", Float(ctl, 0xF8))},
		{"Position", std::to_string(Word(player, 0x110))}, {"Lap", std::to_string(std::max(1u, Word(player, 0x11C)))},
		{"Race time", StringFromFormat("%.1f s", Float(player, 8))}};
	RaceData race;
	race.speed = speed;
	race.shield = Float(ctl, 0xF8);
	race.time = Float(player, 8);
	race.position = Word(player, 0x110);
	race.lap = std::max(1u, Word(player, 0x11C));
	if (state.lastRaceTime >= 0 && race.time < state.lastRaceTime - 1) {
		state.lapStart = state.lastLap = state.bestLap = -1;
		state.lastLapNumber = 0;
		state.raceMap = {};
	}
	race.player = {Float(player, 0x9C), Float(player, 0xA4)};
	if (race.lap != state.lastLapNumber) {
		if (state.lapStart >= 0 && race.lap == state.lastLapNumber + 1) {
			state.lastLap = race.time - state.lapStart;
			if (state.bestLap < 0 || state.lastLap < state.bestLap) state.bestLap = state.lastLap;
		}
		state.lapStart = state.lastLapNumber ? race.time : (race.lap == 1 && race.time < 1 ? 0 : -1);
		state.lastLapNumber = race.lap;
	}
	state.lastRaceTime = race.time;
	race.lapTime = state.lapStart >= 0 ? race.time - state.lapStart : -1;
	race.lastLap = state.lastLap;
	race.bestLap = state.bestLap;
	state.topSpeed = std::max(state.topSpeed, race.speed * 1.1f);
	race.topSpeed = state.topSpeed;
	for (unsigned i = 0; i < 8; ++i) {
		const auto *ship = table + 0x1C0 * i;
		const float x = Float(ship, 0x9C), y = Float(ship, 0xA4);
		if (Word(ship) != i || !(std::abs(x) < 1e6f && std::abs(y) < 1e6f)) continue;
		state.raceMap.Add(x,y);
		++race.ships;
		if (ship != player) race.rivals.emplace_back(x, y);
	}
	out.race = std::move(race);
}

static void ReadCompanion(GameState &state, const Edition &edition, double now) {
	PanelData &out = state.panel;
	if (edition.game == Game::Lumines) {
		Lumines(state, out);
		return;
	}
	if (edition.game == Game::Wipeout || edition.game == Game::Persona3) {
		PanelData sample;
		const bool racing = edition.game == Game::Wipeout;
		if (racing) Wipeout(state, sample, edition, now);
		else Persona3(state, sample);
		if (sample.race || !sample.units.empty()) {
			state.lastLivePanel = now;
		} else if (sample.hint.empty() && state.lastLivePanel >= 0 &&
			now - state.lastLivePanel <= (racing ? 2.0 : 1.5)) {
			return;  // Preserve the last complete race/battle during an object rebuild.
		}
		out = std::move(sample);
		return;
	}
	out = {};
	out.hint = "Enter the game mode to see live data.";
	switch (edition.game) {
	case Game::Patapon: case Game::Patapon2: Drums(state, out, now); break;
	case Game::GTA:
		GTA(state, out);
		if (!out.city) out.trail = state.trail;
		break;
	case Game::GT: GT(state, out, edition); break;
	case Game::MGA: MGA(state, out); break;
	case Game::Jeanne: Jeanne(out); break;
	case Game::Persona: Persona(state,out,now); break;
	case Game::TagForce: TagForce(out); break;
	default: break;
	}
}

}  // namespace easypsp_duo


