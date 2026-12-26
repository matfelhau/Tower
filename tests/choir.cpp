// The Choirmaster: angrepene følger musikken, sangerne kan stilnes, og alt varsles med lys eller kroppen.
#include "TowerCore.h"
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace tower;

static int failed = 0;
static void expect(bool ok, const std::string& what) { std::printf("%s %s\n", ok ? "ok   " : "FEIL ", what.c_str()); failed += !ok; }
constexpr double Step = 1 / 120., Late = 1.5 / 120;

static std::vector<FloorSpec> plan()
{
	for (u32 seed = 1; seed < 100; seed++) if (const auto l = planDoor(doorDefs()[1], seed); l.back().boss == Foe::Kormester) return l;
	return {};
}
/** Går inn i salen, hopper over entréen og venter til sangen er i gang. */
static void enter(Game& g, Cls c = Cls::Warrior)
{
	Run r; r.cls = c; r.dev = true; r.door = 1; r.plan = plan(); r.i = static_cast<int>(r.plan.size()) - 1;
	g.save = Save(); g.begin(r); g.useBot = true; g.botX = g.botZ = 0; g.p.inv = 1e9;
	for (int i = 0; i < 60 * 8 && !g.song.on; i++) { Actor* b = g.boss(); if (!g.arriving() && hyp(b->x - g.p.x, b->z - g.p.z) > 7) { g.p.x += (b->x - g.p.x) * .01; g.p.z += (b->z - g.p.z) * .01; } g.tick(1 / 60., Input()); }
}
static void hush(Game& g, int part) { if (Actor* f = g.singer(part)) g.kill(*f, &g.p); }
/** Om tiden er på et av slagene til stemmen. */
static bool on(int voice, double time) { const double d = Choir::next(voice, time - Late); return d < 2 * Late; }

static void where()
{
	int with = 0, bad = 0;
	for (u32 seed = 1; seed <= 400; seed++)
	{
		for (const int door : {1, 2})
		{
			const auto l = planDoor(doorDefs()[static_cast<size_t>(door)], seed);
			for (size_t i = 0; i + 1 < l.size(); i++) bad += l[i].boss == Foe::Kormester || l[i].theme == Theme::Koret;
			const bool choir = l.back().boss == Foe::Kormester; with += choir;
			bad += choir != (l.back().theme == Theme::Koret) || l.back().goal != Goal::Boss;
		}
		bad += planDoor(doorDefs()[0], seed).back().boss != Foe::Vokter;
	}
	expect(!bad && with > 320 && with < 480, "han venter øverst i halvparten av rundene bak dør 2 og 3, og aldri bak den første (" + std::to_string(with) + " av 800)");
	const Floor F = buildFloor(plan().back());
	int singers = 0; for (const FoeSpawn& f : F.foes) singers += f.type == Foe::Sanger;
	expect(singers == 3 && F.foes.size() == 4 && F.lights.size() == 4, "tre sangere, dirigenten og fire lys i salen");
}

/** Hvert angrep starter på et slag stemmen har, og er varslet lenge nok før. */
static void beat(Game& g)
{
	enter(g);
	expect(g.song.on && g.boss() && g.singer(0) && g.singer(1) && g.singer(2), "sangen begynner når entréen er over, med alle tre stemmene");
	for (int half = 0; half < 2; half++)
	{
		if (half) { for (int i = 0; i < 3; i++) hush(g, i); for (int i = 0; i < 9000 && !g.solo(); i++) g.step(Step); expect(g.solo(), "han synger alene når alle tre er borte"); }
		int rings = 0, notes = 0, roses = 0, blows = 0, off = 0; double early = 9, body = 9, wound = -1; bool up = false;
		const Room& m = g.F.rooms[0];
		for (double s = 0; s < Choir::Round * Choir::Beat + .1; s += Step)
		{
			// Helten løper i ring, så angrepene ikke alltid er på samme sted
			g.p.x = m.cx + 4 * std::sin(s); g.p.z = m.cz + 4 * std::cos(s);
			const size_t r = g.rings.size(), n = g.shots.size(); const std::vector<Rose> had = g.song.roses; const bool was = g.boss()->st == St::Wind; g.stop = 0;
			g.step(Step);
			const double t = g.song.time; const int solo = half ? Choir::Alone : -1; const bool wind = g.boss()->st == St::Wind;
			if (g.rings.size() > r) { rings++; off += !on(half ? solo : Choir::Red, t); }
			if (g.shots.size() > n) { notes++; off += !on(half ? solo : Choir::Green, t); }
			for (const Rose& q : had) if (q.at <= t) { roses++; off += !on(half ? solo : Choir::Gold, t); early = std::min(early, q.at - q.lit); }
			if (wind && !was) wound = t;
			if (!wind && was) { blows++; off += !on(half ? solo : Choir::Master, t); body = std::min(body, t - wound); }
			up |= wind;
		}
		const std::string who = half ? "alene: " : "med koret: ";
		expect(rings >= 3 && notes >= 6 && roses >= 6 && blows >= 3 && !off, who + "alle angrepene kommer, og hvert av dem på et slag (" + std::to_string(rings) + " bølger, " + std::to_string(notes) + " noter, " + std::to_string(roses) + " vinduer, " + std::to_string(blows) + " slag, " + std::to_string(off) + " i utakt)");
		expect(early > (half ? 1.1 : 1.7) && body > .85, who + "vinduene og kroppen varsler i god tid (" + std::to_string(early) + " og " + std::to_string(body) + " s)");
	}
}

/** Faller en sanger, stopper angrepet hennes med en gang, og stemmen hennes er borte fra musikken. */
static void silence(Game& g)
{
	const char* Name[] = {"gull", "rød", "grønn"};
	for (int part = 0; part < 3; part++)
	{
		enter(g);
		const auto mine = [&] { int n = 0; for (const Rose& q : g.song.roses) n += q.part == part; for (const Ring& q : g.rings) n += q.part == part && !q.gone; if (part == 2) for (const Shot& s : g.shots) n += s.kind == 6 && !s.gone; return n; };
		for (int i = 0; i < 6000 && !mine(); i++) g.step(Step);
		const bool had = mine() > 0, sang = g.audio.singing >> part & 1u;
		hush(g, part); g.stop = 0;
		const bool cut = !mine(); int after = 0; unsigned mask = 0;
		for (int i = 0; i < 60 / Step / 2; i++) { g.stop = 0; g.step(Step); after += mine(); mask |= g.audio.singing; }
		expect(had && sang && cut && !after && !(mask >> part & 1u), std::string("når den ") + Name[part] + "e sangeren faller, er angrepet og stemmen borte");
	}
	enter(g); Actor* f = g.singer(Choir::Red); int waves = 0;
	for (double s = 0; s < 20; s += Step) { f->stun = 1; g.stop = 0; const size_t r = g.rings.size(); g.step(Step); waves += g.rings.size() > r; }
	expect(!waves, "en sanger som er frosset, mister tonen");
}

/** Musikken stopper ikke når et slag stanser bildet, og bildefarten har ingenting å si. */
static void clock(Game& g)
{
	enter(g); const double a = g.song.time;
	for (int i = 0; i < 240; i++) { if (i % 40 == 0) g.stop = .08; g.step(Step); }
	expect(std::fabs(g.song.time - a - 2) < .02, "sangen går videre når et hardt slag stanser bildet");
	std::vector<double> hits[2];
	for (int k = 0; k < 2; k++)
	{
		enter(g); g.song.time = 0; g.song.done = -1e-6; const double dt = k ? .1 : 1 / 120.;
		for (double s = 0; s < 20; s += dt) { const size_t r = g.rings.size(); g.tick(dt, Input()); if (g.rings.size() > r) hits[k].push_back(g.rings.back().r); }
	}
	expect(hits[0].size() == hits[1].size() && hits[0].size() >= 3, "like mange bølger ved ti bilder i sekundet som ved 120");
	enter(g); g.pause(true); const double b = g.song.time; for (int i = 0; i < 60; i++) g.tick(1 / 60., Input());
	expect(g.song.time == b, "sangen venter når spillet står på pause"); g.pause(false);
}

/** Uten lys på gulvet ville man ikke sett angrepene. Alt som kan skade, skal synes i bildet. */
static void seen(Game& g)
{
	enter(g); g.fade = 0; g.cardT = 0;
	const auto bright = [&](double x, double z, double r) { double n = 0, k = 0; for (int i = 0; i < 40; i++) { int X, Y; const double a = i * .7, q = r * std::sqrt((i + .5) / 40); g.R.project(x + std::sin(a) * q, 0, z + std::cos(a) * q, X, Y); if (X < 0 || Y < 0 || X >= g.R.VW || Y >= g.R.VH) continue; const u32 c = g.R.FB[static_cast<size_t>(Y * g.R.VW + X)]; n += (c & 255) + (c >> 8 & 255) + (c >> 16 & 255); k++; } return k ? n / k : 0; };
	for (int i = 0; i < 6000 && g.song.roses.empty(); i++) g.step(Step);
	for (int i = 0; i < 80; i++) g.step(Step);
	const std::vector<Rose> l = g.song.roses; g.draw(0); double with = 0, without = 0;
	for (const Rose& q : l) with += bright(q.x, q.z, 1.2);
	g.song.roses.clear(); g.draw(0); for (const Rose& q : l) without += bright(q.x, q.z, 1.2);
	expect(!l.empty() && with > without * 1.4, "vinduene lyser tydelig før de slår ut (" + std::to_string(with / std::max(1., without)) + " ganger så lyst)");
	g.tick(1 / 60., Input()); const Audio& a = g.audio; expect(a.want == Audio::Chapel && a.place >= 0, "musikken følger tiden i kampen");
	g.kill(*g.boss(), &g.p); for (int i = 0; i < 1200 && g.mode == Mode::Play; i++) g.tick(1 / 60., Input());
	expect(g.mode == Mode::End && g.won && g.run.kills["choirmaster"] == 1, "seieren teller, og føres på ham i Bestiary");
}

/** Man kan bli truffet av hvert angrep, og komme unna hvert av dem. */
static void hurts(Game& g)
{
	enter(g); int hits = 0; const Room& m = g.F.rooms[0];
	for (int k = 0; k < 2; k++)
	{
		for (double s = 0; s < 30; s += Step)
		{
			g.p.inv = std::min(g.p.inv, 1.); g.p.hp = g.p.max = 6; g.stop = 0; g.over = 0; const Actor* b = g.boss(); g.p.x = k ? b->x + 1 : m.cx + 3; g.p.z = k ? b->z : m.cz + 4;
			const int hp = g.p.hp; g.step(Step); hits += hp - g.p.hp;
		}
	}
	expect(hits > 12, "den som står stille, blir truffet (" + std::to_string(hits) + " ganger på et minutt)");
}

int main()
{
	std::ifstream f("unreal/Content/Tower/tower.bin", std::ios::binary), s("unreal/Content/Tower/sound.bin", std::ios::binary);
	const std::vector<u8> d{std::istreambuf_iterator<char>(f), {}}, e{std::istreambuf_iterator<char>(s), {}};
	Game g; if (!g.init(d.data(), d.size(), 3) || !g.audio.load(e.data(), e.size())) return 1;
	g.resize(1920, 1080);
	where(); beat(g); silence(g); clock(g); seen(g); hurts(g);
	std::printf(failed ? "%d feil\n" : "The Choirmaster: alt er i orden\n", failed);
	return failed > 0;
}
