// Prøver for The Grave Robber: hvor han dukker opp, at han aldri slår og aldri sitter fast, hva han mister, og at portalen virker.
#include "Bot.h"
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace tower;

static int failed = 0;
static void expect(bool ok, const std::string& what) { std::printf("%s %s\n", ok ? "ok   " : "FEIL ", what.c_str()); failed += !ok; }
constexpr double Step = 1 / 60.;

static FloorSpec spec(u32 seed, int grade) { FloorSpec s; s.theme = static_cast<Theme>(seed % 6 == 4 ? 5 : seed % 4); s.goal = seed % 3 ? Goal::Sjeler : Goal::Nokkel; s.grade = grade; s.depth = 2; s.seed = seed; s.horde = seed % 5 == 0; if (s.theme == Theme::Celler) { s.goal = Goal::Sjeler; s.rules = {Rule::Fanger}; } return s; }
static void begin(Game& g, const FloorSpec& s, Cls c = Cls::Warrior) { Run r; r.cls = c; r.plan = {s}; g.save = Save(); g.begin(r); g.useBot = true; g.botX = g.botZ = 0; g.stop = g.cardT = 0; }
static Actor* thief(Game& g) { for (Actor& f : g.foes) if (f.type == Foe::Tyv && f.alive()) return &f; return nullptr; }
/** Bare tyven igjen, og helten fem skritt unna ham. */
static void alone(Game& g)
{
	std::deque<Actor> one; for (const Actor& f : g.foes) if (f.type == Foe::Tyv) one.push_back(f);
	g.foes = one; const Actor& f = g.foes[0];
	const std::vector<int> d = flood(g.F.cells, f.safe); int best = f.safe;
	for (size_t n = 0; n < d.size(); n++) if (d[n] > d[static_cast<size_t>(best)] && d[n] <= 4) best = static_cast<int>(n);
	g.p.x = g.p.ox = best / GridN; g.p.z = g.p.oz = best % GridN; g.p.safe = best; g.p.inv = 0;
}

int main()
{
	std::ifstream in("unreal/Content/Tower/tower.bin", std::ios::binary);
	std::vector<u8> data{std::istreambuf_iterator<char>(in), {}};
	Game g; if (!g.init(data.data(), data.size(), 3)) return 1;
	int first = 0, bell = 0, most = 0, ran = 0, stuck = 0, hurt_ = 0, wall = 0, slow = 0; double longest = 0; std::string where;
	const u32 N = 260;
	for (u32 seed = 1; seed <= N; seed++)
	{
		if (seed <= 200) { begin(g, spec(seed, 0)); first += thief(g) != nullptr; }
		begin(g, spec(seed, 1));
		const int n = static_cast<int>(std::count_if(g.foes.begin(), g.foes.end(), [](const Actor& f) { return f.type == Foe::Tyv; })); bell += n; most = std::max(most, n);
		if (!n) continue;
		// Helten står stille, så tyven skal alltid komme fram
		alone(g); const int hp = g.p.hp; double time = 0, still = 0, x = 0, z = 0; ran++;
		g.foes[0].st = St::Chase;
		for (; time < 40 && thief(g); time += Step)
		{
			g.step(Step); const Actor* f = thief(g); if (!f) break;
			if (hyp(f->x - x, f->z - z) > .3) { x = f->x; z = f->z; still = 0; } else if (g.heist.leap < 0 && (still += Step) > 1.5) { slow++; where += " " + std::to_string(seed); still = -1e9; }
			wall += !g.stand(f->x, f->z, .1);
		}
		if (thief(g)) { stuck++; where += " fast " + std::to_string(seed); }
		hurt_ += g.p.hp < hp; longest = std::max(longest, time);
	}
	std::printf("      %d tyver på %u etasjer, lengste flukt %.1f sekunder\n", bell, N, longest);
	expect(!first, "ingen bak The First Steps"); expect(bell > N / 8 && bell < N / 3 && most == 1, "han er i omtrent hver femte etasje, og alltid alene");
	expect(ran > 30 && !stuck && !slow, "han kommer alltid fram til portalen" + where.substr(0, 200)); expect(!wall, "han løper aldri i en vegg"); expect(!hurt_, "han slår aldri");

	u32 seed = 1; const auto find = [&] { for (;; seed++) { begin(g, spec(seed, 1)); if (thief(g)) { seed++; alone(g); return; } } };
	{
		find(); Actor& f = *thief(g); f.st = St::Idle; const auto way = flood(g.F.cells, f.safe); g.p.x += 0; for (int i = 0; i < 30; i++) g.step(Step);
		const bool woke = g.heist.run >= 0; expect(woke, "han løper når han ser helten");
		const size_t souls = g.souls.size(); const int hp = thief(g)->hp, got = g.got, gold = g.save.gold; g.hitFoe(*thief(g), g.p, 1, 1, 0, 1); expect(thief(g)->hp == hp - 1 && g.souls.size() == souls + 1 && g.save.gold > gold && g.save.gold < gold + 6, "hvert slag koster ham en sjel og litt gull fra sekken"); const int spilt = g.save.gold;
		const int before = g.run.souls; for (int i = 0; i < 40 && thief(g); i++) { g.hitFoe(*thief(g), g.p, 1, 1, 0, 1); g.stop = 0; g.step(Step); } g.p.inv = 1e9; for (int i = 0; i < 300; i++) { g.stop = 0; g.step(Step); }
		expect(!thief(g) && g.run.souls >= before + 15 && g.save.stats.count["robber.caught"] == 1, "sekken sprekker med mange sjeler (" + std::to_string(g.run.souls - before) + ")");
		expect(g.got == got, "det han mister, teller ikke mot målet for etasjen");
		expect(g.save.gold >= spilt + 12 && g.save.iron == 1, "sekken gir gull og jern (" + std::to_string(g.save.gold - gold) + ")");
		expect(g.drops.size() == 1 && g.drops[0].it.rarity >= Rarity::Rare, "i sekken ligger gear som er minst rare");
		{ int found = 0; Actor sack; sack.x = g.p.x; sack.z = g.p.z; g.run.endless = true; g.run.found = 6; for (int i = 0; i < 40; i++) { g.drops.clear(); g.burstSack(sack); found += static_cast<int>(g.drops.size()); } g.drops.clear(); expect(found < 10, "men i The Endless Stair blir det færre etter hvert"); }
	}
	{
		find(); g.foes[0].st = St::Chase; int souls = g.run.souls; for (int i = 0; i < 2400 && thief(g); i++) g.step(Step);
		for (int i = 0; i < 60; i++) g.step(Step);
		expect(g.save.stats.count["robber.escaped"] == 1 && g.run.souls == souls && !g.save.stats.kills.count("robber") && !g.run.kills.count("robber"), "kommer han unna, får man ingenting");
		expect(g.mode == Mode::Play && !g.p.down, "og runden går videre");
	}
	{
		// En kiste midt i veien: han løper rundt, og lar den være
		int lost = 0, stuck = 0, tried = 0; for (int k = 0; k < 12; k++)
		{
			find(); g.foes[0].st = St::Chase; for (int i = 0; i < 70 && g.heist.cell < 0; i++) g.step(Step);
			if (g.heist.cell < 0 || !thief(g)) continue;
			int n = at(rnd(thief(g)->x), rnd(thief(g)->z)); for (int i = 0; i < 4; i++) for (const int m : {n + GridN, n - GridN, n + 1, n - 1}) if (g.heist.way[static_cast<size_t>(m)] >= 0 && g.heist.way[static_cast<size_t>(m)] < g.heist.way[static_cast<size_t>(n)]) { n = m; break; }
			if (n == g.heist.cell) continue;
			Pot c{}; c.kind = 3; c.x = n / GridN; c.z = n % GridN; g.pots.assign(1, c); tried++;
			for (int i = 0; i < 2400 && thief(g); i++) g.step(Step);
			lost += g.pots.empty() || g.pots[0].gone; stuck += thief(g) != nullptr;
		}
		expect(tried > 6 && !lost && !stuck, "han løper rundt en kiste uten å åpne den (" + std::to_string(tried) + " prøvd, " + std::to_string(lost) + " åpnet, " + std::to_string(stuck) + " fast)");
	}
	{
		// En port som stenger midt i flukten
		int bad = 0; for (int k = 0; k < 6; k++)
		{
			find(); g.foes[0].st = St::Chase; for (int i = 0; i < 70; i++) g.step(Step);
			if (g.heist.cell >= 0 && thief(g)) { g.F.cells[static_cast<size_t>(g.heist.cell)].solid = true; g.heist.way = flood(g.F.cells, g.heist.cell); }
			for (int i = 0; i < 2400 && thief(g); i++) g.step(Step);
			bad += thief(g) != nullptr;
		}
		expect(!bad, "stenges veien, finner han en ny");
	}
	for (const Cls c : {Cls::Warrior, Cls::Wizard, Cls::Hunter})
	{
		int caught = 0, all = 0; for (u32 s = 1; all < 20; s++)
		{
			begin(g, spec(s, 1), c); if (!thief(g)) continue; all++; alone(g); g.p.inv = 1e9; Bot b{g, Rng(s), {}};
			for (int i = 0; i < 2400 && thief(g); i++) { b.act(); g.step(Step); }
			caught += g.save.stats.count["robber.caught"];
		}
		std::printf("      %s tar ham %d av %d ganger\n", classDef(c).name, caught, all);
		expect(caught > all / 5, std::string(classDef(c).name) + " kan ta ham");
	}
	std::printf(failed ? "%d feil\n" : "alt i orden\n", failed);
	return failed ? 1 : 0;
}
