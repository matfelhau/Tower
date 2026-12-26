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

void raiseWalls(Floor& F, Rng& r)
{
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
}

/** Bare det som passer vanskelighetsgraden. Etasjen beholder hele listen hvis ingenting passer. */
template <class T, class Fn> std::vector<T> graded(const std::vector<T>& l, int grade, Fn of)
{
	std::vector<T> o;
	for (const T& q : l) if (of(q) <= grade) o.push_back(q);
	return o.empty() ? l : o;
}

/** Gjør en veggrute om til dør. Gulvet foran må være fritt i tre ruters bredde. */
bool doorAt(const Floor& F, int i, int j, bool fx, Doorway& d)
{
	for (int o = -1; o <= 1; o++)
	{
		const int a = fx ? i : i + o, b = fx ? j + o : j, f = fx ? at(a + 1, b) : at(a, b + 1);
		if (std::none_of(F.walls.begin(), F.walls.end(), [&](const Wall& w) { return w.i == a && w.j == b && w.fx == fx && w.fz != fx; })) return false;
		if (f < 0 || !F.cells[static_cast<size_t>(f)].isFree() || F.cells[static_cast<size_t>(f)].room < 0) return false;
	}
	d.i = i; d.j = j; d.fx = fx; d.front = fx ? at(i + 1, j) : at(i, j + 1);
	return true;
}

bool tryFloor(const FloorSpec& spec, Rng r, Floor& F)
{
	F = Floor();
	F.spec = spec;
	const ThemeDef& T = themeDef(spec.theme);
	F.cells.assign(GridN * GridN, Cell());
	const auto types = graded(T.rooms, spec.grade, roomGrade);
	const auto pool = graded(T.foes, spec.grade, [](const std::pair<Foe, double>& q) { return foeDef(q.first).grade; });
	F.layout = T.boss ? Layout::Arena : spec.rooms ? Layout::Slange : spec.layout >= 0 ? static_cast<Layout>(spec.layout) : static_cast<Layout>(fl(r.next() * 4));
	Plan L = T.boss ? Plan{{{1.5, 1.5}}, {}} : makePlan(F.layout, r);
	if (spec.rooms && !T.boss) { L.p.resize(static_cast<size_t>(spec.rooms)); L.e.resize(static_cast<size_t>(spec.rooms) - 1); }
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
		m.type = r.pick(types);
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
	F.gate = F.start;
	for (const int g : {F.start})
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
	if (T.boss) F.foes.push_back({spec.boss, mid(0, -1, -1)});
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
			const int full = 4 + (r.next() < .35 + spec.depth * .12 ? 1 : 0) + std::min(2, spec.loop), n = std::max(1, rnd(full * spec.crowd));
			for (int i = 0; i < n; i++)
			{
				const int c = take(id);
				if (c < 0) continue;
				double s = 0;
				for (const auto& q : pool) s += q.second;
				s *= r.next();
				Foe kind = pool[0].first;
				for (const auto& q : pool) if ((s -= q.second) <= 0) { kind = q.first; break; }
				F.foes.push_back({kind, c});
				if (kind == Foe::Skalle) for (int more = 0; more < 2; more++) { const int e = take(id); if (e >= 0) F.foes.push_back({kind, e}); } // skallene kommer i flokk
			}
		}
	}
	raiseWalls(F, r);
	if (!T.boss)
	{
		// Utgangen: en dør i veggen, helst i rommet lengst fra start
		Doorway best; double bd = 1e9;
		for (const Wall& w : F.walls)
		{
			Doorway d;
			if (w.fx == w.fz || !doorAt(F, w.i, w.j, w.fx, d)) continue;
			const Cell& f = F.cells[static_cast<size_t>(d.front)];
			const Room& m = F.rooms[static_cast<size_t>(f.room)];
			const double q = (f.room == er ? 0 : f.room == sr ? 900 : 300) - hyp(f.i - F.start_().i, f.j - F.start_().j) + 2 * std::fabs(w.fx ? f.j - m.cz : f.i - m.cx);
			if (q < bd) { bd = q; best = d; }
		}
		if (bd > 1e8) return false;
		F.doors.push_back(best);
		F.gate = best.front;
		for (int o = -1; o <= 1; o++) { const int n = best.fx ? at(best.i + 1, best.j + o) : at(best.i + o, best.j + 1); F.cells[static_cast<size_t>(n)].keep = true; used[static_cast<size_t>(n)] = 1; }
	}
	if (spec.theme == Theme::Kapell)
		for (const Room& m : F.rooms)
		{
			// Kirkebenker i rader med midtgang. Rommet får dem bare hvis alle ruter fortsatt kan nås.
			std::vector<int> taken_;
			const size_t before = F.fixtures.size();
			for (int z = -3; z <= 3; z += 2)
				for (const int x : {-4, 2})
				{
					bool fits = true;
					for (int o = 0; o < 3; o++) { const int n = at(m.cx + x + o, m.cz + z); fits &= n >= 0 && F.cells[static_cast<size_t>(n)].isFree() && F.cells[static_cast<size_t>(n)].room == m.id && !used[static_cast<size_t>(n)]; }
					if (!fits || r.next() < .2) continue;
					for (int o = 0; o < 2; o++) { const int n = at(m.cx + x + o + (x < 0), m.cz + z); Cell& c = F.cells[static_cast<size_t>(n)]; c.solid = c.bare = true; taken_.push_back(n); }
					F.fixtures.push_back({"benk", at(m.cx + x + (x < 0), m.cz + z), .5, 0});
				}
			const std::vector<int> ok = flood(F.cells, F.start);
			for (size_t n = 0; n < F.cells.size(); n++)
				if (F.cells[n].isFree() && ok[n] < 0) { for (const int q : taken_) F.cells[static_cast<size_t>(q)].solid = F.cells[static_cast<size_t>(q)].bare = false; F.fixtures.resize(before); break; }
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
	// Krukker, kasser og tønner i klynger inntil kantene. Egen trekning, så resten av etasjen er den samme.
	Rng br(spec.seed * 31u + 7u);
	if (!T.boss) for (const Room& m : F.rooms)
	{
		std::vector<int> l;
		for (const int n : roomCells(m.id))
		{
			const Cell& c = F.cells[static_cast<size_t>(n)];
			if (n == F.start || n == F.gate || c.keep || used[static_cast<size_t>(n)] || hyp(c.i - F.cells[static_cast<size_t>(F.start)].i, c.j - F.cells[static_cast<size_t>(F.start)].j) < 2.5) continue;
			const auto shut = [&](int i, int j) { const Cell* q = F.cell(at(i, j)); return !q || !q->isFree(); };
			if (shut(c.i - 1, c.j) || shut(c.i, c.j - 1)) l.push_back(n);
		}
		for (int k = br.range(1, 3); k > 0 && !l.empty(); k--)
		{
			const int n = br.pick(l);
			const Cell& c = F.cells[static_cast<size_t>(n)];
			l.erase(std::remove(l.begin(), l.end(), n), l.end());
			const int kind = br.range(0, 2);
			if (F.spec.theme == Theme::Druknet && br.next() < .25)
			{
				// Kistene står rett inntil veggen, med lokket ut i rommet
				const Cell* back = F.cell(at(c.i, c.j - 1));
				const bool z = !back || !back->used;
				F.pots.push_back({c.i - (z ? 0 : .2), c.j - (z ? .2 : 0), z ? 3 : 4});
				continue;
			}
			for (int q = br.range(1, 3); q > 0; q--) F.pots.push_back({c.i + (q == 1 ? -.2 : .26) + br.next() * .1 - .05, c.j + (q == 2 ? .28 : -.2) + br.next() * .1 - .05, q == 1 ? kind : br.range(0, 1) ? 0 : kind});
		}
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

Floor buildHub()
{
	Floor F;
	F.spec.hub = true; F.spec.title = "The Hearth"; F.spec.seed = 11;
	F.cells.assign(GridN * GridN, Cell());
	const int H = 40; // midten av hallen
	auto cell = [&](int x, int z) { return at(H + x, H + z); };
	auto put = [&](int x, int z, int room) { Cell& c = F.cells[static_cast<size_t>(cell(x, z))]; if (c.used) return; c.i = H + x; c.j = H + z; c.used = true; c.room = room; };
	auto room = [&](int cx, int cz, int r, int cut)
	{
		Room m; m.id = static_cast<int>(F.rooms.size()); m.cx = H + cx; m.cz = H + cz;
		for (int x = -r; x <= r; x++) for (int z = -r; z <= r; z++) if (std::abs(x) + std::abs(z) <= cut) put(cx + x, cz + z, m.id);
		F.rooms.push_back(m);
	};
	room(0, 0, 5, 9);    // hallen med bålet og dørene
	room(14, 0, 4, 7);   // sjelealteret
	room(0, 14, 4, 7);   // øvingsrommet
	for (int s = 6; s <= 9; s++) for (int o = -1; o <= 1; o++) { put(s, o, -1); put(o, s, -1); }
	auto fix = [&](const char* n, int x, int z, bool solid = true, double ox = 0, double oz = 0) { F.fixtures.push_back({n, cell(x, z), ox, oz}); Cell& c = F.cells[static_cast<size_t>(cell(x, z))]; c.solid = c.bare = solid; return cell(x, z); };
	F.start = cell(3, 3); F.gate = F.start; F.need = 1 << 20;
	F.posts = {cell(4, 1), cell(1, 4)};
	F.lights = {cell(1, 1)};
	F.cells[static_cast<size_t>(F.lights[0])].solid = F.cells[static_cast<size_t>(F.lights[0])].bare = true;
	F.stone = fix("steinZ", 2, -5, true, 0, -.27);
	fix("krypt_d2", -4, 4, false); fix("kapell_d1", 5, -2, false); fix("kapell_d1", -2, 5, false);
	F.altar = fix("alter", 14, 0);
	fix("hylle", 12, -4, true, 0, -.15); fix("hylle", 14, -4, true, 0, -.15); fix("hylle", 16, -4, true, 0, -.15);
	fix("kapell_s1", 11, -3); fix("kapell_s1", 17, -3); fix("kapell_d1", 16, 3, false); fix("kapell_d1", 11, 3, false); fix("kapell_d0", 17, 2, false);
	fix("stativ", -2, 10, true, 0, -.1); fix("stativ", 2, 10, true, 0, -.1);
	for (const std::array<double, 3>& q : {std::array<double, 3>{-3.2, 11.2, 1}, {-3.1, 12.2, 2}, {-2.2, 16.6, 0}, {-1.5, 17, 0}, {3.2, 11.3, 2}, {3.3, 12.4, 0}, {3.1, 15.2, 1}}) F.pots.push_back({H + q[0], H + q[1], static_cast<int>(q[2])});
	fix("krypt_d2", 3, 16, false); fix("krypt_d2", -3, 16, false);
	Rng r(11);
	raiseWalls(F, r);
	for (const auto& q : std::vector<std::array<int, 3>>{{-6, 2, 1}, {-6, -2, 1}, {-2, -6, 0}}) { Doorway d; if (doorAt(F, H + q[0], H + q[1], q[2] != 0, d)) F.doors.push_back(d); }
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
	const std::vector<Rule> mixed = r.shuffle(std::vector<Rule>{Rule::Gjenreis, Rule::Tidevann, Rule::Morke, Rule::Speil});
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

/** Etasjene bak en dør. Faste etasjer får nye rom for hvert frø, men temaet, målet og rekkefølgen er lik. */
std::vector<FloorSpec> planDoor(const DoorDef& d, u32 seed)
{
	std::vector<FloorSpec> plan;
	if (d.floors.empty()) plan = planRun(seed, d.loop);
	Rng r(seed);
	for (const DoorFloor& f : d.floors)
	{
		FloorSpec s;
		s.theme = f.theme; s.goal = f.goal; s.rooms = f.rooms; s.crowd = f.crowd; s.title = f.title;
		if (f.rule >= 0) s.rules = {static_cast<Rule>(f.rule)};
		s.seed = static_cast<u32>(r.range(1, 1000000000)); s.depth = static_cast<int>(plan.size());
		plan.push_back(s);
	}
	for (FloorSpec& s : plan) { s.grade = d.grade; s.boss = d.boss; }
	return plan;
}
}
