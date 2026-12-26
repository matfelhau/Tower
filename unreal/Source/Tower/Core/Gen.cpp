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
		if (f < 0 || !F.cells[static_cast<size_t>(f)].isFree() || F.cells[static_cast<size_t>(f)].room < 0 || F.cells[static_cast<size_t>(f)].cage >= 0) return false;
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

/** Trekker et rom som passer oppgaven. Naboer er aldri like, og rom som ikke er brukt i etasjen går foran. Et vaktrom trekkes bare ved siden av en celleblokk. kin ber om et bestemt slag. */
void pickRoom(const Floor& F, Rng& r, Room& m, int kin = KinNone)
{
	const auto beside = [&](int k) { return std::any_of(m.links.begin(), m.links.end(), [&](int o) { const Room& q = F.rooms[static_cast<size_t>(o)]; return q.def >= 0 && defOf(q).kin == k; }); };
	std::vector<int> best; int least = 1 << 30;
	const std::vector<RoomDef>& defs = roomDefs();
	for (size_t k = 0; k < defs.size(); k++)
	{
		if (defs[k].theme != F.spec.theme || defs[k].grade > F.spec.grade || !(defs[k].jobs & m.job)) continue;
		if (kin ? defs[k].kin != kin : defs[k].kin == KinGuard && !beside(KinBlock)) continue;
		int cost = 0;
		for (const Room& o : F.rooms) if (o.id != m.id && o.def == static_cast<int>(k)) cost += std::find(m.links.begin(), m.links.end(), o.id) != m.links.end() ? 100 : 1;
		if (cost < least) { least = cost; best.clear(); }
		if (cost == least) best.push_back(static_cast<int>(k));
	}
	m.def = r.pick(best);
	const RoomDef& d = defOf(m);
	m.set = r.range(0, static_cast<int>(d.sets.size()) - 1);
	m.turn = d.turn == TurnAny ? r.range(0, 7) : d.turn == TurnSwap ? r.range(0, 1) * 4 : r.range(0, 1);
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
	static const std::map<std::string, const char*> own = {{"benk", "benk"}, {"hylle", "hylle"}, {"stein", "steinZ"}, {"stativ", "stativ"}, {"lysestake", "kapell_s1"}, {"alter", "alter"}, {"stearin", "kapell_d1"},
		{"bord", "vaktbord"}, {"strekk", "benk_strekk"}, {"krakk", "krakk"}, {"panne", "glodepanne"}, {"brisk", "briskZ"}, {"halm", "halm"}, {"botte", "botte"}, {"godsbur", "godsburZ"}, {"godsburX", "godsburX"}, {"lenker", "lenkerZ"}, {"lenkerX", "lenkerX"}, {"nokler", "noklerZ"}, {"noklerX", "noklerX"}};
	static const char* themed[5][7] = {
		{"krypt_s0", "krypt_s1", "krypt_s2", "krypt_d0", "krypt_d1", "krypt_d2", "krypt_d3"},
		{"druknet_s0", "druknet_s1", "druknet_s2", "druknet_d0", "druknet_d1", "druknet_d0", "druknet_d3"},
		{"kapell_s0", "kapell_s1", "kapell_s2", "kapell_d0", "kapell_d1", "kapell_d2", "kapell_d3"},
		{"galleri_s0", "galleri_s1", "galleri_s2", "galleri_d0", "galleri_d1", "galleri_d2", "galleri_d3"},
		{"klokke_s0", "klokke_s1", "klokke_s2", "klokke_d0", "klokke_d1", "klokke_d2", "klokke_d3"}};
	const auto it = own.find(item);
	if (it != own.end()) return it->second;
	if (t == Theme::Celler) t = Theme::Krypt; // låner den løse pynten derfra
	if (t == Theme::Koret) t = Theme::Kapell;
	if (t == Theme::Hoffet) t = Theme::Druknet;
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
		// En flokk trenger plass, så der står det ingenting stort på gulvet
		if (m.id == F.horde && item[0] != 'd' && item != "stearin" && item != "halm" && item != "botte" && !wall(i, j - 1) && !wall(i - 1, j)) return;
		const int pot = item == "krukke" ? 0 : item == "kasse" ? 1 : item == "tonne" ? 2 : item == "kiste" ? 3 : -1;
		if (pot == 3)
		{
			if (wall(i, j - 1)) F.pots.push_back({static_cast<double>(i), j - .2, 3});
			else if (wall(i - 1, j)) F.pots.push_back({i - .2, static_cast<double>(j), 4});
			else return;
		}
		else if (pot >= 0) F.pots.push_back({i + r.next() * .3 - .15, j + r.next() * .3 - .15, pot});
		else if (item == "lenker" || item == "nokler")
		{
			if (wall(i, j - 1)) F.fixtures.push_back({propName(F.spec.theme, item), n, 0, -.45});
			else if (wall(i - 1, j)) F.fixtures.push_back({propName(F.spec.theme, item + "X"), n, -.45, 0});
			return; // under det som henger, er det fritt gulv
		}
		else if (item == "bur")
		{
			for (int k = 0; k < 9; k++) if (!open(at(i + k / 3 - 1, j + k % 3 - 1))) return;
			for (int k = 0; k < 9; k++) { const int q = at(i + k / 3 - 1, j + k % 3 - 1); Cell& e = F.cells[static_cast<size_t>(q)]; e.solid = e.bare = true; shut.push_back(q); taken[static_cast<size_t>(q)] = 1; }
			F.fixtures.push_back({"grop", n}); F.fixtures.push_back({"bur", n});
		}
		else if (item == "d0" || item == "d1" || item == "d2" || item == "d3" || item == "stearin" || item == "halm" || item == "botte") F.fixtures.push_back({propName(F.spec.theme, item), n});
		else
		{
			const bool goods = item == "godsbur", back = item == "hylle" || item == "stein" || item == "stativ" || goods, deep = item == "strekk", bench = item == "benk" || item == "bord" || deep;
			if (goods && !wall(i, j - 1) && wall(i - 1, j)) item = "godsburX";
			else if (back && !wall(i, j - 1)) return;
			const int first = bench && m.turn & 1 ? at(i - 1, j) : n, second = first == n ? deep ? at(i, j + 1) : at(i + 1, j) : n;
			if (bench && (!open(first) || !open(second))) return;
			for (const int q : {first, bench ? second : first}) { Cell& e = F.cells[static_cast<size_t>(q)]; e.solid = e.bare = true; shut.push_back(q); taken[static_cast<size_t>(q)] = 1; }
			F.fixtures.push_back({propName(F.spec.theme, item), first, bench && !deep ? .5 : 0, deep ? .5 : back && !goods ? (item == "stein" ? -.27 : -.15) : 0});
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

/** Celler: vegger, gitter, dører og spaker. Gitteret og skilleveggene er egne ruter, så alt som går på ruter, virker som før. */
void buildCages(Floor& F, Rng& r, std::vector<char>& used)
{
	std::vector<char> mark(F.cells.size(), ' ');
	for (const Room& m : F.rooms) eachCell(m, [&](int i, int j, char c, int, int) { if (std::string("o#=DJL").find(c) != std::string::npos) mark[static_cast<size_t>(at(i, j))] = c; });
	const auto is = [&](int i, int j, const char* any) { const int n = at(i, j); return n >= 0 && mark[static_cast<size_t>(n)] != ' ' && std::string(any).find(mark[static_cast<size_t>(n)]) != std::string::npos; };
	const auto outside = [&](int i, int j) { const int n = at(i, j); return n >= 0 && !F.cells[static_cast<size_t>(n)].used; };
	const auto put = [&](const char* name, int n, double x = 0, double z = 0) { F.fixtures.push_back({name, n, x, z}); };
	for (size_t k = 0; k < mark.size(); k++)
	{
		const int n = static_cast<int>(k), i = n / GridN, j = n % GridN;
		if (mark[k] == ' ') continue;
		used[k] = 1;
		if (mark[k] == '#' || mark[k] == '=' || mark[k] == 'L') F.cells[k].solid = F.cells[k].bare = true;
		if (mark[k] == '=') put(is(i - 1, j, "o") ? "gitterX" : "gitterZ", n);
		if (mark[k] == '#')
		{
			// Veggen går mot naboene sine. Et hjørne er to halve stykker, og mot gitter er det halve stykket gitter
			const bool iron = is(i - 1, j, "J") || is(i + 1, j, "J"), ironX = is(i, j - 1, "J") || is(i, j + 1, "J");
			const bool l = outside(i - 1, j) || is(i - 1, j, "#"), h = is(i + 1, j, "#"), b = outside(i, j - 1) || is(i, j - 1, "#"), f = is(i, j + 1, "#");
			if ((l && h) || iron) put("skilleZ", n); else if (h) put("skilleZ", n, .5); else if (l && is(i - 1, j, "#")) put("skilleZ", n, -.5);
			if ((b && f) || ironX) put("skilleX", n); else if (f) put("skilleX", n, 0, .5); else if (b && is(i, j - 1, "#")) put("skilleX", n, 0, -.5);
			if (is(i - 1, j, "=")) put("gitterZ", n, -.5);
			if (is(i + 1, j, "=")) put("gitterZ", n, .5);
			if (is(i, j - 1, "=")) put("gitterX", n, 0, -.5);
			if (is(i, j + 1, "=")) put("gitterX", n, 0, .5);
		}
		if (mark[k] != 'D' && mark[k] != 'J') continue;
		Bars d; Cage c;
		d.kind = mark[k] == 'J' ? Bars::Iron : Bars::Cell; d.fx = is(i - 1, j, "o"); d.x = i; d.z = j; d.tiles = {n};
		d.cage = static_cast<int>(F.cages.size()); c.bars = static_cast<int>(F.bars.size()); c.room = F.cells[k].room;
		F.cells[k].bare = true; // stenges til slutt, når alt annet er på plass
		std::vector<int> todo{d.fx ? at(i - 1, j) : at(i, j - 1)};
		while (!todo.empty())
		{
			const int q = todo.back(); todo.pop_back();
			Cell& e = F.cells[static_cast<size_t>(q)];
			if (e.cage >= 0) continue;
			e.cage = d.cage; e.keep = true; c.cells.push_back(q);
			for (const auto& s : Dirs) if (is(e.i + s.first, e.j + s.second, "o")) todo.push_back(at(e.i + s.first, e.j + s.second));
		}
		c.spot = d.fx ? at(i - 2, j) : at(i, j - 2);
		if (F.cells[static_cast<size_t>(c.spot)].cage != d.cage) c.spot = d.fx ? at(i - 1, j) : at(i, j - 1);
		double best = 1e9;
		for (size_t q = 0; q < mark.size(); q++) if (mark[q] == 'L' && F.cells[q].room == c.room) if (const double w = hyp(F.cells[q].i - i, F.cells[q].j - j); w < best) { best = w; d.lever = static_cast<int>(q); }
		// Foran døren og ved spaken skal det være fritt
		for (int a = -1; a <= 1; a++) for (int e = -1; e <= 1; e++) for (const int q : {at(i + a, j + e), at(d.lever / GridN + a, d.lever % GridN + e)}) if (q >= 0 && F.cells[static_cast<size_t>(q)].used) { used[static_cast<size_t>(q)] = 1; F.cells[static_cast<size_t>(q)].keep = true; }
		F.bars.push_back(d); F.cages.push_back(c);
	}
	r.next();
}

/** Hvem som sitter hvor. Den første cellen har en skatt, så spaken læres uten fare, og den i det rolige rommet har en venn. */
void fillCages(Floor& F, Rng& r)
{
	std::vector<size_t> rest; int friends = 0; bool taught = false;
	for (size_t k = 0; k < F.cages.size(); k++)
	{
		Cage& c = F.cages[k];
		const int job = F.rooms[static_cast<size_t>(c.room)].job;
		c.line = r.range(0, 99);
		if (F.bars[static_cast<size_t>(c.bars)].kind == Bars::Iron) c.who = Inmate::Enemy;
		else if (job == JobStart && !taught) { c.who = Inmate::Treasure; taught = true; }
		else if (job == JobRest) { c.who = Inmate::Friend; friends++; }
		else rest.push_back(k);
	}
	rest = r.shuffle(rest);
	for (size_t k = 0; k < rest.size(); k++)
	{
		// Halvparten er fiender, og høyst to kan slåss for deg
		Inmate who = k % 4 == 1 ? Inmate::Friend : k % 4 == 3 ? Inmate::Treasure : Inmate::Enemy;
		if (who == Inmate::Friend && ++friends > 2) who = Inmate::Treasure;
		F.cages[rest[k]].who = who;
	}
	for (Cage& c : F.cages)
	{
		const bool iron = F.bars[static_cast<size_t>(c.bars)].kind == Bars::Iron;
		c.foe = iron ? Foe::Vakt : Foe::Falsk;
		c.mute = !iron && r.next() < .25;
		// Kister inntil veggen bak, ellers kasser
		std::vector<int> l;
		for (const int n : c.cells) if (n != c.spot) l.push_back(n);
		l = r.shuffle(l);
		const auto wall = [&](int i, int j) { const int n = at(i, j); return n >= 0 && !F.cells[static_cast<size_t>(n)].used; };
		int chests = c.who == Inmate::Treasure || iron ? 2 : 0; bool bed = false;
		std::vector<int> bare;
		for (const int n : l)
		{
			const Cell& e = F.cells[static_cast<size_t>(n)];
			if (chests > 0 && wall(e.i, e.j - 1)) { F.pots.push_back({static_cast<double>(e.i), e.j - .2, 3}); chests--; }
			else if (chests > 0 && wall(e.i - 1, e.j)) { F.pots.push_back({e.i - .2, static_cast<double>(e.j), 4}); chests--; }
			else bare.push_back(n);
		}
		for (const int n : bare)
		{
			const Cell& e = F.cells[static_cast<size_t>(n)];
			if (chests > 0) { F.pots.push_back({static_cast<double>(e.i), static_cast<double>(e.j), 1}); chests--; continue; }
			if (wall(e.i, e.j - 1) && r.next() < .5) F.fixtures.push_back({"lenkerZ", n, 0, -.45});
			else if (wall(e.i - 1, e.j) && r.next() < .5) F.fixtures.push_back({"lenkerX", n, -.45, 0});
			const double k = r.next();
			if (!bed && k < .4) { F.fixtures.push_back({"briskZ", n}); bed = true; }
			else if (k < .75) F.fixtures.push_back({"halm", n});
			else if (k < .9) F.fixtures.push_back({"botte", n, .2, .1});
		}
	}
}

/** Porter over gangene. Den siste gangen før målet har alltid en, og spaken står i rommet man kommer fra, nærmere enn porten. */
bool raisePorts(Floor& F, Rng& r, int start, int goal, std::vector<char>& used)
{
	std::vector<int> from(F.rooms.size(), -1), q{start};
	from[static_cast<size_t>(start)] = start;
	for (size_t h = 0; h < q.size(); h++) for (const int b : F.rooms[static_cast<size_t>(q[h])].links) if (from[static_cast<size_t>(b)] < 0) { from[static_cast<size_t>(b)] = q[h]; q.push_back(b); }
	std::vector<int> to{goal};
	for (const Room& m : F.rooms) if (m.job == JobTreasure && r.next() < .5) to.push_back(m.id);
	const std::vector<int> d = flood(F.cells, F.start);
	for (const int id : to)
	{
		const Room &b = F.rooms[static_cast<size_t>(id)], &a = F.rooms[static_cast<size_t>(from[static_cast<size_t>(id)])];
		const int dx = sign(b.cx - a.cx), dz = sign(b.cz - a.cz);
		std::vector<int> across;
		for (int s = 1; s < Pitch; s++)
		{
			bool all = true;
			for (int o = -1; o <= 1; o++) { const Cell* c = F.cell(at(a.cx + dx * s + dz * o, a.cz + dz * s + dx * o)); all &= c && c->room < 0; }
			if (all) across.push_back(s);
		}
		if (across.empty()) return false;
		const int s = across[across.size() / 2];
		Bars g; g.kind = Bars::Port; g.fx = dx != 0; g.x = a.cx + dx * s; g.z = a.cz + dz * s;
		for (int o = -1; o <= 1; o++) g.tiles.push_back(at(rnd(g.x) + dz * o, rnd(g.z) + dx * o));
		const int gate = d[static_cast<size_t>(g.tiles[1])];
		std::vector<int> l; double nearest = 1e9;
		for (int pass = 0; pass < 2; pass++)
			for (size_t n = 0; n < F.cells.size(); n++)
			{
				const Cell& c = F.cells[n];
				if (!c.isFree() || c.room != a.id || used[n] || c.keep || d[n] >= gate) continue;
				const double w = hyp(c.i - g.x, c.j - g.z);
				if (w < 3 || std::fabs(dx ? c.j - g.z : c.i - g.x) < 2 || (pass && w > nearest + 2.5)) continue;
				bool roomy = true;
				for (int k = 0; k < 9; k++) { const Cell* e = F.cell(at(c.i + k / 3 - 1, c.j + k % 3 - 1)); roomy &= e && e->isFree() && e->cage < 0; }
				if (!roomy) continue;
				if (pass) l.push_back(static_cast<int>(n)); else nearest = std::min(nearest, w);
			}
		if (l.empty()) return false;
		g.lever = r.pick(l);
		Cell& c = F.cells[static_cast<size_t>(g.lever)];
		c.solid = c.bare = true;
		for (int k = 0; k < 9; k++) { const size_t e = static_cast<size_t>(at(c.i + k / 3 - 1, c.j + k % 3 - 1)); used[e] = 1; F.cells[e].keep = true; }
		F.bars.push_back(g);
	}
	return true;
}

/** Hvert sted har sin egen form to av tre ganger, så man kjenner det igjen. Ellers er det en av de andre. */
Layout pickLayout(Theme t, Rng& r)
{
	const auto own = [t]
	{
		switch (t)
		{
		case Theme::Druknet: return Layout::Ring; // man kan gå rundt når vannet stiger
		case Theme::Kapell: return Layout::Stjerne;
		case Theme::Galleri: return Layout::Slange;
		default: return Layout::Floke;
		}
	}();
	std::vector<Layout> rest;
	for (const Layout l : {Layout::Slange, Layout::Stjerne, Layout::Ring, Layout::Floke})
		if (l != own && !(l == Layout::Ring && t == Theme::Celler)) rest.push_back(l); // i en ring kan man gå utenom portene
	const double v = r.next() * 3;
	return v < 2 ? own : rest[static_cast<size_t>((v - 2) * static_cast<double>(rest.size()))];
}

bool tryFloor(const FloorSpec& spec, Rng r, Floor& F)
{
	F = Floor();
	F.spec = spec;
	const ThemeDef& T = themeDef(spec.theme);
	F.cells.assign(GridN * GridN, Cell());
	const auto pool = graded(T.foes, spec.grade, [](const std::pair<Foe, double>& q) { return foeDef(q.first).grade; });
	F.layout = T.boss ? Layout::Arena : spec.rooms ? Layout::Slange : spec.layout >= 0 ? static_cast<Layout>(spec.layout) : pickLayout(spec.theme, r);
	const bool cages = spec.theme == Theme::Celler;
	if (cages && F.layout == Layout::Ring) F.layout = Layout::Floke; // bare når formen er bestemt utenfra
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
	// En celleblokk trekkes først og et vaktrom ved siden av, så de alltid er der
	if (cages)
	{
		std::vector<std::pair<int, int>> pairs;
		for (const Room& a : F.rooms) for (const int b : a.links) if (a.job & (JobFight | JobStart) && F.rooms[static_cast<size_t>(b)].job == JobFight) pairs.push_back({a.id, b});
		if (pairs.empty()) return false;
		const auto q = r.pick(pairs);
		pickRoom(F, r, F.rooms[static_cast<size_t>(q.first)], KinBlock); pickRoom(F, r, F.rooms[static_cast<size_t>(q.second)], KinGuard);
	}
	for (Room& m : F.rooms)
	{
		if (m.def < 0) pickRoom(F, r, m);
		m.low = spec.has(Rule::Tidevann) && m.id > 0 && r.next() < .7;
		eachCell(m, [&](int i, int j, char c, int, int) { if (c != ' ') put(i, j, spec.theme == Theme::Hoffet ? (c == '^' ? 0 : CourtFloor) : m.low ? -.34 : 0, false, m.id); });
	}
	// The Horde tar det største kamprommet. Er ingen store nok, har etasjen det ikke
	if (spec.horde && !cages && !T.boss)
	{
		std::map<int, int> size; int most = 95;
		for (const Cell& c : F.cells) if (c.used && c.room >= 0) size[c.room]++;
		for (const Room& m : F.rooms) if (m.job == JobFight && size[m.id] > most) { most = size[m.id]; F.horde = m.id; }
	}
	for (const auto& e : L.e)
	{
		const Room &a = F.rooms[static_cast<size_t>(e.first)], &b = F.rooms[static_cast<size_t>(e.second)];
		const int dx = sign(b.cx - a.cx), dz = sign(b.cz - a.cz);
		std::vector<int> w = cages ? std::vector<int>{-1, 0, 1} : r.pick(std::vector<std::vector<int>>{{0, 1}, {-1, 0, 1}});
		const bool from = a.id == F.horde, to = b.id == F.horde;
		if (from || to) w = {-1, 0, 1};
		// Fra den ytterste ruten i det ene rommet til den ytterste i det andre, så gangen passer til alle størrelser
		auto edge = [&](const Room& m, int way) { int s = Pitch / 2; for (; s > 0; s--) { const Cell* c = F.cell(at(m.cx + dx * s * way, m.cz + dz * s * way)); if (c && c->room == m.id) break; } return s; };
		for (int s = edge(a, 1) + 1; s < Pitch - edge(b, -1); s++)
			for (const int o : w) put(a.cx + dx * s + dz * o, a.cz + dz * s + dx * o, 0, false, -1);
		if (from || to)
		{
			const int s = from ? edge(a, 1) + 1 : Pitch - edge(b, -1) - 1;
			Bars g; g.kind = Bars::Port; g.fx = dx != 0; g.x = a.cx + dx * s; g.z = a.cz + dz * s;
			for (const int o : w) g.tiles.push_back(at(rnd(g.x) + dz * o, rnd(g.z) + dx * o));
			F.gates.push_back(g);
		}
	}
	std::vector<char> used(F.cells.size(), 0);
	if (cages) buildCages(F, r, used);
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
		if (spec.fork)
		{
			// Den andre døren står i samme rom, helst i den andre veggen og så nær at begge er på skjermen
			Doorway other; double od = 1e9;
			for (const Wall& w : F.walls)
			{
				Doorway d;
				if (w.fx == w.fz || !doorAt(F, w.i, w.j, w.fx, d)) continue;
				const Cell &f = F.cells[static_cast<size_t>(d.front)], &g = F.cells[static_cast<size_t>(best.front)]; const double gap = hyp(f.i - g.i, f.j - g.j);
				if (f.room != g.room || gap < 4 || reach[static_cast<size_t>(d.front)] <= 7) continue;
				if (const double q = gap + (d.fx == best.fx ? 5 : 0); q < od) { od = q; other = d; }
			}
			if (od > 1e8) return false;
			F.doors.push_back(other);
			if (Rng(spec.seed * 53u + 5u).next() < .5) std::swap(F.doors[0], F.doors[1]); // hvilken side som er trygg, varierer
			F.doors[0].road = Road::Souls; F.doors[1].road = Road::Gear;
		}
		F.gate = F.doors[0].front;
		for (const Doorway& d : F.doors) for (int o = -1; o <= 1; o++) { const int n = d.fx ? at(d.i + 1, d.j + o) : at(d.i + o, d.j + 1); F.cells[static_cast<size_t>(n)].keep = true; used[static_cast<size_t>(n)] = 1; }
	}
	if (cages) { if (!raisePorts(F, r, sr, er, used)) return false; fillCages(F, r); }
	// En kiste inntil veggen i et rom, så nær punktet som mulig
	auto chest = [&](int id, double x, double z, Pot& out)
	{
		double best = 1e9; int spot = -1; bool side = false;
		for (const int n : roomCells(id)) for (const bool fx : {false, true})
		{
			const Cell& c = F.cells[static_cast<size_t>(n)]; const int a = fx ? c.i - 1 : c.i, e = fx ? c.j : c.j - 1;
			if (std::none_of(F.walls.begin(), F.walls.end(), [&](const Wall& w) { return w.i == a && w.j == e && (fx ? w.fx : w.fz); })) continue;
			if (const double d = hyp(c.i - x, c.j - z) + fx * .1; d < best) { best = d; spot = n; side = fx; }
		}
		if (spot < 0) return false;
		used[static_cast<size_t>(spot)] = 1; F.cells[static_cast<size_t>(spot)].keep = true;
		out.x = spot / GridN - (side ? .2 : 0); out.z = spot % GridN - (side ? 0 : .2); out.kind = side ? 4 : 3;
		return true;
	};
	if (F.horde >= 0) { const Room& m = F.rooms[static_cast<size_t>(F.horde)]; if (!chest(m.id, m.cx, m.cz, F.prize)) return false; }
	if (spec.road != Road::None && !T.boss)
	{
		// Det veien lovet, står ved utgangen, så ingen går forbi det uten å se det
		Pot c{0, 0, 3}; const bool gear = spec.road == Road::Gear; c.road = spec.road; c.glow = hexColor(gear ? "#ff9a3c" : "#3cc4ae"); c.loot = gear ? 1 : roadSouls(spec.depth);
		if (!chest(F.gate_().room, F.gate_().i, F.gate_().j, c)) return false;
		F.pots.push_back(c);
	}
	// Sangerne og lysene i salen til The Choirmaster. Hver sanger har et lys i nærheten
	constexpr int Singers[][2] = {{-5, 1}, {5, -3}, {0, -6}}, Lamps[][2] = {{-7, 3}, {7, -1}, {-3, -7}, {4, 5}};
	const bool choir = spec.theme == Theme::Koret;
	if (choir) for (const auto& q : Lamps) F.lights.push_back(mid(0, q[0], q[1]));
	for (const Room& m : F.rooms) F.blocked += !furnish(F, r, m, used);
	if (T.boss) F.foes.push_back({spec.boss, mid(0, -1, -1)});
	if (choir) for (const auto& q : Singers) F.foes.push_back({Foe::Sanger, mid(0, q[0], q[1])});
	else
	{
		if (spec.goal == Goal::Lys)
		{
			std::vector<int> l = r.shuffle(inner());
			l.push_back(er);
			for (size_t k = 0; k < 3 && k < l.size(); k++) { const int c = take(l[k]); F.cells[static_cast<size_t>(c)].keep = true; F.lights.push_back(c); }
		}
		std::vector<int> fights;
		for (const int q : inner()) if (F.rooms[static_cast<size_t>(q)].job == JobFight && q != F.horde) fights.push_back(q);
		if (fights.empty()) for (const int q : inner()) if (q != F.horde) fights.push_back(q);
		if (spec.goal == Goal::Nokkel) F.foes.push_back({Foe::Vokter, take(r.pick(fights.empty() ? std::vector<int>{er} : fights))});
		std::map<int, int> crowd;
		for (const int id : others)
		{
			const int full = 4 + (r.next() < .35 + spec.depth * .12 ? 1 : 0) + std::min(2, spec.loop), n = std::max(1, rnd(full * spec.crowd * (spec.road == Road::Souls ? .8 : spec.road == Road::Gear ? 1.3 : 1)));
			crowd[id] = n;
		}
		// I det rolige rommet er det ingen, og skatten har høyst tre vakter. Hvert kamprom får høyst én av dem som blir til overs
		int spare = 0;
		for (const Room& m : F.rooms) if (const int most = m.job == JobRest ? 0 : m.job == JobTreasure ? 3 : 99; crowd[m.id] > most) { spare += crowd[m.id] - most; crowd[m.id] = most; }
		for (const int q : fights) if (spare-- > 0) crowd[q]++;
		if (F.horde >= 0) crowd[F.horde] = 0;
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
	for (const Bars& b : F.bars) for (const int n : b.tiles) F.cells[static_cast<size_t>(n)].solid = F.cells[static_cast<size_t>(n)].bare = true;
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

int shelved(int pieces) { return pieces < 10 ? 0 : pieces < 40 ? 1 : 2; }

Floor buildHub(int pieces, bool legend)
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
	room(28, 0, 4, 8);   // The Vault, innenfor sjelealteret
	room(14, 14, 4, 8);  // The Forge, mellom sjelealteret og øvingsrommet
	for (int s = 6; s <= 9; s++) for (int o = -1; o <= 1; o++) { put(s, o, -1); put(o, s, -1); put(14 + s, o, -1); }
	for (int o = -1; o <= 1; o++) put(19, o, -1);
	for (int s = 4; s <= 9; s++) for (int o = -1; o <= 1; o++) { put(14 + o, s, -1); put(s, 14 + o, -1); }
	auto fix = [&](const char* n, int x, int z, bool solid = true, double ox = 0, double oz = 0) { F.fixtures.push_back({n, cell(x, z), ox, oz}); Cell& c = F.cells[static_cast<size_t>(cell(x, z))]; c.solid = c.bare = solid; return cell(x, z); };
	F.start = cell(3, 3); F.gate = F.start; F.need = 1 << 20;
	F.posts = {cell(4, 1), cell(1, 4)};
	F.lights = {cell(1, 1)};
	F.cells[static_cast<size_t>(F.lights[0])].solid = F.cells[static_cast<size_t>(F.lights[0])].bare = true;
	F.stone = fix("steinX", -5, 0, true, -.27, 0);
	fix("krypt_d2", -4, 4, false); fix("kapell_d1", 5, -2, false); fix("kapell_d1", -2, 5, false);
	F.altar = fix("alter", 14, 0);
	fix("hylle", 12, -4, true, 0, -.15); fix("hylle", 14, -4, true, 0, -.15); fix("hylle", 16, -4, true, 0, -.15);
	fix("kapell_s1", 11, -3); fix("kapell_s1", 17, -3); fix("kapell_d1", 16, 3, false); fix("kapell_d1", 11, 3, false); fix("kapell_d0", 17, 2, false);
	fix("stativ", -2, 10, true, 0, -.1); fix("stativ", 2, 10, true, 0, -.1);
	for (const std::array<double, 3>& q : {std::array<double, 3>{-3.2, 11.2, 1}, {-3.1, 12.2, 2}, {-2.2, 16.6, 0}, {-1.5, 17, 0}, {3.2, 11.3, 2}, {3.3, 12.4, 0}, {3.1, 15.2, 1}}) F.pots.push_back({H + q[0], H + q[1], static_cast<int>(q[2])});
	const int full = shelved(pieces); const bool half = full > 0, all = full > 1;
	static const char *const AlongZ[] = {"hvelv0Z", "hvelv1Z", "hvelv2Z"}, *const AlongX[] = {"hvelv0X", "hvelv1X", "hvelv2X"};
	fix(AlongZ[full], 26, -4, true, -.5, -.18); fix(AlongZ[all ? 2 : 0], 28, -4, true, -.3, -.18); fix(AlongZ[full], 30, -4, true, -.1, -.18); fix(AlongX[full], 24, -3, true, -.18, .3);
	fix(half ? "vaapen1X" : "vaapen0X", 24, 3, false, -.46, 0); fix("teppe", 28, 1, false, 0, .35); fix(half ? "kiste1Z" : "kiste0Z", 32, -3); fix(all ? "kiste1Z" : "kiste0Z", 31, 3);
	F.desk = fix("diskZ", 28, 0, true, 0, -.35);
	fix(legend ? "trofe1" : "trofe0", 31, -1); fix(half ? "rustning1" : "rustning0", 32, 1); fix(all ? "rustning1" : "rustning0", 28, 4); fix("kapell_s1", 25, 2);
	fix("esseZ", 11, 10, true, -.1, .1); fix("belg", 12, 10, true, .15, .1); fix("verktoyZ", 17, 10, false, 0, -.46); fix("vaapen1X", 10, 17, false, -.46, 0); fix("jernplate", 12, 13, false, 0, 0);
	F.anvil = fix("amboltZ", 12, 13); fix("barrer", 10, 12, true, -.1, 0); fix("kar", 17, 11); fix("slipesteinZ", 10, 17, true, .2, .1);
	F.runes = fix("runebord", 16, 15);
	fix("krypt_d2", 3, 16, false); fix("krypt_d2", -3, 16, false);
	Rng r(11);
	raiseWalls(F, r);
	for (const auto& q : std::vector<std::array<int, 3>>{{-6, 2, 1}, {-6, -2, 1}, {-2, -6, 0}}) { Doorway d; if (doorAt(F, H + q[0], H + q[1], q[2] != 0, d)) F.doors.push_back(d); }
	{ Doorway d; if (doorAt(F, H + 2, H - 6, false, d)) { d.stair = true; F.doors.push_back(d); } }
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

std::vector<Cell> unbarred(const Floor& F, bool cells)
{
	std::vector<Cell> c = F.cells;
	for (const Bars& b : F.bars) if (cells || b.kind == Bars::Port) for (const int n : b.tiles) c[static_cast<size_t>(n)].solid = false;
	return c;
}

/** En runde: fire av temaene i tilfeldig rekkefølge, så bossen. Fra andre runde blandes lovene fritt mellom temaene, men spakene hører til cellene. */
std::vector<FloorSpec> planRun(u32 seed, int loop)
{
	Rng r(seed);
	std::vector<Theme> t = r.shuffle(std::vector<Theme>{Theme::Krypt, Theme::Druknet, Theme::Kapell, Theme::Galleri, Theme::Celler});
	t.resize(4);
	const std::vector<Rule> mixed = r.shuffle(std::vector<Rule>{Rule::Gjenreis, Rule::Tidevann, Rule::Morke, Rule::Speil});
	t.push_back(Theme::Klokke);
	std::vector<FloorSpec> plan;
	for (size_t i = 0; i < t.size(); i++)
	{
		const ThemeDef& T = themeDef(t[i]);
		FloorSpec s;
		s.theme = t[i];
		if (T.rule >= 0) s.rules = {loop && t[i] != Theme::Celler ? mixed[i] : static_cast<Rule>(T.rule)};
		else if (loop) s.rules = {r.pick(std::vector<Rule>{Rule::Gjenreis, Rule::Morke})};
		s.goal = s.has(Rule::Morke) && !T.boss ? Goal::Lys : r.pick(T.goals);
		s.seed = static_cast<u32>(r.range(1, 1000000000));
		s.depth = static_cast<int>(i);
		s.loop = loop;
		plan.push_back(s);
	}
	return plan;
}

FloorSpec stairFloor(u32 seed, int i)
{
	// Fem og fem etasjer hører sammen: fire ulike temaer og så en sjef
	const int part = i / 5, n = i % 5;
	Rng r(seed + static_cast<u32>(part) * 7919u);
	const std::vector<Theme> t = r.shuffle(std::vector<Theme>{Theme::Krypt, Theme::Druknet, Theme::Kapell, Theme::Galleri, Theme::Celler});
	const std::vector<Rule> mixed = r.shuffle(std::vector<Rule>{Rule::Gjenreis, Rule::Tidevann, Rule::Morke, Rule::Speil});
	Rng q(seed * 31u + static_cast<u32>(i) * 104729u + 11u);
	FloorSpec s;
	s.theme = n == 4 ? Theme::Klokke : t[static_cast<size_t>(n)];
	const ThemeDef& T = themeDef(s.theme);
	if (T.rule >= 0) s.rules = {part && s.theme != Theme::Celler ? mixed[static_cast<size_t>(n % 4)] : static_cast<Rule>(T.rule)};
	else if (part > 1) s.rules = {q.pick(std::vector<Rule>{Rule::Gjenreis, Rule::Morke})};
	// Fra etasje 11 gjelder to lover på en gang
	if (part > 1 && !T.boss) if (const Rule more = mixed[static_cast<size_t>((n + 1) % 4)]; !s.has(more)) s.rules.push_back(more);
	s.goal = T.boss ? Goal::Boss : s.has(Rule::Morke) ? Goal::Lys : q.pick(T.goals);
	s.boss = part % 2 ? Foe::Klokkeren : Foe::Vokter;
	// To dører én gang på hver tiende etasje, siden alt gear beholdes her. Aldri rett under sjefen. Egen trekning, så resten av etasjen er den samme
	const int pick = Rng(seed * 61u + static_cast<u32>(i / 10) * 9973u + 7u).range(0, 5); s.fork = i % 10 == pick / 3 * 5 + pick % 3;
	s.grade = part ? 2 : 1; s.depth = i; s.crowd = std::min(2.2, .9 + .06 * i);
	s.seed = static_cast<u32>(q.range(1, 1000000000));
	return s;
}

/** Etasjene bak en dør. Faste etasjer får nye rom for hvert frø, men temaet, målet og rekkefølgen er lik. */
std::vector<FloorSpec> planDoor(const DoorDef& d, u32 seed)
{
	std::vector<FloorSpec> plan;
	if (d.endless) { for (int i = 0; i < 10; i++) plan.push_back(stairFloor(seed, i)); return plan; } // resten kommer mens man klatrer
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
	// Hvem som venter øverst: The Bell Ringer, The Choirmaster eller The Drowned Queen. Egen trekning, så resten av runden er den samme
	if (d.boss == Foe::Klokkeren)
	{
		FloorSpec& s = plan.back(); const double q = Rng(seed * 131u + 7u).next();
		if (q < 1 / 3.) { s.theme = Theme::Koret; s.boss = Foe::Kormester; s.rules = {Rule::Morke}; }
		else if (q < 2 / 3.) { s.theme = Theme::Hoffet; s.boss = Foe::Dronning; s.rules = {Rule::Tidevann}; }
	}
	// To utganger når neste etasje ikke er sjefens. The First Steps har én dør hele veien
	if (d.grade) for (size_t i = 0; i + 1 < plan.size(); i++) plan[i].fork = plan[i].goal != Goal::Boss && plan[i + 1].goal != Goal::Boss;
	// The Horde kommer i to av tre runder. Egen trekning, så resten av runden er den samme
	Rng h(seed * 97u + 13u); std::vector<size_t> fit;
	for (size_t i = 1; i < plan.size(); i++) if (d.grade && plan[i].theme != Theme::Celler && plan[i].goal != Goal::Boss) fit.push_back(i);
	if (h.next() < 2 / 3. && !fit.empty()) plan[h.pick(fit)].horde = true;
	return plan;
}
}
