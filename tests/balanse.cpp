// Måler vanskelighetsgraden med en bot. Boten er ikke et menneske: den ser alle angrep i det de starter, siden den leser tilstanden
// og ikke bildet. Tallene er bare nyttige for å sammenligne utgaver, helter og dører, ikke for å si hvor vanskelig spillet føles.
//   balanse <warrior|wizard|hunter> <dør 1-3> <ingen|alle ferdigheter> <antall runder>
// Kjør tests/balanse.sh for hele tabellen. Bygges med -fno-access-control.
#include "TowerCore.h"
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace tower;

/** Krukker finnes fra 0.0.5. Uten dem gjør boten ingenting her, så samme måling kan kjøres på eldre utgaver. */
template <class G> auto clearPots(G& g, int) -> decltype(g.pots, void())
{
	for (const auto& o : g.pots) if (hyp(o.x - g.p.x, o.z - g.p.z) < .62) { g.p.dir = std::atan2(o.x - g.p.x, o.z - g.p.z); g.attack(); return; }
}
template <class G> void clearPots(G&, long) {}

struct Bot
{
	Game& g; Rng q; std::vector<int> way; int goal = -2; u32 floor = 0;

	/** Ett skritt mot (x, z) langs korteste vei. */
	void go(double x, double z)
	{
		Player& p = g.p;
		const Cell* c = g.cellAt(x, z);
		const int to = c ? at(c->i, c->j) : p.safe;
		if (way.empty() || way[static_cast<size_t>(p.safe)] < 0 || to != goal || floor != g.F.spec.seed) { way = flood(g.F.cells, to); goal = to; floor = g.F.spec.seed; }
		const int i = rnd(p.x), j = rnd(p.z), n = at(i, j);
		double mx = x, mz = z;
		int b = n < 0 || way[static_cast<size_t>(n)] < 0 ? 1 << 30 : way[static_cast<size_t>(n)];
		if (hyp(x - p.x, z - p.z) > .9)
			for (const int k : {at(i + 1, j), at(i - 1, j), at(i, j + 1), at(i, j - 1)})
				if (k >= 0 && way[static_cast<size_t>(k)] >= 0 && way[static_cast<size_t>(k)] < b) { b = way[static_cast<size_t>(k)]; mx = k / GridN; mz = k % GridN; }
		const double l = std::max(hyp(mx - p.x, mz - p.z), 1e-6);
		g.botX = (mx - p.x) / l; g.botZ = (mz - p.z) / l;
	}
	bool sees(const Actor& f) const
	{
		const double x = f.x - g.p.x, z = f.z - g.p.z, d = hyp(x, z);
		for (double s = .3; s < d; s += .3) if (g.wallAt(g.p.x + x / d * s, g.p.z + z / d * s)) return false;
		return true;
	}
	/** Samme oppførsel som boten i core.cpp. */
	void act()
	{
		Player& p = g.p;
		const bool melee = p.cls == Cls::Warrior;
		const Actor* foe = nullptr; double nd = 1e9;
		for (const Actor& f : g.foes) { const double d = hyp(f.x - p.x, f.z - p.z); if (f.alive() && f.st != St::Idle && d < nd && sees(f)) { nd = d; foe = &f; } }
		double x = 0, z = 0;
		const bool aim = g.target(x, z);
		if (aim && !g.open)
		{
			// Nærmest å gå til, ikke i luftlinje. Ellers kan boten snu fram og tilbake mellom to mål
			const Cell* c = g.cellAt(p.x, p.z);
			const std::vector<int> d = flood(g.F.cells, c ? at(c->i, c->j) : p.safe);
			int least = 1 << 30;
			auto see = [&](double a, double b) { const Cell* e = g.cellAt(a, b); const int k = e ? d[static_cast<size_t>(at(e->i, e->j))] : -1; if (k >= 0 && k < least) { least = k; x = a; z = b; } };
			if (g.F.spec.goal == Goal::Lys) for (const Candle& l : g.candles) { if (!l.on) see(l.x, l.z); }
			if (g.F.spec.goal == Goal::Sjeler) for (const Actor& f : g.foes) { if (f.alive()) see(f.x, f.z); }
		}
		g.botX = g.botZ = 0;
		if (aim) go(x, z);
		const bool lighting = g.F.spec.goal == Goal::Lys && aim && !g.open && hyp(x - p.x, z - p.z) < .8;
		if (lighting) g.botX = g.botZ = 0;
		if (foe && nd < (melee ? 1.7 : 6))
		{
			if (melee && nd > 1.3) go(foe->x, foe->z);
			else if (!melee && nd < 2.4 && !lighting) { g.botX = -(foe->x - p.x) / nd; g.botZ = -(foe->z - p.z) / nd; }
			else if (!g.open && !lighting) g.botX = g.botZ = 0;
			p.dir = std::atan2(foe->x - p.x, foe->z - p.z);
			g.attack();
			if (nd < 2.4) for (int i = 0; i < SlotCount; i++) if (q.next() < .1) g.cast(p, i);
		}
		bool threat = false;
		for (const Actor& f : g.foes) threat |= f.st == St::Wind && f.t < .12 && hyp(f.x - p.x, f.z - p.z) < f.reach + .4;
		for (const Shot& s : g.shots) threat |= !s.mine && hyp(s.x - p.x, s.z - p.z) < 1.1;
		for (const Ring& r : g.rings) threat |= std::fabs(hyp(p.x - r.x, p.z - r.z) - r.r) < .6;
		if (threat && q.next() < .35) g.dash();
		if (!foe) clearPots(g, 0);
	}
};

int main(int c, char** v)
{
	if (c < 5) { std::puts("balanse <helt> <dør> <ingen|alle|antall sjeler> <runder>"); return 2; }
	const std::string hero = v[1], skills = v[3];
	const int door = std::atoi(v[2]) - 1, runs = std::atoi(v[4]);
	std::ifstream f("unreal/Content/Tower/tower.bin", std::ios::binary);
	const std::vector<u8> d{std::istreambuf_iterator<char>(f), {}};
	Game g;
	if (!g.init(d.data(), d.size(), 3) || door < 0 || door > 2 || runs < 1) return 1;
	g.useBot = true;
	int wins = 0, floors = 0, hits = 0, souls = 0, stuck = 0; double time = 0; std::map<std::string, int> cause;
	for (int n = 0; n < runs; n++)
	{
		g.save = Save(); g.save.cls = hero == "wizard" ? Cls::Wizard : hero == "hunter" ? Cls::Hunter : Cls::Warrior;
		if (skills == "alle") for (int i = 0; i < TalentCount; i++) g.save.tree(g.save.cls).add(g.save.cls, i);
		else if (const int budget = std::atoi(skills.c_str()))
		{
			// Så mange sjeler, brukt på tilfeldige kjøp
			Rng buy(static_cast<u32>(n) + 77); g.save.souls = budget;
			for (int i = 0; i < 4000; i++) g.save.learn(g.save.cls, buy.range(0, TalentCount - 1));
		}
		g.rng = Rng(static_cast<u32>(n) * 7919u + 1); // samme runder i alle utgaver så lenge spillet trekker likt
		g.startRun(door);
		Bot b{g, Rng(static_cast<u32>(n) + 5), {}};
		for (int t = 0; g.mode == Mode::Play && t < 900 * 30; t++) { b.act(); g.step(1 / 30.); }
		wins += g.mode == Mode::End && g.won; stuck += g.mode != Mode::End;
		floors += g.run.i + 1; time += g.run.time; hits += g.save.stats.count["hits taken"]; souls += g.run.souls;
		if (g.mode == Mode::End && !g.won) cause[g.cause]++;
	}
	std::vector<std::pair<int, std::string>> l;
	for (const auto& q : cause) l.push_back({-q.second, q.first});
	std::sort(l.begin(), l.end());
	std::string why;
	for (size_t i = 0; i < l.size() && i < 3; i++) why += (i ? ", " : "") + l[i].second + " " + std::to_string(-l[i].first);
	std::printf("| %d | %s | %s | %d %% | %.1f av %d | %.1f | %.1f | %d:%02d | %s |%s\n", door + 1, hero.c_str(), skills.c_str(), rnd(100. * wins / runs), static_cast<double>(floors) / runs, static_cast<int>(planDoor(doorDefs()[static_cast<size_t>(door)], 1).size()), static_cast<double>(hits) / runs, static_cast<double>(souls) / runs, fl(time / runs) / 60, fl(time / runs) % 60, why.empty() ? "-" : why.c_str(), stuck ? (" boten kom ikke videre: " + std::to_string(stuck)).c_str() : "");
	return 0;
}
