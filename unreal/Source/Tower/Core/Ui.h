// Felles for menyene: farger, knapper og små hjelpere. Brukes av Ui.cpp og Window.cpp.
#pragma once
#include "TowerCore.h"
#include <cstdio>

namespace tower
{
namespace ink
{
inline const u32 Text = hexColor("#f3e6c8"), Dim = hexColor("#a4937f"), Faint = hexColor("#6e5a58"), Gold = hexColor("#ffd36a"), Bright = hexColor("#fff3d2"), Line = hexColor("#0b0610"), Teal = hexColor("#6af0d0"), Red = hexColor("#f0503a");
/** Vinduet: bakgrunn, brønn, stripete rader, skillelinjer og kantene. */
inline const u32 Ground = hexColor("#150f18"), Well = hexColor("#0f0a12"), Deep = hexColor("#0d0811"), Row = hexColor("#201722"), Rule_ = hexColor("#3a2a33"), Rust = hexColor("#7c4c26"), Edge = hexColor("#cf9a4c");
}

enum Id
{
	/** Gear er under null, så tallene over er fri til resten. The Forge ligger lengst ned. */
	BuildSwap = -230, BuildCopy, BuildEmpty, BuildName, BuildName2, BuildDeeds, BuildLast = BuildDeeds,
	ForgeCell = -200, ForgeSold = -170, ForgeLine = -150, ForgeOffer = -140, ForgeDo = -130, ForgeAll, ForgeBack, ForgeOn, ForgeKeep, ForgeSwap, ForgeNewer, ForgeOlder, ForgeLast = ForgeOlder,
	FirstBag = -60, FirstSpot = -30, PutOn = -10, BagBack, BagOn, HeroBefore, HeroAfter,
	Start = 1, OpenRecords, OpenNews, OpenSettings, Quit, Prev, Next, Back, Resume, ToMenu, Again, EnterDoor, Stay, TakeAll, Strike, Walk,
	VolAll = 20, VolMusic, VolFx, VolAmb, ShakeBy, FullScreen, LargeText, Flashes, FadeBar, Numbers, Reset, SpreeCount,
	LearnIt = 32, Zoom, Forget, Shut, OpenFoe, AllFoes, FoeBefore, FoeAfter,
	FirstTab = 40, FirstSide = 50, FirstLeaf = 60, FirstEcho = 90, FirstSkill = 100
};
constexpr int LineH = 14, RowH = 30, TabCount = 6;

/** Fanene i vinduet, i rekkefølge. key er tasten som åpner fanen. */
struct Tab { Mode mode; const char* name; const char* key; const char* icon; };
inline const std::array<Tab, TabCount>& tabs()
{
	static const std::array<Tab, TabCount> T = {{{Mode::Character, "Character", "C", "m_char"}, {Mode::Skills, "Talents", "T", "m_tal"}, {Mode::Journal, "Journal", "J", "m_jour"}, {Mode::Map, "Map", "M", "m_map"}, {Mode::Records, "Records", "L", "m_deed"}, {Mode::Settings, "Settings", "", "m_set"}}};
	return T;
}

inline const char* const CastKeys[] = {"Q", "R", "F"};
inline const char* const CastPad[] = {"LB", "LT", "RT"};

/** Fargen t av veien fra a til b. */
inline u32 blend(u32 a, u32 b, double t)
{
	auto v = [&](int s) { const int x = a >> s & 255, y = b >> s & 255; return static_cast<u32>(rnd(x + (y - x) * t)) << s; };
	return 0xff000000u | v(0) | v(8) | v(16);
}
inline std::string mmss(double t)
{
	char b[32];
	std::snprintf(b, sizeof(b), "%d:%02d", static_cast<int>(t) / 60, static_cast<int>(t) % 60);
	return b;
}
/** Nivåene til en Echo. */
inline std::string roman(int n) { static const char* const R[] = {"", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X"}; return n >= 0 && n <= 10 ? R[n] : "x" + std::to_string(n); }
inline std::string big(int n) { std::string s = std::to_string(n); for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3) s.insert(static_cast<size_t>(i), " "); return s; }
inline int total(const std::map<std::string, int>& m) { int n = 0; for (const auto& q : m) n += q.second; return n; }
inline std::string top(const std::map<std::string, int>& m)
{
	std::string k; int n = 0;
	for (const auto& q : m) if (q.second > n) { n = q.second; k = q.first; }
	return k;
}
}
