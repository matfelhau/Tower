// Prøver for The Horde: rommet låses, tre bølger kommer, dørene åpnes alltid igjen, og kisten er bedre jo raskere man er.
#include "TowerCore.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace tower;

static int failed = 0;
static void expect(bool ok, const std::string& what) { std::printf("%s %s\n", ok ? "ok   " : "FEIL ", what.c_str()); failed += !ok; }

static FloorSpec spec(Theme t, u32 seed) { FloorSpec s; s.theme = t; s.goal = Goal::Sjeler; s.seed = seed; s.depth = 2; s.grade = 1; s.horde = true; return s; }

static void begin(Game& g, const FloorSpec& s, Cls c = Cls::Warrior)
{
	Run r; r.cls = c; r.dev = true; r.plan = {s};
	g.save = Save(); g.begin(r); g.useBot = false; g.p.inv = 1e9;
}
/** Setter helten midt i rommet. */
static void walkIn(Game& g)
{
	const Room& m = g.F.rooms[static_cast<size_t>(g.F.horde)];
	double best = 1e9;
	for (const Cell& c : g.F.cells) if (c.isFree() && c.room == m.id) if (const double d = hyp(c.i - m.cx, c.j - m.cz); d < best && g.stand(c.i, c.j)) { best = d; g.p.x = c.i; g.p.z = c.j; }
	g.step(1 / 60.);
}
static int alive(const Game& g) { int n = 0; for (const Actor& f : g.foes) n += f.horde && f.alive(); return n; }
static bool shut(Game& g) { bool all = !g.F.gates.empty(); for (const Bars& b : g.F.gates) for (const int n : b.tiles) all &= g.F.cells[static_cast<size_t>(n)].solid; return all; }
static bool wide(Game& g) { for (const Bars& b : g.F.gates) for (const int n : b.tiles) if (g.F.cells[static_cast<size_t>(n)].solid) return false; return true; }
/** Dreper alt som har reist seg, og svarer med tiden det tok til rommet var ryddet. */
static double clear(Game& g, double wait)
{
	double s = 0, since = 0;
	for (; s < 400 && !wide(g); s += 1 / 60., since += 1 / 60.)
	{
		if (since > wait) for (size_t i = 0; i < g.foes.size(); i++) if (g.foes[i].horde && g.foes[i].alive() && g.foes[i].st != St::Rise) { g.kill(g.foes[i], &g.p); since = 0; break; }
		g.spree.kills = 0; g.step(1 / 60.); // uten ilden fra Killing Spree
	}
	return s;
}

static void floors()
{
	int with = 0, all = 0, bad = 0, chest = 0, full = 0;
	for (const Theme t : {Theme::Krypt, Theme::Druknet, Theme::Kapell, Theme::Galleri})
		for (u32 seed = 1; seed <= 100; seed++)
		{
			const Floor F = buildFloor(spec(t, seed)); all++;
			if (F.horde < 0) continue;
			with++;
			const Room& m = F.rooms[static_cast<size_t>(F.horde)];
			for (const FoeSpawn& f : F.foes) bad += F.cells[static_cast<size_t>(f.cell)].room == m.id;
			bad += m.job != JobFight || F.gates.size() != m.links.size();
			int blocks = 0; for (const Cell& c : F.cells) blocks += c.used && c.solid && c.room == m.id; full += blocks > 8;
			// Med portene stengt er rommet helt lukket
			std::vector<Cell> c = F.cells;
			for (const Bars& b : F.gates) for (const int n : b.tiles) { bad += !c[static_cast<size_t>(n)].used; c[static_cast<size_t>(n)].solid = true; }
			int in = -1; for (size_t n = 0; n < c.size(); n++) if (c[n].isFree() && c[n].room == m.id) in = static_cast<int>(n);
			const std::vector<int> d = flood(c, in);
			for (size_t n = 0; n < c.size(); n++) bad += d[n] >= 0 && c[n].room != m.id;
			chest += std::any_of(F.walls.begin(), F.walls.end(), [&](const Wall& w) { return F.prize.kind == 3 ? w.fz && w.i == rnd(F.prize.x) && w.j == rnd(F.prize.z + .2) - 1 : w.fx && w.j == rnd(F.prize.z) && w.i == rnd(F.prize.x + .2) - 1; });
		}
	expect(with > all * 8 / 10, "nesten alle etasjer som skal ha rommet, får det (" + std::to_string(with) + " av " + std::to_string(all) + ")");
	expect(!bad, "rommet er tomt til å begynne med, og portene stenger det helt");
	expect(!full, "det er god plass på gulvet (" + std::to_string(full) + ")");
	expect(chest == with, "kisten har en plass inntil veggen");
	int runs = 0, two = 0, first = 0;
	for (u32 seed = 1; seed <= 300; seed++) for (const int door : {0, 1, 2})
	{
		int n = 0; const auto plan = planDoor(doorDefs()[static_cast<size_t>(door)], seed);
		for (size_t i = 0; i < plan.size(); i++) if (plan[i].horde) { n++; first += !i || !door || plan[i].theme == Theme::Celler || plan[i].goal == Goal::Boss; }
		runs += n > 0; two += n > 1;
	}
	expect(!two && !first && runs > 330 && runs < 470, "rommet kommer i to av tre runder, aldri i den første etasjen, hos sjefen eller bak den første døren (" + std::to_string(runs) + " av 600)");
}

static void waves(Game& g)
{
	auto heard = [&](Sfx s) { return g.audio.since[static_cast<size_t>(s)] < 50; };
	begin(g, spec(Theme::Krypt, 5)); expect(g.F.horde >= 0 && wide(g), "portene står åpne når man kommer");
	for (int i = 0; i < 120; i++) g.step(1 / 60.);
	expect(!alive(g) && wide(g), "ingenting skjer før man går inn");
	g.audio.since.fill(99); g.audio.voices.clear(); walkIn(g);
	expect(shut(g) && heard(Sfx::Seal) && heard(Sfx::Wave), "portene smeller igjen når man er inne");
	const int got = g.got, souls = g.run.souls; int most = 0, big = 0, high = 0, outside = 0; std::vector<char> seen(4, 0);
	double s = 0;
	for (; s < 200 && !wide(g); s += 1 / 60.)
	{
		seen[static_cast<size_t>(g.horde.wave)] = 1; most = std::max(most, alive(g));
		for (size_t i = 0; i < g.foes.size(); i++) if (g.foes[i].horde && g.foes[i].alive())
		{
			Actor& f = g.foes[i]; high = std::max(high, f.max); big += f.elite;
			const Cell* c = g.cellAt(f.x, f.z); outside += !c || c->room != g.F.horde;
			if (f.st != St::Rise && static_cast<int>(s * 60) % 12 == 0) { g.hitFoe(f, g.p, 1, 1, 0, 1); break; }
		}
		g.audio.voices.clear(); g.step(1 / 60.);
	}
	expect(seen[1] && seen[2] && seen[3] && g.horde.slain == 60, "tre bølger med mange fiender (" + std::to_string(g.horde.slain) + ")");
	expect(high <= 2 && !big, "de dør på ett eller to slag");
	expect(!outside, "ingen av dem kommer utenfor rommet");
	expect(most >= 10 && most <= 28, "mange på en gang, men ikke for mange (" + std::to_string(most) + ")");
	expect(wide(g) && heard(Sfx::Cleared) && g.cardT > 0, "portene åpnes når rommet er ryddet");
	expect(g.got == got, "de teller ikke mot målet for etasjen");
	expect(g.run.souls - souls <= 16, "de gir ikke mange sjeler hver for seg (" + std::to_string(g.run.souls - souls) + ")");
	for (int i = 0; i < 300; i++) g.step(1 / 60.);
	expect(wide(g) && !alive(g), "det skjer bare én gang");
}

static void chests(Game& g)
{
	int before = 1 << 20; std::string all;
	for (const double wait : {.05, .65, 1.3})
	{
		begin(g, spec(Theme::Krypt, 5)); walkIn(g); const double s = clear(g, wait);
		int loot = 0; for (const Pot& q : g.pots) loot = std::max(loot, q.loot);
		expect(loot > 1 && loot < before, "kisten er dårligere etter " + std::to_string(static_cast<int>(s)) + " sekunder (" + std::to_string(loot) + " sjeler)"); before = loot;
		const size_t had = g.souls.size(); for (Pot& q : g.pots) if (q.loot == loot) { g.smash(q, 0, 1); break; }
		expect(static_cast<int>(g.souls.size() - had) == loot, "alt i kisten faller ut");
	}
}

/** Dørene skal alltid åpnes igjen, også når noe går galt. */
static void always(Game& g)
{
	int stuck = 0, tries = 0;
	for (const Theme t : {Theme::Krypt, Theme::Druknet, Theme::Kapell, Theme::Galleri}) for (u32 seed = 1; seed <= 12; seed++)
	{
		begin(g, spec(t, seed)); if (g.F.horde < 0) continue;
		walkIn(g); tries++; stuck += !shut(g);
		clear(g, .02); stuck += !wide(g);
	}
	expect(tries > 35 && !stuck, "portene åpnes i alle rom som er prøvd (" + std::to_string(tries) + ")");
	begin(g, spec(Theme::Krypt, 5)); walkIn(g);
	double s = 0; for (; s < 400 && !wide(g); s += 1 / 60.) { for (Actor& f : g.foes) if (f.horde) f.st = St::Rise, f.t = 9; g.step(1 / 60.); }
	expect(wide(g) && s < 240, "portene åpnes til slutt selv om ingen fiender kan drepes");
	// Faller helten der inne, er alt som nytt i neste runde
	begin(g, spec(Theme::Krypt, 5)); walkIn(g); g.enterHub(); expect(!alive(g) && !g.horde.wave, "The Hearth er som før etterpå");
	begin(g, spec(Theme::Krypt, 5)); expect(wide(g) && !g.horde.wave, "rommet er klart igjen i neste runde");
	// En fiende utenfra kan ikke stå fast i porten
	const Bars& b = g.F.gates[0]; g.foes.clear(); g.spawn(Foe::Skjelett, b.x, b.z); walkIn(g); for (int i = 0; i < 30; i++) g.step(1 / 60.);
	const Actor& f = g.foes[0]; expect(shut(g) && g.stand(f.x, f.z, .2), "en fiende i porten blir skjøvet unna");
}

/** Hvor mange som slår samtidig, og hva det koster å stå midt i flokken. */
static void fair(Game& g)
{
	begin(g, spec(Theme::Krypt, 5)); walkIn(g); int most = 0;
	for (int i = 0; i < 60 * 20; i++) { int n = 0; for (const Actor& f : g.foes) n += f.horde && f.st == St::Wind; most = std::max(most, n); g.step(1 / 60.); }
	expect(most > 0 && most <= 3, "høyst tre slår samtidig (" + std::to_string(most) + ")");
}

static void speed(Game& g)
{
	g.resize(1920, 1080); begin(g, spec(Theme::Krypt, 5)); for (int i = 0; i < 30; i++) g.tick(1 / 60., Input());
	const auto run = [&] { double ms = 0; for (int i = 0; i < 90; i++) { const auto a = std::chrono::steady_clock::now(); g.tick(1 / 60., Input()); ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count(); } return ms / 90; };
	walkIn(g); g.run.loop = 2; g.horde.wave = 3; for (int i = 0; i < 300; i++) g.tick(1 / 60., Input());
	const int n = alive(g); const double ms = run();
#ifdef __SANITIZE_ADDRESS__ // minnesjekken gjør alt flere ganger tregere, så tiden sier noe bare i den vanlige kjøringen
	const double limit = 1e9;
#else
	const double limit = 12;
#endif
	expect(n == 28 && ms < limit, "bildet tar " + std::to_string(ms) + " ms med " + std::to_string(n) + " fiender");
}

/** Alle Echoes på høyt nivå i det samme rommet: de dreper mange samtidig og setter i gang hverandre. Kjøres også med minnesjekk. */
static void echoes(Game& g)
{
	for (int c = 0; c < 3; c++)
	{
		begin(g, spec(Theme::Krypt, 5), static_cast<Cls>(c)); g.run.echo.fill(9); g.useBot = true; walkIn(g); double s = 0;
		for (; s < 90 && !wide(g); s += 1 / 60.)
		{
			const Actor* near_ = nullptr; double nd = 1e9;
			for (const Actor& f : g.foes) if (const double d = hyp(f.x - g.p.x, f.z - g.p.z); f.horde && f.alive() && d < nd) { nd = d; near_ = &f; }
			g.botX = g.botZ = 0;
			if (near_) { g.p.dir = std::atan2(near_->x - g.p.x, near_->z - g.p.z); g.attack(); if (nd > 1.5) { g.botX = (near_->x - g.p.x) / nd; g.botZ = (near_->z - g.p.z) / nd; } if (rnd(s * 60) % 45 == 0) g.dash(); }
			g.step(1 / 60.); if (rnd(s * 60) % 30 == 0) g.draw(1 / 60.);
		}
		expect(wide(g) && g.horde.wave == Horde::Done && g.horde.slain == 60 && !alive(g), std::string(classDef(static_cast<Cls>(c)).name) + " med alle Echoes rydder rommet, og hver fiende telles én gang (" + std::to_string(g.horde.slain) + " på " + std::to_string(static_cast<int>(s)) + " sekunder)");
	}
	int up = 0; for (u32 seed = 1; seed <= 30; seed++) for (const DoorDef& d : doorDefs()) if (d.endless) for (const FloorSpec& q : planDoor(d, seed)) up += q.horde;
	expect(!up, "The Horde kommer ikke i The Endless Stair ennå");
}

int main()
{
	std::ifstream f("unreal/Content/Tower/tower.bin", std::ios::binary);
	const std::vector<u8> d{std::istreambuf_iterator<char>(f), {}};
	std::ifstream sf("unreal/Content/Tower/sound.bin", std::ios::binary);
	const std::vector<u8> snd{std::istreambuf_iterator<char>(sf), {}};
	Game g; g.audio.load(snd.data(), snd.size());
	if (!g.init(d.data(), d.size(), 3) || snd.size() < 1000) { std::puts("tower.bin eller sound.bin er ikke hentet"); return 1; }
	g.resize(960, 540);
	floors(); waves(g); chests(g); always(g); echoes(g); fair(g); speed(g);
	return failed;
}
