// Prøver for The Named Dead: navnene, hvor de dukker opp, de seks kreftene, hjelpen til vennene, og alle femten par sammen.
#include "Bot.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>
using namespace tower;

static int failed = 0;
static void expect(bool ok, const std::string& what) { std::printf("%s %s\n", ok ? "ok   " : "FEIL ", what.c_str()); failed += !ok; }
constexpr double Step = 1 / 60.;

/** En tom sal med helten i midten. */
static void hall(Game& g, Cls c = Cls::Warrior, int grade = 1)
{
	FloorSpec s; s.theme = Theme::Krypt; s.goal = Goal::Sjeler; s.grade = grade; s.depth = 1; s.seed = 7;
	Run r; r.cls = c; r.dev = true; r.plan = {s};
	g.save = Save(); g.begin(r); g.useBot = false; g.foes.clear(); g.pots.clear(); g.roster = Roster(); g.cardT = g.stop = 0; g.shots.clear();
	const Room* big = &g.F.rooms[0]; int most = 0;
	for (const Room& m : g.F.rooms) { int n = 0; for (const Cell& q : g.F.cells) n += q.isFree() && q.room == m.id; if (n > most) { most = n; big = &m; } }
	for (Cell& q : g.F.cells) if (q.room == big->id) q.solid = false;
	g.p.x = g.p.ox = big->cx; g.p.z = g.p.oz = big->cz; g.p.inv = 0; g.F.need = 1 << 20;
	g.F.theme(); g.field(); g.step(Step);
}
static int alive(const Game& g, Foe f) { return static_cast<int>(std::count_if(g.foes.begin(), g.foes.end(), [&](const Actor& e) { return e.type == f && e.named < 0 && e.alive(); })); }
static int which(Might a, Might b) { for (int i = 0; i < NamedCount; i++) { const NamedDef& d = namedDef(i); if ((d.first == a && d.second == b) || (d.first == b && d.second == a)) return i; } return -1; }
/** Nærmeste ledige sted i salen fra helten, så ingen havner i en vegg. */
static std::array<double, 2> beside(Game& g, double dx, double dz)
{
	std::array<double, 2> o{g.p.x, g.p.z}; double best = 1e9; const int room = g.cellAt(g.p.x, g.p.z)->room;
	for (const Cell& c : g.F.cells) if (c.isFree() && c.room == room && !g.barred(g.p.x, g.p.z, c.i, c.j)) if (const double d = hyp(c.i - g.p.x - dx, c.j - g.p.z - dz); d < best) { best = d; o = {static_cast<double>(c.i), static_cast<double>(c.j)}; }
	return o;
}
static int rouse(Game& g, int which, double dx, double dz) { const auto o = beside(g, dx, dz); return g.rouse(which, o[0], o[1]); }
static int put(Game& g, Foe f, double dx, double dz) { const auto o = beside(g, dx, dz); return g.spawn(f, o[0], o[1]); }
/** Vekker en fiende, og lar den ikke slå mens vi ser på noe annet. */
static Actor& wake(Game& g, int i) { Actor& f = g.foes[static_cast<size_t>(i)]; f.st = St::Chase; f.t = 1e9; return f; }

static void names(Game& g)
{
	std::set<std::string> all; std::set<std::pair<int, int>> pairs;
	for (int i = 0; i < NamedCount; i++) { const NamedDef& d = namedDef(i); all.insert(namedName(i)); pairs.insert(std::minmax(static_cast<int>(d.first), static_cast<int>(d.second))); expect(d.first != d.second, namedName(i)); }
	expect(all.size() == 15 && pairs.size() == 15, "femten navn, ett for hvert par av krefter");
	for (const auto& q : {std::array<int, 2>{1280, 720}, {1920, 1080}, {2560, 1440}, {1024, 768}, {800, 600}})
	{
		g.resize(q[0], q[1]); int over = 0; const int map = g.shownW() - (g.tight() ? 12 + 124 + 3 : 16 + 176 + 3);
		for (const std::string& s : all) over += g.shownW() / 2 + g.U.textWidth(s, g.titleSize(s)) / 2 >= map;
		expect(!over, "navnet går ikke over kartet i " + std::to_string(q[0]) + "x" + std::to_string(q[1]) + " (" + std::to_string(over) + ")");
	}
	expect(all.count("Orrin the Burning Wall") && all.count("Maeve the Frozen Hook") && all.count("Osric the Howling Mirror"), "navnene fra tegningene er med");
}

static void floors(Game& g)
{
	const auto count = [&](int grade, int depth, u32 seed, bool endless, int at_)
	{
		FloorSpec s; s.theme = static_cast<Theme>(seed % 4); s.goal = seed % 3 ? Goal::Sjeler : Goal::Nokkel; s.grade = grade; s.depth = depth; s.seed = seed;
		Run r; r.dev = true; r.endless = endless; r.i = at_; r.plan.assign(static_cast<size_t>(at_) + 1, s);
		g.save = Save(); g.begin(r); int n = 0;
		for (const Actor& f : g.foes) if (f.named >= 0)
		{
			n++; const Cell* c = g.cellAt(f.x, f.z);
			if (!c || !c->isFree() || c->room == g.F.start_().room || c->cage >= 0 || !f.sheet) failed++, std::printf("FEIL  står feil i frø %u\n", seed);
		}
		return n;
	};
	int first = 0, bell = 0, most = 0, high = 0, top = 0, low = 0, far = 0, farMost = 0; const u32 N = 120;
	for (u32 k = 1; k <= N; k++)
	{
		first += count(0, 2, k, false, 1) + count(2, 1, k, false, 0); const int a = count(1, 2, k, false, 1); bell += a; most = std::max(most, a);
		const int b = count(2, 3, k, false, 2); high += b; top = std::max(top, b);
		low += count(1, 1, k, true, 2); const int c = count(2, 3, k, true, 30); far += c; farMost = std::max(farMost, c);
	}
	std::printf("      på %u etasjer: dør 2 %d, dør 3 høyt oppe %d, trappen i etasje 31 %d\n", N, bell, high, far);
	expect(!first && !low, "ingen bak The First Steps, i den første etasjen eller nederst i The Endless Stair");
	expect(bell > 30 && bell < 80 && most == 1, "bak dør 2 er det høyst én i etasjen");
	expect(high > 30 && top == 1, "bak dør 3 også"); expect(far > bell + 20 && farMost == 2, "høyt i The Endless Stair er det flere");
	Run r; r.plan = {planDoor(doorDefs()[1], 5).back()}; g.save = Save(); g.begin(r); expect(!g.roster.any, "ikke hos sjefene");
	g.enterHub(); expect(!g.roster.any, "ikke i The Hearth");
}

static void powers(Game& g)
{
	hall(g);
	// Ild
	{
		int i = rouse(g, which(Might::Flame, Might::Wall), 4, 0); g.p.inv = 0; wake(g, i);
		for (int k = 0; k < 180 && g.roster.trail.size() < 4; k++) g.step(Step);
		expect(g.roster.trail.size() >= 4, "den brennende legger et spor der den går");
		g.foes.clear(); g.p.hp = g.p.max; const Blaze b = g.roster.trail.back(); g.p.x = b.x; g.p.z = b.z; for (int k = 0; k < 60; k++) g.step(Step);
		expect(g.p.hp == g.p.max - 1, "sporet svir én gang");
		for (int k = 0; k < 240; k++) g.step(Step);
		expect(g.roster.trail.empty(), "sporet slukner");
	}
	// Skjold
	{
		hall(g); const int i = rouse(g, which(Might::Flame, Might::Wall), 4, 0); wake(g, i); const int n = put(g, Foe::Skjelett, 4, 2); wake(g, n); int away = 0; for (const Cell& c : g.F.cells) if (c.isFree() && hyp(c.i - g.p.x, c.j - g.p.z) > 14) away = at(c.i, c.j); const int out = g.spawn(Foe::Skjelett, away / GridN, away % GridN);
		g.foes[static_cast<size_t>(out)].st = St::Idle; g.step(Step);
		expect(g.foes[static_cast<size_t>(i)].ward == 3 && g.foes[static_cast<size_t>(n)].ward == 1 && !g.foes[static_cast<size_t>(out)].ward, "vennene får et skjold for ett slag");
		const int hp = g.foes[static_cast<size_t>(n)].hp; g.hitFoe(g.foes[static_cast<size_t>(n)], g.p, 1, 1, 0, 1); const bool kept = g.foes[static_cast<size_t>(n)].hp == hp; g.step(Step); g.hitFoe(g.foes[static_cast<size_t>(n)], g.p, 1, 1, 0, 1);
		expect(kept && g.foes[static_cast<size_t>(n)].hp == hp - 1, "det andre slaget går gjennom, og skjoldet kommer ikke tilbake");
	}
	// Speil
	{
		hall(g); const int i = rouse(g, which(Might::Mirror, Might::Winter), 4, 0); Actor& f = wake(g, i); f.due = {99, 99, 99}; const int max = f.max; f.hp = max / 2; g.step(Step);
		const auto count = [&] { return std::count_if(g.foes.begin(), g.foes.end(), [](const Actor& e) { return e.named >= 0 && e.alive(); }); };
		expect(count() == 2, "ved halve livet er de to"); for (Actor& e : g.foes) e.hp = 1; g.step(Step); expect(count() == 2, "men de deler seg ikke igjen");
		{ bool soon = true; for (const Actor& e : g.foes) if (e.named >= 0) soon &= e.due[1] < 3; expect(soon, "en kraft som ble avbrutt av delingen, kommer straks igjen"); }
		const int n = put(g, Foe::Skjelett, 4, 2); wake(g, n); g.step(Step); g.kill(g.foes[static_cast<size_t>(n)], &g.p); g.stop = 0; g.step(Step); expect(alive(g, Foe::Gjenferd) == 1, "en venn som faller, kommer igjen som gjenferd");
		for (int k = 0; k < 90; k++) g.step(Step);
		for (Actor& e : g.foes) if (e.type == Foe::Gjenferd && e.alive()) { const size_t s = g.souls.size(); g.kill(e, &g.p); g.step(Step); expect(alive(g, Foe::Gjenferd) == 0 && g.souls.size() <= s, "gjenferdet kommer bare én gang, og slipper ingen sjel"); break; }
		const size_t pots = g.pots.size(); int left = 0;
		for (size_t k = 0; k < g.foes.size(); k++) if (g.foes[k].named >= 0 && g.foes[k].alive()) { g.kill(g.foes[k], &g.p); left++; if (left == 1) expect(g.pots.size() == pots, "kisten kommer ikke før begge er borte"); }
		expect(left == 2 && g.pots.size() == pots + 1 && g.pots.back().loot >= 8 && g.save.stats.count["slain.named.tofrost"] <= 1, "så kommer én kiste");
		// Kisten gir alltid gear som er minst rare bak dørene, og sjelden noe i The Endless Stair når man alt har funnet mye
		{ Pot& q = g.pots.back(); g.smashAll(q.x, q.z, 1); expect(!q.gone, "slaget som feller den, åpner ikke kisten med en gang"); g.stop = 0; for (int k = 0; k < 40; k++) g.step(Step); g.smash(q, 0, 0, true); expect(q.gone, "men et halvt sekund etter går det"); g.pots.back().gone = false; }
		const Pot chest = g.pots.back(); const auto found = [&](bool stair, int n) { int got = 0; const bool lab = g.run.lab, dev = g.run.dev; g.run.lab = g.run.dev = false; g.run.endless = stair; g.run.found = n; for (int k = 0; k < 40; k++) { g.drops.clear(); Pot q = chest; g.smash(q, 0, 0, true); if (g.drops.size() == 1 && g.drops[0].it.rarity >= Rarity::Rare) got++; } g.drops.clear(); g.run.endless = false; g.run.found = 0; g.run.lab = lab; g.run.dev = dev; return got; };
		expect(found(false, 0) == 40, "kisten gir gear som er minst rare"); expect(found(true, 6) < 10, "men i The Endless Stair blir det færre etter hvert");
	}
	// Krok
	{
		const auto thrown = [&](int mode_)
		{
			hall(g); const int i = rouse(g, which(Might::Winter, Might::Hook), 4, 0); Actor& f = wake(g, i); f.due = {0, 99, 99}; f.t = 0;
			double near_ = 9; bool wound_ = false;
			for (int k = 0; k < 110; k++)
			{
				if (mode_ == 1 && !g.roster.chains.empty() && g.roster.chains[0].hero < 0) { g.p.dash = DashTime; g.p.fx = g.p.x; g.p.fz = g.p.z; g.p.tx = g.p.x; g.p.tz = g.p.z + 2; }
				wound_ |= !g.roster.chains.empty(); g.step(Step); near_ = std::min(near_, hyp(g.p.x - g.foes[static_cast<size_t>(i)].x, g.p.z - g.foes[static_cast<size_t>(i)].z));
				if (g.foes[static_cast<size_t>(i)].st == St::Chase) g.foes[static_cast<size_t>(i)].t = 9;
			}
			return std::make_pair(wound_, near_);
		};
		const auto hit = thrown(0), dodge = thrown(1);
		expect(hit.first && hit.second < 1.9, "kroken drar helten inn"); expect(dodge.first && dodge.second > 1.9, "et dash går fri");
	}
	// Is
	{
		hall(g); const int i = rouse(g, which(Might::Winter, Might::Hook), 3, 0); Actor& f = wake(g, i); f.due = {99, 0, 99}; f.t = 0;
		for (int k = 0; k < 120 && g.roster.rime.empty(); k++) g.step(Step);
		for (int k = 0; k < 40; k++) g.step(Step);
		g.foes.clear(); const Rime q = g.roster.rime.empty() ? Rime{0, 0, 0} : g.roster.rime[0]; g.p.x = q.x; g.p.z = q.z; g.p.vx = 4; g.p.vz = 0; const bool ice = g.slippery(g.p.x, g.p.z); const double x = g.p.x; for (int k = 0; k < 15; k++) g.step(Step); const double slid = g.p.x - x;
		g.roster.rime.clear(); g.p.vx = 4; const double y = g.p.x; for (int k = 0; k < 15; k++) g.step(Step);
		expect(ice && slid > .45 && slid > (g.p.x - y) * 1.8, "isen er glatt");
	}
	// Rop
	{
		hall(g); const int i = rouse(g, which(Might::Wall, Might::Horn), 3, 0); wake(g, i).t = 0; g.p.inv = 1e9; size_t most = 0;
		for (int k = 0; k < 60 * 60; k++) { Actor& f = g.foes[static_cast<size_t>(i)]; f.hp = f.max; g.step(Step); most = std::max(most, g.foes.size()); }
		expect(g.foes[static_cast<size_t>(i)].calls == 2 && most == 5, "den roper to ganger, to om gangen");
		const int n = put(g, Foe::Skjelett, 3, 2); wake(g, n); const bool fast = g.gifted(g.foes[static_cast<size_t>(n)], Might::Horn); g.kill(g.foes[static_cast<size_t>(i)], &g.p);
		expect(fast && !g.gifted(g.foes[static_cast<size_t>(n)], Might::Horn), "hjelpen tar slutt når navnet er borte");
	}
	// Slag fra venner
	{
		hall(g); g.sting(g.p, Mired); const double a = g.dragged(g.p); g.sting(g.p, Numb); const double b = g.dragged(g.p); for (int k = 0; k < 120; k++) g.step(Step);
		expect(a < 1 && b < a && b >= .6 && g.dragged(g.p) == 1, "slag fra venner gjør helten tregere en stund, men aldri hjelpeløs");
	}
}

/** Hvert par i en full kamp: kreftene virker sammen, navnet telles én gang, og etterpå er alt borte. */
/** To navngitte samtidig: den som faller, tar bare med seg sine egne angrep (sak 226). */
static void two(Game& g)
{
	hall(g);
	const int a = which(Might::Hook, Might::Flame), b = (a + 1) % NamedCount;
	const int i = rouse(g, a, 3, 0), j = rouse(g, b, -3, 0);
	g.roster.trail.clear(); g.roster.chains.clear();
	for (const int k : {i, j}) { const Actor& f = g.foes[static_cast<size_t>(k)]; g.roster.trail.push_back({f.x, f.z, 0, f.named}); g.roster.chains.push_back({f.x, f.z, f.dir, .5, 0, f.named, -1, false}); }
	const auto left = [&](int who) { return g.roster.trail.size() == 1 && g.roster.chains.size() == 1 && g.roster.trail[0].who == who && g.roster.chains[0].who == who; };
	g.laid(g.foes[static_cast<size_t>(j)]);
	expect(left(a), "den som lever, beholder kroken og ildsporet når den andre faller");
	g.laid(g.foes[static_cast<size_t>(i)]);
	expect(g.roster.trail.empty() && g.roster.chains.empty(), "og de forsvinner når den selv faller");
}

static void pairs(Game& g)
{
	for (int i = 0; i < NamedCount; i++)
	{
		std::string bad; const NamedDef& d = namedDef(i);
		for (const Cls c : {Cls::Warrior, Cls::Wizard, Cls::Hunter})
		{
			hall(g, c); g.run.dev = false; rouse(g, i, 4, 1);
			for (int k = 0; k < 3; k++) put(g, k == 1 ? Foe::Bueskytter : Foe::Skjelett, 4 - k, 3); for (Actor& f : g.foes) { f.st = St::Chase; f.t = .5; }
			Bot b{g, Rng(5), {}}; bool fire = false, ice = false, chain = false, split = false, call = false, shield = false; double time = 0; const int before = g.save.stats.count["named"];
			for (; time < 90 && g.save.stats.count["named"] == before; time += Step)
			{
				if (time < 10) for (Actor& f : g.foes) if (f.named >= 0) f.hp = std::max(f.hp, f.max / 2);
				g.useBot = true; g.p.hp = g.p.max; g.spree.kills = 0; b.act(); g.step(Step);
				fire |= !g.roster.trail.empty(); ice |= !g.roster.rime.empty(); chain |= !g.roster.chains.empty();
				for (const Actor& f : g.foes) { split |= f.twin; call |= f.calls > 0; shield |= f.named >= 0 && f.ward > 0; if (!std::isfinite(f.x) || !std::isfinite(f.z)) bad += " ugyldig plass"; }
				if (!g.stand(g.p.x, g.p.z, .1) && g.p.dash <= 0) bad += " helten står i veggen";
				if (g.foes.size() > 24) bad += " for mange";
				if (bad.size() > 60) break;
				// Botens våpen er tregt, så den navngitte får hjelp til å dø når kreftene har fått vist seg
				if (time > 12) for (Actor& f : g.foes) if (f.named >= 0 && f.st == St::Chase && f.ward == 0 && std::fmod(time, 1) < Step) g.hitFoe(f, g.p, 2, 1, 0, 1);
				if (time > 12) for (Actor& f : g.foes) if (f.named >= 0) f.ward = 0;
			}
			const auto has = [&](Might q) { return q == Might::Flame ? fire : q == Might::Winter ? ice : q == Might::Hook ? chain : q == Might::Mirror ? split : q == Might::Horn ? call : shield; };
			for (const Might q : {d.first, d.second}) if (!has(q) && !(q == Might::Hook && c == Cls::Warrior)) // den som står tett på, slipper kroken
				 bad += std::string(" ") + classDef(c).name + " så ikke " + mightDef(q).second;
			if (time >= 90) bad += std::string(" ") + classDef(c).name + " ble aldri ferdig";
			if (g.save.stats.count[std::string("slain.named.") + d.id] != 1 || !g.save.stats.count.count(std::string("first.named.") + d.id)) bad += " telles feil";
			if (!g.roster.trail.empty() || !g.roster.chains.empty()) bad += " noe ble igjen";
		}
		expect(bad.empty(), namedName(i) + bad);
	}
}

int main(int n, char** a)
{
	std::ifstream f("unreal/Content/Tower/tower.bin", std::ios::binary);
	std::vector<u8> d{std::istreambuf_iterator<char>(f), {}};
	Game g; if (!g.init(d.data(), d.size(), 3)) return 1;
	const std::string only = n > 1 ? a[1] : "";
	if (only.empty() || only == "navn") names(g);
	if (only.empty() || only == "etasjer") floors(g);
	if (only.empty() || only == "krefter") powers(g); two(g);
	if (only.empty() || only == "par") pairs(g);
	std::printf(failed ? "%d feil\n" : "alt i orden\n", failed);
	return failed ? 1 : 0;
}
