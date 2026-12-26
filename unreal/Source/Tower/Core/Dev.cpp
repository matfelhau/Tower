// UTVIKLERPANELET. Se Dev.h.
#include "Dev.h"
#include <chrono>
#include <cstdio>
#include <sstream>

namespace tower
{
namespace
{
enum Row { GoDoor, GoBoss, GoHearth, Hero, PlaceFoe, Souls, AllSkills, NoSkills, God, Heal, Exit, Meter, RowCount };
constexpr int FoeCount = static_cast<int>(Foe::Dukke) + 1, MaxFoes = 200;
constexpr size_t Window = 240;
constexpr double ReportEvery = 5;

int doors() { return static_cast<int>(doorDefs().size()); }
int floors(int door) { return doorDefs()[static_cast<size_t>(door)].endless ? 200 : static_cast<int>(planDoor(doorDefs()[static_cast<size_t>(door)], 1).size()); }
int around(int v, int n) { return (v % n + n) % n; }
}

void Dev::note(const std::string& s)
{
	char b[24];
	std::snprintf(b, sizeof(b), "%8.2f  ", clock);
	text += b + s + "\n";
}

bool Dev::jump(Game& g, int d, int f, u32 seed)
{
	if (d < 0 || d >= doors() || f < 0 || f >= floors(d)) return false;
	Run r = g.runFor(d, seed);
	r.dev = true; r.i = f;
	g.begin(r);
	lastFloor = -1;
	return true;
}

/** Fordeler fiendene på ledige ruter rundt helten, nærmest først, men ikke helt inntil. */
bool Dev::place(Game& g, Foe type, int n)
{
	if (g.mode != Mode::Play || n < 1 || static_cast<int>(g.foes.size()) + n > MaxFoes) return false;
	std::vector<std::pair<double, int>> l;
	const Cell* here = g.cellAt(g.p.x, g.p.z);
	const std::vector<int> way = flood(g.F.cells, here ? at(here->i, here->j) : g.p.safe);
	for (size_t k = 0; k < g.F.cells.size(); k++)
	{
		const Cell& c = g.F.cells[k];
		const double d = hyp(c.i - g.p.x, c.j - g.p.z);
		if (way[k] >= 0 && d > 2) l.push_back({d, static_cast<int>(k)});
	}
	if (l.empty()) return false;
	std::sort(l.begin(), l.end());
	for (int i = 0; i < n; i++) { const Cell& c = g.F.cells[static_cast<size_t>(l[static_cast<size_t>(i) % l.size()].second)]; g.spawn(type, c.i, c.j); }
	return true;
}

bool Dev::one(Game& g, const std::string& line)
{
	std::istringstream in(line);
	std::string word, name;
	in >> word;
	if (word == "door" || word == "boss")
	{
		int d = 0, f = 0;
		if (!(in >> d) || d < 1 || d > doors()) return false;
		if (word == "boss") f = doorDefs()[static_cast<size_t>(d - 1)].endless ? 5 : floors(d - 1); else if (!(in >> f)) return false;
		u32 seed = 0;
		if (!(in >> seed)) seed = static_cast<u32>(std::chrono::steady_clock::now().time_since_epoch().count()) % 1000000000u;
		return jump(g, d - 1, f - 1, seed);
	}
	if (word == "choir" || word == "queen")
	{
		// Første frø der sjefen venter øverst i The Bell Tower
		for (u32 seed = 1; seed < 100; seed++) if (planDoor(doorDefs()[1], seed).back().boss == (word == "queen" ? Foe::Dronning : Foe::Kormester)) return jump(g, 1, floors(1) - 1, seed);
		return false;
	}
	if (word == "hearth") { g.enterHub(); lastFloor = -1; return true; }
	if (word == "hero")
	{
		in >> name;
		for (int c = 0; c < 3; c++)
		{
			if (name != classDef(static_cast<Cls>(c)).id) continue;
			g.save.cls = static_cast<Cls>(c);
			if (g.mode != Mode::Play || g.F.spec.hub) { g.enterHub(); return true; }
			Run r = g.run; r.dev = true; r.cls = g.save.cls; g.begin(r);
			return true;
		}
		return false;
	}
	if (word == "foe")
	{
		int n = 0;
		if (!(in >> name >> n)) return false;
		for (int i = 0; i < FoeCount; i++) if (name == foeDef(static_cast<Foe>(i)).id) return place(g, static_cast<Foe>(i), n);
		return false;
	}
	if (word == "named")
	{
		// named 1 til 15, i rekkefølgen i namedDef
		int n = 0; if (!(in >> n) || n < 1 || n > NamedCount || g.mode != Mode::Play || g.F.spec.hub) return false;
		if (!place(g, namedDef(n - 1).base, 1)) return false;
		const double x = g.foes.back().x, z = g.foes.back().z; g.foes.pop_back(); g.rouse(n - 1, x, z);
		return true;
	}
	if (word == "souls") { int n = 0; if (!(in >> n) || n < 0 || n > 1000000) return false; g.save.souls = std::min(g.save.souls + n, 1000000000); return true; }
	if (word == "skills")
	{
		in >> name;
		if (name != "all" && name != "none") return false;
		for (int c = 0; c < 3; c++)
		{
			const Cls each = static_cast<Cls>(c);
			g.save.tree(each) = Talents();
			if (name == "all") for (int i = 0; i < TalentCount; i++) g.save.tree(each).add(each, i);
		}
		g.save.counted();
		g.p.hp = g.p.max = classDef(g.p.cls).hp + g.save.tree(g.p.cls).stat(Stat::Hearts);
		return true;
	}
	if (word == "echo")
	{
		// echo <id> <antall>, og echo on gir valget etter hver etasje
		int n = 1;
		in >> name;
		if (name == "on") { g.run.dev = g.run.echoes = true; return true; }
		if (!(in >> n)) n = 1;
		for (int i = 0; i < EchoCount; i++) if (name == echoDef(static_cast<Echo>(i)).id) { if (n < 0 || n > 999) return false; g.run.dev = true; g.run.echo[static_cast<size_t>(i)] = n; return true; }
		return false;
	}
	if (word == "god") { immortal = !immortal; if (!immortal) g.p.inv = 0; return true; }
	if (word == "heal") { g.p.hp = g.p.max; return true; }
	if (word == "exit") { if (g.mode != Mode::Play || g.F.spec.hub || g.F.theme().boss) return false; g.F.need = 0; return true; }
	return false;
}

bool Dev::command(Game& g, const std::string& line)
{
	std::istringstream in(line);
	bool any = false;
	for (std::string s; std::getline(in, s, ';');)
	{
		const size_t a = s.find_first_not_of(' ');
		if (a == std::string::npos) continue;
		s = s.substr(a);
		any = true;
		const bool ok = one(g, s);
		if (ok && !g.run.lab) g.run.dev = true;
		note("> " + s + (ok ? "" : "   (not possible)"));
		answer = ok ? "" : "Not possible here: " + s;
		if (!ok) return false;
	}
	return any;
}

// ---------------------------------------------------------------- panelet
std::string Dev::rowCommand(int i) const
{
	auto n = [](int v) { return std::to_string(v); };
	switch (i)
	{
	case GoDoor: return "door " + n(door + 1) + " " + n(floor + 1);
	case GoBoss: return "boss " + n(door + 1);
	case GoHearth: return "hearth";
	case Hero: return std::string("hero ") + classDef(static_cast<Cls>(hero)).id;
	case PlaceFoe: return std::string("foe ") + foeDef(static_cast<Foe>(foeKind)).id + " " + n(count);
	case Souls: return "souls 100";
	case AllSkills: return "skills all";
	case NoSkills: return "skills none";
	case God: return "god";
	case Heal: return "heal";
	case Exit: return "exit";
	default: return "";
	}
}

std::string Dev::rowText(int i) const
{
	const std::string where = doorDefs()[static_cast<size_t>(door)].name;
	switch (i)
	{
	case GoDoor: return "Go to  < " + where + ", floor " + std::to_string(floor + 1) + " >";
	case GoBoss: return "Go to the boss of  < " + where + " >";
	case GoHearth: return "Go to the Hearth";
	case Hero: return std::string("Play as  < ") + classDef(static_cast<Cls>(hero)).name + " >";
	case PlaceFoe: return "Place " + std::to_string(count) + "  < " + foeDef(static_cast<Foe>(foeKind)).name + " >";
	case Souls: return "Get 100 souls";
	case AllSkills: return "Learn every skill";
	case NoSkills: return "Forget every skill";
	case God: return std::string("Immortal: ") + (immortal ? "on" : "off");
	case Heal: return "Heal";
	case Exit: return "Open the way out";
	default: return std::string("Frame time: ") + (meter ? "on" : "off");
	}
}

void Dev::change(int by)
{
	if (row == GoDoor)
	{
		// Går gjennom alle etasjene bak alle dørene i én rekke
		floor += by;
		if (floor < 0) { door = around(door - 1, doors()); floor = floors(door) - 1; }
		else if (floor >= floors(door)) { door = around(door + 1, doors()); floor = 0; }
	}
	else if (row == GoBoss) { door = around(door + by, doors()); floor = 0; }
	else if (row == Hero) hero = around(hero + by, 3);
	else if (row == PlaceFoe) foeKind = around(foeKind + by, FoeCount);
}

void Dev::draw(Game& g)
{
	Canvas& U = g.U;
	const u32 Back = hexColor("#150e1a"), Text = hexColor("#f3e6c8"), Gold = hexColor("#ffd36a"), Red = hexColor("#f0503a");
	if (meter)
	{
		char b[64];
		std::snprintf(b, sizeof(b), "%.1f ms, worst %.1f   %d enemies%s", average(), worst(), static_cast<int>(g.foes.size()), immortal ? "   immortal" : "");
		U.text(U.W - U.textWidth(b) - 8, U.H - 18, b, worst() > 1000 / 60. ? Red : Text, 1, true);
	}
	if (!open) return;
	const int x = 14, y = 14, w = 330, h = RowCount * 18 + 54;
	U.rect(x, y, w, h, Back);
	U.text(x + 12, y + 8, "Developer panel", Gold, 1);
	for (int i = 0; i < RowCount; i++) U.text(x + 12, y + 30 + i * 18, (i == row ? "> " : "  ") + rowText(i), i == row ? Gold : Text, 1);
	if (!answer.empty()) U.text(x + 12, y + h - 18, answer, Red, 1);
}

// ---------------------------------------------------------------- måling og logg
double Dev::average() const
{
	double s = 0;
	for (const double v : times) s += v;
	return times.empty() ? 0 : s / static_cast<double>(times.size());
}

double Dev::worst() const { return times.empty() ? 0 : *std::max_element(times.begin(), times.end()); }

void Dev::watch(Game& g, double dt, double ms)
{
	if (times.size() < Window) times.push_back(ms); else times[at_ = (at_ + 1) % Window] = ms;
	clock += dt; frames++; gap = std::max(gap, dt); slow += dt > 1 / 50.;
	if (g.mode == Mode::Play && g.run.i != lastFloor)
	{
		lastFloor = g.run.i; lastHp = g.p.hp;
		std::ostringstream o;
		if (g.F.spec.hub) o << "floor The Hearth";
		else o << "floor " << g.F.name() << "   door " << g.run.door + 1 << " floor " << g.run.i + 1 << " seed " << g.run.seed << " hero " << classDef(g.p.cls).id << " enemies " << g.foes.size();
		note(o.str());
	}
	if (g.p.hp < lastHp) note("hurt, " + std::to_string(g.p.hp) + " hearts left");
	lastHp = g.p.hp;
	if (g.mode != lastMode && g.mode == Mode::End) note(g.won ? "won" : "died: " + g.cause);
	lastMode = g.mode;
	if (clock - reported < ReportEvery) return;
	std::ostringstream o;
	o.precision(3);
	o << "frame " << average() << " ms, worst " << worst() << " ms, " << frames / (clock - reported) << " fps, longest gap " << gap * 1000 << " ms, " << slow << " slow, " << g.foes.size() << " enemies";
	note(o.str());
	reported = clock; frames = slow = 0; gap = 0;
}

void Dev::tick(Game& g, double dt, const Input& in, bool toggle)
{
	const auto start = std::chrono::steady_clock::now();
	if (toggle) { open = !open; answer.clear(); }
	else if (open)
	{
		if (in.up || in.down) row = around(row + in.down - in.up, RowCount);
		if (in.left || in.right) change(in.right - in.left);
		if (in.back || in.pause) open = false;
		else if (in.accept)
		{
			if (row == Meter) meter = !meter;
			else if (command(g, rowCommand(row)) && row <= PlaceFoe) open = false;
		}
	}
	g.cheat = immortal;
	if (immortal) g.p.inv = std::max(g.p.inv, .5);
	// Mens panelet er åpent, står spillet stille, men tegnes fortsatt. Knappetrykk til panelet når aldri spillet.
	if (open || wasOpen) g.tick(0, Input()); else g.tick(dt, in);
	wasOpen = open;
	watch(g, dt, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
	draw(g);
}
}
