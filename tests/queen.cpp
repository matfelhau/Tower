// The Drowned Queen: vannet stiger i tre trinn, steinene er tørre, kulde fryser det, og alt hun gjør varsles.
#include "TowerCore.h"
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace tower;

static int failed = 0;
static void expect(bool ok, const std::string& what) { std::printf("%s %s\n", ok ? "ok   " : "FEIL ", what.c_str()); failed += !ok; }
constexpr double Step = 1 / 120.;

static std::vector<FloorSpec> plan()
{
	for (u32 seed = 1; seed < 100; seed++) if (const auto l = planDoor(doorDefs()[1], seed); l.back().boss == Foe::Dronning) return l;
	return {};
}
/** Går inn i salen, hopper over entréen og venter til kampen er i gang. */
static void enter(Game& g, Cls c = Cls::Warrior)
{
	Run r; r.cls = c; r.dev = true; r.door = 1; r.plan = plan(); r.i = static_cast<int>(r.plan.size()) - 1;
	g.save = Save(); g.begin(r); g.useBot = true; g.botX = g.botZ = 0; g.p.inv = 1e9;
	for (int i = 0; i < 60 * 8 && !g.court.on; i++) { const Actor* b = g.boss(); if (!g.arriving() && hyp(b->x - g.p.x, b->z - g.p.z) > 7) { g.p.x += (b->x - g.p.x) * .01; g.p.z += (b->z - g.p.z) * .01; } g.tick(1 / 60., Input()); }
	g.fade = 0; g.cardT = 0;
}
static void step(Game& g, double s) { for (double k = 0; k < s; k += Step) { g.stop = 0; g.step(Step); } }
/** Kjører til hun gjør noe bestemt. Helten står stille der den er. */
static bool until(Game& g, Court::Act a, double most = 40) { for (double s = 0; s < most; s += Step) { if (g.court.act == a) return true; g.stop = 0; g.step(Step); } return false; }
/** Setter helten i vannet et stykke fra henne, der det er langt nok til at hun svømmer. */
static void away(Game& g, double d)
{
	const Actor& b = *g.boss(); double best = 1e9;
	for (const Cell& c : g.F.cells) if (const double e = std::fabs(hyp(c.i - b.x, c.j - b.z) - d); c.isFree() && c.h < 0 && e < best && !g.iced(c.i, c.j)) { best = e; g.p.x = c.i; g.p.z = c.j; }
	g.p.y = g.groundH(g.p.x, g.p.z);
}
static const Cell* stone(Game& g) { for (const Cell& c : g.F.cells) if (c.isFree() && c.h == 0 && c.i != g.F.rooms[0].cx) return &c; return nullptr; }

static void where()
{
	int with = 0, bad = 0;
	for (u32 seed = 1; seed <= 400; seed++) for (const int door : {0, 1, 2})
	{
		const auto l = planDoor(doorDefs()[static_cast<size_t>(door)], seed);
		for (size_t i = 0; i + 1 < l.size(); i++) bad += l[i].boss == Foe::Dronning || l[i].theme == Theme::Hoffet;
		const bool here = l.back().boss == Foe::Dronning; with += here; bad += here && !door;
		bad += here != (l.back().theme == Theme::Hoffet) || (here && l.back().goal != Goal::Boss);
	}
	expect(!bad && with > 210 && with < 330, "hun venter øverst i en tredel av rundene bak dør 2 og 3, og aldri bak den første (" + std::to_string(with) + " av 800)");
	const Floor F = buildFloor(plan().back());
	int dry = 0, wet = 0; for (const Cell& c : F.cells) if (c.isFree()) (c.h < 0 ? wet : dry)++;
	expect(F.foes.size() == 1 && dry > 20 && wet > 200, "salen har bare henne, tørre steiner og vann (" + std::to_string(dry) + " og " + std::to_string(wet) + " ruter)");
}

static void rises(Game& g)
{
	enter(g); step(g, .5); Actor& b = *g.boss();
	expect(g.court.on && g.court.level == 1 && std::fabs(g.water + .54) < .02, "vannet står til anklene når kampen begynner");
	std::vector<double> levels{g.water};
	for (const double left : {.6, .3})
	{
		g.boss()->hp = static_cast<int>(b.max * left);
		expect(until(g, Court::Call), "hun løfter vannet når hun har mistet en tredel til");
		const double was = g.water; step(g, .3); const bool slow = g.water - was < .1; step(g, 1.6);
		levels.push_back(g.water); expect(slow, "det stiger sakte nok til at man rekker opp på en stein");
	}
	expect(levels[1] > levels[0] + .2 && levels[2] > levels[1] + .2 && levels[2] < -.02, "tre trinn, og aldri over steinene");
	const Cell* s = stone(g); away(g, 5); step(g, .1);
	const bool wet = g.p.wet; const double deep = g.wading(g.p); g.p.x = s->i; g.p.z = s->j; step(g, .6);
	expect(wet && !g.p.wet && deep < .7, "dypt vann sinker farten, og steinene er tørre");
	double low = 9; for (int i = 0; i < 240 * 20; i++) { g.p.inv = 9; g.boss()->hp = 9; g.stop = 0; g.step(Step); low = std::min(low, g.water); }
	expect(low < -.2, "det høyeste vannet synker igjen av seg selv");
	enter(g); step(g, .5); const double easy = g.wading(g.p);
	expect(easy > .9, "vann til anklene merkes nesten ikke");
	for (Actor& f : g.foes) f.hp = 1;
	g.kill(*g.boss(), &g.p); step(g, 1); expect(g.water < -.6, "vannet renner ut når hun er slått");
	for (int i = 0; i < 1200 && g.mode == Mode::Play; i++) g.tick(1 / 60., Input());
	expect(g.mode == Mode::End && g.won && g.run.kills["queen"] == 1, "seieren teller, og føres på henne");
}

/** Hun dukker, skyggen glir til der hun kommer opp, og en ring viser stedet før det gjør vondt. */
static void dives(Game& g)
{
	enter(g); away(g, 6); g.boss()->hp = g.boss()->max;
	expect(until(g, Court::Swim), "hun svømmer når helten er langt unna");
	Actor* b = g.boss(); const int hp = b->hp;
	g.hitFoe(*b, g.p, 5, 1, 0, 1); expect(b->hp == hp && b->under, "hun kan ikke treffes under vannet");
	const auto lum = [](u32 c) { return static_cast<double>((c & 255) + (c >> 8 & 255) + (c >> 16 & 255)); };
	const auto spot = [&](double r) { double n = 0; for (int i = 0; i < 60; i++) { int X, Y; const double a = i * .7, q = r * std::sqrt((i + .5) / 60); g.R.project(b->x + std::sin(a) * q, g.water, b->z + std::cos(a) * q, X, Y); if (X >= 0 && Y >= 0 && X < g.R.VW && Y < g.R.VH) n += lum(g.R.FB[static_cast<size_t>(Y * g.R.VW + X)]); } return n; };
	step(g, .3); g.draw(0); const double shade = spot(.6); b->under = false; g.court.act = Court::Walk; const double y = b->y; b->y = -50; g.draw(0); const double plain = spot(.6);
	b->under = true; b->y = y; g.court.act = Court::Swim;
	expect(shade < plain * .8, "skyggen synes under vannet (" + std::to_string(shade / plain) + " ganger så lyst)");
	expect(until(g, Court::Warn, 3), "hun stopper der hun skal opp"); const double x = b->x, z = b->z;
	double warn = 0; g.p.x = x; g.p.z = z; g.p.inv = 0; const int life = g.p.hp;
	while (g.court.act == Court::Warn && warn < 3) { g.stop = 0; g.step(Step); warn += Step; }
	expect(warn > .5 && b->x == x && b->z == z && !b->under, "ringen varsler i god tid, og hun kommer opp akkurat der (" + std::to_string(warn) + " s)");
	expect(g.p.hp == life - 1, "den som blir stående i ringen, blir truffet");
	// Når vannet har steget, går det en bølge utover. Den stopper ved steinene og isen
	const char* Where[] = {"i vannet", "på en stein", "på isen"};
	for (int k = 0; k < 3; k++)
	{
		enter(g); g.court.level = 2; g.court.called = 1; step(g, 2); away(g, 6); until(g, Court::Warn); Actor& q = *g.boss(); const Cell* s = stone(g);
		if (k == 1) { g.p.x = s->i; g.p.z = s->j; q.x = s->i + 3; q.z = s->j; } else { q.x = g.F.rooms[0].cx; q.z = g.F.rooms[0].cz - 3; g.p.x = q.x; g.p.z = q.z - 3; }
		if (k == 2) g.freeze(g.p.x, g.p.z, 1, 6);
		until(g, Court::Up, 2); g.p.inv = 0; const int was = g.p.hp; const size_t n = g.court.waves.size();
		for (int i = 0; i < 100; i++) { g.stop = 0; q.x = g.F.rooms[0].cx; q.z = g.F.rooms[0].cz + 7; g.step(Step); }
		expect(n == 1 && (g.p.hp < was) == !k, std::string("bølgen ") + (k ? "når deg ikke " : "treffer ") + Where[k]);
	}
	// På en stein er man trygg for alt nedenfra
	enter(g); away(g, 6); until(g, Court::Warn); const Cell* s = stone(g); g.p.x = s->i; g.p.z = s->j; g.p.y = 0; g.boss()->x = s->i + 1; g.boss()->z = s->j; g.p.inv = 0; const int full = g.p.hp;
	for (int i = 0; i < 120 && g.court.act != Court::Up; i++) { g.stop = 0; g.step(Step); }
	expect(g.p.hp == full, "på en stein når hun deg ikke nedenfra");
}

/** Ankeret løftes, slår rett fram, og sitter fast etterpå. */
static void anchor(Game& g)
{
	for (const bool aside : {false, true})
	{
		enter(g); away(g, 1.8); expect(until(g, Court::Anchor), "hun løfter ankeret når helten er nær");
		Actor& b = *g.boss(); g.p.inv = 0; const int hp = g.p.hp; double t = 0;
		for (; g.court.act == Court::Anchor && t < 3; t += Step)
		{
			if (t > .5 * b.wl) { const double k = aside ? 1.5 : 0, a = aside ? 0 : 1.6; g.p.x = b.x + std::cos(b.dir) * k + std::sin(b.dir) * a; g.p.z = b.z - std::sin(b.dir) * k + std::cos(b.dir) * a; }
			g.stop = 0; g.step(Step);
		}
		expect(t > .6 && (g.p.hp < hp) != aside, aside ? "går man til siden, bommer hun" : "står man foran, treffer det");
		const double x = b.x, z = b.z; double stuck = 0; for (; g.court.act == Court::Stuck && stuck < 3; stuck += Step) { g.stop = 0; g.step(Step); }
		if (aside) expect(stuck > .9 && hyp(b.x - x, b.z - z) < .01, "ankeret sitter fast så lenge at nærkamp rekker å slå (" + std::to_string(stuck) + " s)");
	}
}

/** De druknede kommer opp der ringene viste seg, og det blir aldri mange av dem. */
static void drowned(Game& g)
{
	enter(g); g.court.calling = 0; expect(until(g, Court::Call), "hun kaller de druknede"); double lit = -1, up = -1, t = 0; std::vector<Ripple> l; bool same = true;
	for (; t < 5 && up < 0; t += Step)
	{
		g.stop = 0; g.step(Step); if (lit < 0 && !g.court.rings.empty()) { lit = t; l = g.court.rings; }
		for (const Actor& f : g.foes) if (f.type == Foe::Druknet && up < 0) { up = t; same &= std::any_of(l.begin(), l.end(), [&](const Ripple& r) { return hyp(r.x - f.x, r.z - f.z) < .5; }); }
	}
	expect(lit >= 0 && up - lit > .7 && same, "ringene viser hvor, " + std::to_string(up - lit) + " s før de kommer opp");
	size_t most = 0; for (int i = 0; i < 12; i++) { g.court.calling = 0; until(g, Court::Call); step(g, 3); most = std::max<size_t>(most, static_cast<size_t>(std::count_if(g.foes.begin(), g.foes.end(), [](const Actor& f) { return f.type == Foe::Druknet && f.alive(); }))); }
	expect(most > 1 && most <= 4, "aldri mer enn fire samtidig (" + std::to_string(most) + ")");
}

/** Winter Grave: isen bærer helten, og hun kan ikke dukke i den. */
static void ice(Game& g)
{
	enter(g, Cls::Wizard); g.court.level = 3; step(g, 3); away(g, 6); step(g, .2);
	const bool wet = g.p.wet; g.freeze(g.p.x, g.p.z, 3.2, 6); step(g, .5);
	expect(wet && !g.p.wet && g.iced(g.p.x, g.p.z), "isen bærer helten, som ikke lenger er i vannet");
	Actor& b = *g.boss(); until(g, Court::Walk); b.x = g.p.x + 1; b.z = g.p.z; bool sank = false; g.court.ice.back().t = 9;
	for (double s = 0; s < 5; s += Step) { g.p.x = b.x; g.p.z = b.z; for (const Cell& c : g.F.cells) if (c.isFree() && std::fabs(hyp(c.i - b.x, c.j - b.z) - 5) < .5) { g.p.x = c.i; g.p.z = c.j; break; } g.stop = 0; const bool on = g.iced(b.x, b.z); g.step(Step); sank |= on && g.court.act == Court::Sink; }
	expect(!sank, "hun kan ikke synke der det er is");
	step(g, 10); expect(g.court.ice.empty(), "isen smelter igjen");
	enter(g, Cls::Wizard); away(g, 6); expect(until(g, Court::Swim), "hun svømmer igjen"); g.freeze(g.boss()->x, g.boss()->z, 3.2, 6); step(g, .05);
	expect(!g.boss()->under && g.court.act == Court::Stuck, "fryser vannet over henne, må hun opp og blir liggende");
	enter(g, Cls::Wizard); away(g, 5); step(g, .2); g.save.tree(Cls::Wizard).add(Cls::Wizard, talentIndex(Cls::Wizard, "frostnova")); g.cast(g.p, 0); step(g, .4);
	expect(!g.court.ice.empty() && !g.p.wet, "Winter Grave lager isen");
	const Audio& a = g.audio; g.tick(1 / 60., Input()); expect(a.want == Audio::Drowned, "hun har sin egen musikk");
}

int main()
{
	std::ifstream f("unreal/Content/Tower/tower.bin", std::ios::binary), s("unreal/Content/Tower/sound.bin", std::ios::binary);
	const std::vector<u8> d{std::istreambuf_iterator<char>(f), {}}, e{std::istreambuf_iterator<char>(s), {}};
	Game g; if (!g.init(d.data(), d.size(), 3) || !g.audio.load(e.data(), e.size())) return 1;
	g.resize(1920, 1080);
	where(); rises(g); dives(g); anchor(g); drowned(g); ice(g);
	std::printf(failed ? "%d feil\n" : "The Drowned Queen: alt er i orden\n", failed);
	return failed > 0;
}
