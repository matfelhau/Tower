// ETASJEGENERATOREN. En etasje = TEMA + PLANLØSNING + ROM + LOV + MÅL + frø.
// Nytt rom eller ny møblering: Rooms.cpp. Nytt biom: Data.cpp. Ny lov: Data.cpp, og oppførsel i Game.cpp.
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
			// Hull midt i et rom står åpne, så man ser over dem
			auto behind = [&](int di, int dj) { for (int s = 1; s < Pitch / 2; s++) { const Cell* q = F.cell(at(i - di * s, j - dj * s)); if (q && q->room == own.id) return true; } return false; };
			if (behind(1, 0) && behind(0, 1)) continue;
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

const RoomDef& defOf(const Room& m) { return roomDefs()[static_cast<size_t>(m.def)]; }

/** Går gjennom kartet til et rom der det står i etasjen: ruten, tegnet, og plassen målt fra midten av rommet. */
template <class Fn> void eachCell(const Room& m, Fn fn)
{
	const std::vector<const char*>& map = defOf(m).map;
	const int H = static_cast<int>(map.size()), W = static_cast<int>(std::string(map[0]).size());
	for (int z = 0; z < H; z++)
		for (int x = 0; x < W; x++)
		{
			int a = x - W / 2, b = z - H / 2;
			if (m.turn & 1) a = -a;
			if (m.turn & 2) b = -b;
			if (m.turn & 4) std::swap(a, b);
			fn(m.cx + a, m.cz + b, map[static_cast<size_t>(z)][x], a, b);
		}
}

/** Oppskriften: start, kamp, ett rom med skatt i en blindvei, ett rolig rom på vei mot målet, og målet. Små etasjer har bare start, kamp og mål. */
void giveJobs(Floor& F, Rng& r, int start, int goal)
{
	std::vector<int> free;
	for (Room& m : F.rooms) { m.job = m.id == goal ? JobGoal : m.id == start ? JobStart : JobFight; if (m.job == JobFight) free.push_back(m.id); }
	auto give = [&](int job, auto good)
	{
		std::vector<int> l;
		for (const int q : free) if (good(F.rooms[static_cast<size_t>(q)])) l.push_back(q);
		const int id = r.pick(l.empty() ? free : l);
		F.rooms[static_cast<size_t>(id)].job = job;
		free.erase(std::find(free.begin(), free.end(), id));
	};
	if (free.size() >= 3) give(JobTreasure, [](const Room& m) { return m.links.size() == 1; });
	if (free.size() >= 3) give(JobRest, [&](const Room& m) { return std::find(m.links.begin(), m.links.end(), goal) != m.links.end(); });
}

/** Trekker et rom som passer oppgaven. Naboer er aldri like, og rom som ikke er brukt i etasjen går foran. */
void pickRoom(const Floor& F, Rng& r, Room& m)
{
	std::vector<int> best; int least = 1 << 30;
	const std::vector<RoomDef>& defs = roomDefs();
	for (size_t k = 0; k < defs.size(); k++)
	{
		if (defs[k].theme != F.spec.theme || defs[k].grade > F.spec.grade || !(defs[k].jobs & m.job)) continue;
		int cost = 0;
		for (const Room& o : F.rooms) if (o.id != m.id && o.def == static_cast<int>(k)) cost += std::find(m.links.begin(), m.links.end(), o.id) != m.links.end() ? 100 : 1;
		if (cost < least) { least = cost; best.clear(); }
		if (cost == least) best.push_back(static_cast<int>(k));
	}
	m.def = r.pick(best);
	const RoomDef& d = defOf(m);
	m.set = r.range(0, static_cast<int>(d.sets.size()) - 1);
	m.turn = d.turn ? r.range(0, 7) : r.range(0, 1);
}

/** Hva bokstaven betyr i møbleringen, eller tomt. */
std::string itemAt(const char* set, char letter)
{
	const std::string s = std::string(" ") + set + " ";
	const size_t k = s.find(std::string(" ") + letter + "=");
	return k == std::string::npos ? "" : s.substr(k + 3, s.find(' ', k + 3) - k - 3);
}

/** Navnene på pynten i arket. Fixture peker hit, så listen må vare. */
const char* propName(Theme t, const std::string& item)
{
	static const std::map<std::string, const char*> own = {{"benk", "benk"}, {"hylle", "hylle"}, {"stein", "steinZ"}, {"stativ", "stativ"}, {"lysestake", "kapell_s1"}, {"alter", "alter"}, {"stearin", "kapell_d1"}};
	static const char* themed[5][7] = {
		{"krypt_s0", "krypt_s1", "krypt_s2", "krypt_d0", "krypt_d1", "krypt_d2", "krypt_d3"},
		{"druknet_s0", "druknet_s1", "druknet_s2", "druknet_d0", "druknet_d1", "druknet_d0", "druknet_d3"},
		{"kapell_s0", "kapell_s1", "kapell_s2", "kapell_d0", "kapell_d1", "kapell_d2", "kapell_d3"},
		{"galleri_s0", "galleri_s1", "galleri_s2", "galleri_d0", "galleri_d1", "galleri_d2", "galleri_d3"},
		{"klokke_s0", "klokke_s1", "klokke_s2", "klokke_d0", "klokke_d1", "klokke_d2", "klokke_d3"}};
	const auto it = own.find(item);
	if (it != own.end()) return it->second;
	return themed[static_cast<int>(t)][(item[0] == 's' ? 0 : 3) + item[1] - '0'];
}

/** Setter ut møbleringen. taken er ruter som må stå fri. Blir noe avstengt, tas alt som sperrer i rommet bort igjen. */
bool furnish(Floor& F, Rng& r, const Room& m, std::vector<char>& taken)
{
	std::vector<int> shut;
	const size_t fixtures = F.fixtures.size();
	const auto open = [&](int n) { return n >= 0 && F.cells[static_cast<size_t>(n)].isFree() && F.cells[static_cast<size_t>(n)].room == m.id && !taken[static_cast<size_t>(n)] && !F.cells[static_cast<size_t>(n)].keep; };
	const auto wall = [&](int i, int j) { const int n = at(i, j); return n >= 0 && !F.cells[static_cast<size_t>(n)].used; };
	eachCell(m, [&](int i, int j, char c, int, int)
	{
		if (c < 'a' || c > 'h') return;
		std::string item = itemAt(defOf(m).sets[static_cast<size_t>(m.set)], c);
		const int n = at(i, j);
		if (item.empty() || !open(n)) return;
		if (item == "s") item += std::to_string(r.range(0, 2));
		if (item == "d") item += std::to_string(r.range(0, 3));
		const int pot = item == "krukke" ? 0 : item == "kasse" ? 1 : item == "tonne" ? 2 : item == "kiste" ? 3 : -1;
		if (pot == 3)
		{
			if (wall(i, j - 1)) F.pots.push_back({static_cast<double>(i), j - .2, 3});
			else if (wall(i - 1, j)) F.pots.push_back({i - .2, static_cast<double>(j), 4});
			else return;
		}
		else if (pot >= 0) F.pots.push_back({i + r.next() * .3 - .15, j + r.next() * .3 - .15, pot});
		else if (item[0] == 'd' || item == "stearin") F.fixtures.push_back({propName(F.spec.theme, item), n});
		else
		{
			const bool back = item == "hylle" || item == "stein" || item == "stativ", bench = item == "benk";
			if (back && !wall(i, j - 1)) return;
			const int first = bench && m.turn & 1 ? at(i - 1, j) : n, second = first == n ? at(i + 1, j) : n;
			if (bench && (!open(first) || !open(second))) return;
			for (const int q : {first, bench ? second : first}) { Cell& e = F.cells[static_cast<size_t>(q)]; e.solid = e.bare = true; shut.push_back(q); taken[static_cast<size_t>(q)] = 1; }
			F.fixtures.push_back({propName(F.spec.theme, item), first, bench ? .5 : 0, back ? (item == "stein" ? -.27 : -.15) : 0});
		}
		taken[static_cast<size_t>(n)] = 1;
	});
	const std::vector<int> ok = flood(F.cells, F.start);
	for (size_t n = 0; n < F.cells.size(); n++)
		if (F.cells[n].isFree() && ok[n] < 0)
		{
			for (const int q : shut) F.cells[static_cast<size_t>(q)].solid = F.cells[static_cast<size_t>(q)].bare = false;
			F.fixtures.resize(fixtures);
			return false;
		}
	return true;
}

bool tryFloor(const FloorSpec& spec, Rng r, Floor& F)
{
	F = Floor();
	F.spec = spec;
	const ThemeDef& T = themeDef(spec.theme);
	F.cells.assign(GridN * GridN, Cell());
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
	for (size_t id = 0; id < L.p.size(); id++) { Room m; m.id = static_cast<int>(id); m.cx = rnd(11 + L.p[id].first * Pitch); m.cz = rnd(11 + L.p[id].second * Pitch); F.rooms.push_back(m); }
	for (const auto& e : L.e) { F.rooms[static_cast<size_t>(e.first)].links.push_back(e.second); F.rooms[static_cast<size_t>(e.second)].links.push_back(e.first); }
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
	giveJobs(F, r, sr, er);
	for (Room& m : F.rooms)
	{
		pickRoom(F, r, m);
		m.low = spec.has(Rule::Tidevann) && m.id > 0 && r.next() < .7;
		eachCell(m, [&](int i, int j, char c, int, int) { if (c != ' ') put(i, j, m.low ? -.34 : 0, false, m.id); });
	}
	for (const auto& e : L.e)
	{
		const Room &a = F.rooms[static_cast<size_t>(e.first)], &b = F.rooms[static_cast<size_t>(e.second)];
		const int dx = sign(b.cx - a.cx), dz = sign(b.cz - a.cz);
		const std::vector<int> w = r.pick(std::vector<std::vector<int>>{{0, 1}, {-1, 0, 1}});
		// Fra den ytterste ruten i det ene rommet til den ytterste i det andre, så gangen passer til alle størrelser
		auto edge = [&](const Room& m, int way) { int s = Pitch / 2; for (; s > 0; s--) { const Cell* c = F.cell(at(m.cx + dx * s * way, m.cz + dz * s * way)); if (c && c->room == m.id) break; } return s; };
		for (int s = edge(a, 1) + 1; s < Pitch - edge(b, -1); s++)
			for (const int o : w) put(a.cx + dx * s + dz * o, a.cz + dz * s + dx * o, 0, false, -1);
	}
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
	for (const Room& m : F.rooms) F.blocked += !furnish(F, r, m, used);
	if (T.boss) F.foes.push_back({spec.boss, mid(0, -1, -1)});
	else
	{
		if (spec.goal == Goal::Lys)
		{
			std::vector<int> l = r.shuffle(inner());
			l.push_back(er);
			for (size_t k = 0; k < 3 && k < l.size(); k++) { const int c = take(l[k]); F.cells[static_cast<size_t>(c)].keep = true; F.lights.push_back(c); }
		}
		std::vector<int> fights;
		for (const int q : inner()) if (F.rooms[static_cast<size_t>(q)].job == JobFight) fights.push_back(q);
		if (spec.goal == Goal::Nokkel) F.foes.push_back({Foe::Vokter, take(r.pick(fights.empty() ? inner() : fights))});
		std::map<int, int> crowd;
		for (const int id : others)
		{
			const int full = 4 + (r.next() < .35 + spec.depth * .12 ? 1 : 0) + std::min(2, spec.loop), n = std::max(1, rnd(full * spec.crowd));
			crowd[id] = n;
		}
		// I det rolige rommet er det ingen, og skatten har høyst tre vakter. Hvert kamprom får høyst én av dem som blir til overs
		int spare = 0;
		for (const Room& m : F.rooms) if (const int most = m.job == JobRest ? 0 : m.job == JobTreasure ? 3 : 99; crowd[m.id] > most) { spare += crowd[m.id] - most; crowd[m.id] = most; }
		for (const int q : fights) if (spare-- > 0) crowd[q]++;
		for (const int id : others)
		{
			std::vector<int> spots;
			eachCell(F.rooms[static_cast<size_t>(id)], [&](int i, int j, char c, int, int) { const int q = at(i, j); if (c == 'F' && F.cells[static_cast<size_t>(q)].isFree() && !used[static_cast<size_t>(q)]) spots.push_back(q); });
			spots = r.shuffle(spots);
			for (int i = 0; i < crowd[id]; i++)
			{
				int c = -1;
				if (!spots.empty()) { c = spots.back(); spots.pop_back(); used[static_cast<size_t>(c)] = 1; }
				else c = take(id);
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
	for (const Room& m : F.rooms)
		for (int i = 0; i < (T.boss ? 20 : 7); i++)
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
