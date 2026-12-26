// Boten som spiller etasjene i balanse.cpp og trapp.cpp. Den bygges med -fno-access-control.
#pragma once
#include "TowerCore.h"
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
		for (const Actor& f : g.foes) { const double d = hyp(f.x - p.x, f.z - p.z); if (f.inReach() && f.st != St::Idle && d < nd && sees(f)) { nd = d; foe = &f; } }
		double x = 0, z = 0;
		const bool aim = g.target(x, z);
		// Alltid den samme av to dører, så boten ikke snur fram og tilbake. Er målet en spak, står det
		if (g.open) for (const Doorway& d : g.F.doors) if (const Cell& q = g.F.cells[static_cast<size_t>(d.front)]; q.i == x && q.j == z) { x = g.F.gate_().i; z = g.F.gate_().j; break; }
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
		// Mot The Choirmaster tar boten sangerne først
		if (g.song.on && g.song.alone < 0) { double best = 1e9; for (const Actor& f : g.foes) if (const double d = hyp(f.x - p.x, f.z - p.z); f.part >= 0 && f.alive() && d < best) { best = d; x = f.x; z = f.z; foe = &f; nd = d; } }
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
		// Ut av vinduene på gulvet, og unna stokkene, korteste vei
		const auto flee = [&](double a, double b, double r) { const double dx = p.x - a, dz = p.z - b, d = std::max(hyp(dx, dz), 1e-3); if (d < r) { go(a + dx / d * (r + .8), b + dz / d * (r + .8)); } };
		for (const Rose& r : g.song.roses) if (r.at - g.song.time < .9) flee(r.x, r.z, 1.6);
		if (const Actor* m = g.song.on ? g.boss() : nullptr; m && m->st == St::Wind) flee(m->x, m->z, 2.6);
		// Mot The Drowned Queen, med omtrent så lang betenkningstid som et menneske: bort fra ringen hun kommer opp i, og ut til siden når ankeret er løftet
		if (const Actor* m = g.court.on ? g.boss() : nullptr; m && g.court.act == Court::Warn && g.court.t > .25) flee(m->x, m->z, 1.8);
		else if (m && g.court.act == Court::Anchor && g.court.t > .3)
		{
			const double a = p.x - m->x, b = p.z - m->z, side = a * std::cos(m->dir) - b * std::sin(m->dir), to = side < 0 ? -1 : 1;
			if (std::fabs(side) < 1.2 && a * std::sin(m->dir) + b * std::cos(m->dir) > -.5) go(p.x + std::cos(m->dir) * to * 1.5, p.z - std::sin(m->dir) * to * 1.5);
		}
		// Ut av sporet til en navngitt, etter omtrent så lang tid som et menneske bruker på å se det
		for (const Blaze& b : g.roster.trail) if (b.t > .25 && b.t < 3.2) flee(b.x, b.z, .6);
		bool threat = false;
		for (const Actor& f : g.foes) threat |= f.st == St::Wind && f.t < .12 && hyp(f.x - p.x, f.z - p.z) < f.reach + .4;
		for (const Shot& s : g.shots) threat |= !s.mine && hyp(s.x - p.x, s.z - p.z) < 1.1;
		for (const Ring& r : g.rings) threat |= std::fabs(hyp(p.x - r.x, p.z - r.z) - r.r) < .6;
		for (const Surge& r : g.court.waves) threat |= p.wet && std::fabs(hyp(p.x - r.x, p.z - r.z) - r.r) < .6;
		for (const Chain& c : g.roster.chains) threat |= c.hero < 0 && c.len > 1.5;
		if (threat && q.next() < .35) g.dash();
		if (!foe) clearPots(g, 0);
	}
};
