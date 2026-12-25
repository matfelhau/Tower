// ETASJEGENERATOREN. En etasje = TEMA + PLANLØSNING + ROM + LOV + MÅL + frø.
// Ny romtype: RoomType og roomAt. Nytt biom: Data.cpp. Ny lov: Data.cpp, og oppførsel i Game.cpp.
#include "TowerCore.h"
#include <algorithm>

namespace tower
{
double Rng::next()
{
	a += 0x6D2B79F5u;
	u32 q = (a ^ a >> 15) * (1u | a);
	q = (q + (q ^ q >> 7) * (61u | q)) ^ q;
	return (q ^ q >> 14) / 4294967296.0;
}

bool FloorSpec::has(Rule r) const { return std::find(rules.begin(), rules.end(), r) != rules.end(); }

namespace
{
using P = std::pair<double, double>;
struct Plan { std::vector<P> p; std::vector<std::pair<int, int>> e; };
const std::vector<std::pair<int, int>> Dirs = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

/** Rute (x,z) i et rom, målt fra midten: gulv 1, søyle 2 eller tomrom 0. Alle rom må ha gulv ut til 5 langs aksene, der gangene fester seg. */
int roomAt(RoomType type, int x, int z)
{
	const int a = std::abs(x), b = std::abs(z);
	switch (type)
	{
	case RoomType::Hall: return b <= 5;
	case RoomType::Rund: return x * x + z * z <= 54;
	case RoomType::Soyler: return a == 4 && (b == 4 || z == 0) ? 2 : 1;
	case RoomType::Kors: return a <= 2 || b <= 2 || (a <= 4 && b <= 4);
	case RoomType::Basseng: return a <= 2 && b <= 2 ? 0 : a + b <= 11;
	case RoomType::Brygge: return a <= 1 || b <= 1 || (a >= 5 && b <= 6) || (b >= 5 && b <= 6);
	case RoomType::Skip: return b <= 5 ? (b == 3 && a % 3 == 2 && a < 6 ? 2 : 1) : 0;
	case RoomType::Arena: return x * x + z * z <= 126 ? (a == 7 && b == 5 ? 2 : 1) : 0;
	}
	return 0;
}

Plan makePlan(Layout l, Rng& r)
{
	Plan L;
	auto taken = [&](double x, double z) { return std::find(L.p.begin(), L.p.end(), P(x, z)); };
	if (l == Layout::Slange)
	{
		do
		{
			L.p = {{1, 1}};
			while (L.p.size() < 6)
			{
				std::vector<P> o;
				for (const auto& d : Dirs)
				{
					const P q(L.p.back().first + d.first, L.p.back().second + d.second);
					if (q.first >= 0 && q.second >= 0 && q.first < 4 && q.second < 4 && taken(q.first, q.second) == L.p.end()) o.push_back(q);
				}
				if (o.empty()) break;
				L.p.push_back(r.pick(o));
			}
		} while (L.p.size() != 6);
		for (int i = 0; i < 5; i++) L.e.push_back({i, i + 1});
	}
	else if (l == Layout::Stjerne)
	{
		L.p = {{1, 1}, {2, 1}, {0, 1}, {1, 2}, {1, 0}};
		L.e = {{0, 1}, {0, 2}, {0, 3}, {0, 4}};
		const int k = r.range(1, 4);
		const P q = L.p[static_cast<size_t>(k)];
		L.p.push_back({1 + (q.first - 1) * 2, 1 + (q.second - 1) * 2});
		L.e.push_back({k, 5});
		for (P& s : L.p) { s.first += 1; s.second += 1; }
	}
	else if (l == Layout::Ring)
	{
		L.p = {{0, 0}, {1, 0}, {2, 0}, {2, 1}, {1, 1}, {0, 1}};
		if (!(r.next() < .5)) for (P& s : L.p) std::swap(s.first, s.second);
		for (int i = 0; i < 6; i++) L.e.push_back({i, (i + 1) % 6});
	}
	else
	{
		L.p = {{1, 1}};
		while (L.p.size() < 7)
		{
			const int a = r.range(0, static_cast<int>(L.p.size()) - 1);
			const auto d = r.pick(Dirs);
			const P q(L.p[static_cast<size_t>(a)].first + d.first, L.p[static_cast<size_t>(a)].second + d.second);
			if (q.first < 0 || q.second < 0 || q.first > 3 || q.second > 3 || taken(q.first, q.second) != L.p.end()) continue;
			L.p.push_back(q);
			L.e.push_back({a, static_cast<int>(L.p.size()) - 1});
		}
	}
	return L;
}

int sign(int v) { return (v > 0) - (v < 0); }

bool tryFloor(const FloorSpec& spec, Rng r, Floor& F)
{
	F = Floor();
	F.spec = spec;
	const ThemeDef& T = themeDef(spec.theme);
	F.cells.assign(GridN * GridN, Cell());
	F.layout = T.boss ? Layout::Arena : spec.layout >= 0 ? static_cast<Layout>(spec.layout) : static_cast<Layout>(fl(r.next() * 4));
	const Plan L = T.boss ? Plan{{{1.5, 1.5}}, {}} : makePlan(F.layout, r);
	auto put = [&](int i, int j, double h, bool solid, int room)
	{
		const int n = at(i, j);
		if (n < 0 || F.cells[static_cast<size_t>(n)].used) return;
		Cell& c = F.cells[static_cast<size_t>(n)];
		c.i = i; c.j = j; c.h = h; c.solid = solid; c.room = room; c.used = true;
	};
	for (size_t id = 0; id < L.p.size(); id++)
	{
		Room m;
		m.id = static_cast<int>(id);
		m.type = r.pick(T.rooms);
		m.cx = rnd(11 + L.p[id].first * Pitch);
		m.cz = rnd(11 + L.p[id].second * Pitch);
		const bool flip = r.next() < .5;
		m.low = spec.has(Rule::Tidevann) && id > 0 && r.next() < .7;
		const int R = T.boss ? BossR : RoomR;
		for (int x = -R; x <= R; x++)
			for (int z = -R; z <= R; z++)
				if (const int v = flip ? roomAt(m.type, z, x) : roomAt(m.type, x, z)) put(m.cx + x, m.cz + z, m.low ? -.34 : 0, v == 2, m.id);
		F.rooms.push_back(m);
	}
	for (const auto& e : L.e)
	{
		Room &a = F.rooms[static_cast<size_t>(e.first)], &b = F.rooms[static_cast<size_t>(e.second)];
		a.links.push_back(e.second);
		b.links.push_back(e.first);
		const int dx = sign(b.cx - a.cx), dz = sign(b.cz - a.cz);
		const std::vector<int> w = r.pick(std::vector<std::vector<int>>{{0, 1}, {-1, 0, 1}});
		for (int s = 5; s <= Pitch - 5; s++)
			for (const int o : w) put(a.cx + dx * s + dz * o, a.cz + dz * s + dx * o, 0, false, -1);
	}
	// Start og port: rommene lengst fra hverandre
	auto farthest = [&](int s)
	{
		std::vector<int> d(F.rooms.size(), 99), q{s};
		d[static_cast<size_t>(s)] = 0;
		for (size_t h = 0; h < q.size(); h++)
			for (const int b : F.rooms[static_cast<size_t>(q[h])].links)
				if (d[static_cast<size_t>(b)] == 99) { d[static_cast<size_t>(b)] = d[static_cast<size_t>(q[h])] + 1; q.push_back(b); }
		return static_cast<int>(std::max_element(d.begin(), d.end()) - d.begin());
	};
	int sr = 0, er = 0;
	if (!T.boss) { sr = farthest(0); er = farthest(sr); }
	std::vector<char> used(F.cells.size(), 0);
	auto roomCells = [&](int id)
	{
		std::vector<int> l;
		for (size_t n = 0; n < F.cells.size(); n++) if (F.cells[n].used && F.cells[n].room == id && !F.cells[n].solid && !used[n]) l.push_back(static_cast<int>(n));
		return l;
	};
	auto mid = [&](int id, int dx, int dz)
	{
		const Room& m = F.rooms[static_cast<size_t>(id)];
		int best = -1; double bd = 1e9;
		for (const int n : roomCells(id))
		{
			const Cell& c = F.cells[static_cast<size_t>(n)];
			const double d = hyp(c.i - m.cx - dx, c.j - m.cz - dz);
			if (d < bd) { bd = d; best = n; }
		}
		used[static_cast<size_t>(best)] = 1;
		F.cells[static_cast<size_t>(best)].keep = true;
		return best;
	};
	F.start = T.boss ? mid(0, 6, 6) : mid(sr, 0, 0);
	F.gate = T.boss ? mid(0, -5, -5) : mid(er, 0, 0);
	for (const int g : {F.start, F.gate})
		for (int x = -1; x <= 1; x++)
			for (int z = -1; z <= 1; z++)
			{
				const int n = at(g / GridN + x, g % GridN + z);
				Cell* c = F.cell(n);
				if (c && !c->solid) { c->keep = true; used[static_cast<size_t>(n)] = 1; }
			}
	const std::vector<int> reach = flood(F.cells, F.start);
	for (size_t n = 0; n < F.cells.size(); n++) if (F.cells[n].used && !F.cells[n].solid && reach[n] < 0) return false;

	std::vector<int> others;
	for (const Room& m : F.rooms) if (m.id != sr) others.push_back(m.id);
	auto inner = [&] { std::vector<int> l; for (const int q : others) if (q != er) l.push_back(q); return l; };
	auto take = [&](int id)
	{
		const std::vector<int> l = roomCells(id);
		if (l.empty()) return -1;
		const int c = r.pick(l);
		used[static_cast<size_t>(c)] = 1;
		return c;
	};
	if (T.boss) F.foes.push_back({Foe::Klokkeren, mid(0, -1, -1)});
	else
	{
		if (spec.goal == Goal::Lys)
		{
			std::vector<int> l = r.shuffle(inner());
			l.push_back(er);
			for (size_t k = 0; k < 3 && k < l.size(); k++) { const int c = take(l[k]); F.cells[static_cast<size_t>(c)].keep = true; F.lights.push_back(c); }
		}
		if (spec.goal == Goal::Nokkel) { const int id = r.pick(inner()); F.foes.push_back({Foe::Vokter, take(id)}); }
		for (const int id : others)
		{
			const int n = 3 + (r.next() < .35 + spec.depth * .12 ? 1 : 0) + std::min(2, spec.loop);
			for (int i = 0; i < n; i++)
			{
				const int c = take(id);
				if (c < 0) continue;
				double s = 0;
				for (const auto& q : T.foes) s += q.second;
				s *= r.next();
				Foe kind = T.foes[0].first;
				for (const auto& q : T.foes) if ((s -= q.second) <= 0) { kind = q.first; break; }
				F.foes.push_back({kind, c});
			}
		}
	}
	// Tårnvegger på baksiden (−x og −z), så kameraet alltid ser inn
	for (int i = 0; i < GridN; i++)
		for (int j = 0; j < GridN; j++)
		{
			if (F.cells[static_cast<size_t>(at(i, j))].used) continue;
			const Cell *a = F.cell(at(i + 1, j)), *b = F.cell(at(i, j + 1)), *d = F.cell(at(i + 1, j + 1));
			Wall w;
			w.i = i; w.j = j; w.fx = a && a->room >= 0; w.fz = b && b->room >= 0;
			if (!w.fx && !w.fz && !(d && d->room >= 0)) continue;
			const Room& own = F.rooms[static_cast<size_t>((w.fx ? a : w.fz ? b : d)->room)];
			if (i >= own.cx - 1 && j >= own.cz - 1) continue;
			r.next();
			F.walls.push_back(w);
		}
	for (const Room& m : F.rooms)
		for (int i = 0; i < (T.boss ? 20 : 13); i++)
		{
			const std::vector<int> l = roomCells(m.id);
			if (l.empty()) continue;
			Decor q;
			q.cell = r.pick(l); q.v = r.next(); q.a = r.next() * 6.28; q.x = r.next() * .6 - .3; q.z = r.next() * .6 - .3;
			F.decor.push_back(q);
		}
	F.need = spec.goal == Goal::Sjeler ? cei(static_cast<double>(F.foes.size()) * .6) : spec.goal == Goal::Lys ? static_cast<int>(F.lights.size()) : 1;
	return true;
}
}

Floor buildFloor(const FloorSpec& spec)
{
	Floor F;
	for (u32 k = 0; k < 60; k++) if (tryFloor(spec, Rng(spec.seed + k * 7919u), F)) return F;
	// Skjer ikke i praksis (testet på tusenvis av frø), men et rom må alltid finnes.
	FloorSpec s = spec;
	s.layout = static_cast<int>(Layout::Ring); s.seed = 1;
	for (u32 k = 0; !tryFloor(s, Rng(k), F); k++) {}
	return F;
}

std::vector<int> flood(const std::vector<Cell>& cells, int from)
{
	std::vector<int> d(cells.size(), -1);
	if (from < 0) return d;
	std::vector<int> q{from};
	q.reserve(2048);
	d[static_cast<size_t>(from)] = 0;
	for (size_t h = 0; h < q.size(); h++)
	{
		const int i = q[h] / GridN, j = q[h] % GridN;
		for (const int m : {at(i + 1, j), at(i - 1, j), at(i, j + 1), at(i, j - 1)})
			if (m >= 0 && d[static_cast<size_t>(m)] < 0 && cells[static_cast<size_t>(m)].isFree()) { d[static_cast<size_t>(m)] = d[static_cast<size_t>(q[h])] + 1; q.push_back(m); }
	}
	return d;
}

/** En runde: fire temaer i tilfeldig rekkefølge, så bossen. Fra andre runde blandes lovene fritt mellom temaene. */
std::vector<FloorSpec> planRun(u32 seed, int loop)
{
	Rng r(seed);
	std::vector<Theme> t = r.shuffle(std::vector<Theme>{Theme::Krypt, Theme::Druknet, Theme::Kapell, Theme::Galleri});
	const std::vector<Rule> mixed = r.shuffle(std::vector<Rule>{Rule::Gjenreis, Rule::Tidevann, Rule::Morke, Rule::Rasgulv});
	t.push_back(Theme::Klokke);
	std::vector<FloorSpec> plan;
	for (size_t i = 0; i < t.size(); i++)
	{
		const ThemeDef& T = themeDef(t[i]);
		FloorSpec s;
		s.theme = t[i];
		if (T.rule >= 0) s.rules = {loop ? mixed[i] : static_cast<Rule>(T.rule)};
		else if (loop) s.rules = {r.pick(std::vector<Rule>{Rule::Gjenreis, Rule::Morke})};
		s.goal = s.has(Rule::Morke) && !T.boss ? Goal::Lys : r.pick(T.goals);
		s.seed = static_cast<u32>(r.range(1, 1000000000));
		s.depth = static_cast<int>(i);
		s.loop = loop;
		plan.push_back(s);
	}
	return plan;
}
}
