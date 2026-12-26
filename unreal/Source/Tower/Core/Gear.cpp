// GEAR: gjenstandene, plassene på kroppen, det felles lageret og lagringen av det.
// Hver gjenstand har sin egen id og ligger bare ett sted. Heltene låner den, så den aldri kan bli til to.
#include "TowerCore.h"
#include <cstdio>
#include <sstream>

namespace tower
{
const SpotDef& spotDef(GearSpot s)
{
	static const SpotDef D[SpotCount] = {
		{"weapon", "Weapon", Wear::Weapon, true}, {"head", "Head", Wear::Head, true}, {"neck", "Amulet", Wear::Neck, true}, {"shoulders", "Shoulders", Wear::Shoulders, false}, {"cloak", "Cloak", Wear::Cloak, false}, {"chest", "Chest", Wear::Chest, true},
		{"belt", "Belt", Wear::Belt, false}, {"legs", "Legs", Wear::Legs, false}, {"feet", "Feet", Wear::Feet, true}, {"wrists", "Wrists", Wear::Wrists, false}, {"hands", "Hands", Wear::Hands, false},
		{"ring1", "Ring", Wear::Ring, true}, {"ring2", "Ring", Wear::Ring, true}, {"ring3", "Ring", Wear::Ring, false}, {"ring4", "Ring", Wear::Ring, false}, {"trinket1", "Trinket", Wear::Trinket, false}, {"trinket2", "Trinket", Wear::Trinket, false}, {"pet", "Pet", Wear::Pet, false}};
	return D[static_cast<size_t>(s)];
}

const RarityDef& rarityDef(Rarity r)
{
	static const RarityDef D[] = {{"common", "Common", "common", hexColor("#cbbfae"), 1}, {"rare", "Rare", "rare", hexColor("#6aa6ff"), 2}, {"epic", "Epic", "epic", hexColor("#c884ff"), 3}, {"legendary", "Legendary", "legend", hexColor("#ff9a3c"), 3}};
	return D[static_cast<size_t>(r)];
}

const std::vector<BaseDef>& baseDefs()
{
	static const std::vector<BaseDef> D = {
		{"sword", "Sword", Wear::Weapon, 0, "warrior_weapon", "Axe"}, {"helm", "Helm", Wear::Head, 0, "warrior_helm"}, {"plate", "Plate", Wear::Chest, 0, "warrior_chest"}, {"greaves", "Boots", Wear::Feet, 0, "warrior_boots"},
		{"staff", "Staff", Wear::Weapon, 1, "wizard_weapon"}, {"hat", "Hat", Wear::Head, 1, "wizard_helm"}, {"robe", "Robe", Wear::Chest, 1, "wizard_chest"}, {"shoes", "Shoes", Wear::Feet, 1, "wizard_boots"},
		{"bow", "Bow", Wear::Weapon, 2, "hunter_weapon"}, {"hood", "Hood", Wear::Head, 2, "hunter_helm"}, {"leathers", "Coat", Wear::Chest, 2, "hunter_chest"}, {"boots", "Boots", Wear::Feet, 2, "hunter_boots"},
		{"amulet", "Amulet", Wear::Neck, -1, "alle_amulet"}, {"ring", "Ring", Wear::Ring, -1, "alle_ring"}, {"signet", "Signet", Wear::Ring, -1, "alle_ring2"}};
	return D;
}

const std::vector<PowerDef>& powerDefs()
{
	using W = Wear;
	static const std::vector<PowerDef> D = {
		{"hearts", Stat::Hearts, "+%d heart", "Stout", "of the Living", 1, 1, 2, Rarity::Common, {W::Neck, W::Chest}},
		{"mend", Stat::FloorHeal, "+%d heart per floor", "Mending", "of Rest", 1, 1, 2, Rarity::Common, {W::Neck, W::Ring}},
		{"haste", Stat::Haste, "+%d%% attack speed", "Quick", "of Fury", 1, 3, 6, Rarity::Common, {W::Weapon, W::Ring}},
		{"speed", Stat::Speed, "+%d%% move speed", "Fleet", "of the Wind", 3, 6, 10, Rarity::Common, {W::Feet}},
		{"crit", Stat::Crit, "+%d%% double damage", "Keen", "of the Eye", 1, 3, 6, Rarity::Common, {W::Weapon, W::Head, W::Ring}},
		{"armor", Stat::Armor, "+%d%% hits ignored", "Warding", "of the Wall", 1, 3, 6, Rarity::Common, {W::Head, W::Chest, W::Feet}},
		{"reach", Stat::Reach, "+%d%% reach", "Long", "of the Far Hand", 5, 10, 15, Rarity::Common, {W::Weapon}},
		{"dash", Stat::DashCd, "Dash %d%% sooner", "Restless", "of Shadows", 6, 12, 20, Rarity::Common, {W::Feet}},
		{"ready", Stat::Cooldown, "Abilities %d%% sooner", "Wise", "of the Mind", 3, 6, 15, Rarity::Common, {W::Head, W::Neck, W::Chest}},
		{"greed", Stat::Greed, "+%d%% extra souls", "Greedy", "of Hunger", 5, 10, 20, Rarity::Common, {W::Neck, W::Ring}},
		{"life", Stat::Lifesteal, "+%d lifesteal", "Thirsting", "of Blood", 1, 1, 2, Rarity::Rare, {W::Weapon, W::Ring}},
		{"might", Stat::AbilityDmg, "+%d ability damage", "Mighty", "of Power", 1, 1, 1, Rarity::Epic, {W::Weapon, W::Neck}}};
	return D;
}

std::string powerText(const PowerDef& d, int n)
{
	char b[80];
	std::snprintf(b, sizeof(b), d.text, std::abs(n));
	std::string s = b;
	if (n < 0) { if (s[0] == '+') s[0] = '-'; else if (const size_t k = s.find("sooner"); k != std::string::npos) s.replace(k, 6, "later"); }
	if (std::abs(n) != 1) if (const size_t k = s.find(" heart"); k != std::string::npos) s.insert(k + 6, "s");
	return s;
}

// ---------------------------------------------------------------- én gjenstand
std::string Item::name() const
{
	const std::vector<PowerDef>& P = powerDefs();
	std::string s = rarity == Rarity::Rare && def().rare ? def().rare : def().name;
	if (!powers.empty()) s = std::string(P[static_cast<size_t>(powers[0].first)].before) + " " + s;
	if (rarity >= Rarity::Epic && powers.size() > 1) s += std::string(" ") + P[static_cast<size_t>(powers[1].first)].after;
	return s;
}

std::string Item::kind() const
{
	std::string s = rarity == Rarity::Rare && def().rare ? def().rare : def().name;
	s[0] = static_cast<char>(s[0] - 'A' + 'a');
	return std::string(rarityDef(rarity).name) + " " + s;
}

std::string Item::icon() const { return std::string(def().icon) + "_" + rarityDef(rarity).icon; }

int Item::stat(Stat s) const
{
	int n = 0;
	for (const auto& q : lines()) if (powerDefs()[static_cast<size_t>(q.first)].stat == s) n += q.second;
	return n;
}

std::vector<std::pair<int, int>> Item::lines() const
{
	// Tre nivåer løfter en egenskap så mye som det beste funnet av den gir, men aldri over taket. Da blir ingen sterkere enn med flere gode ting på
	std::vector<std::pair<int, int>> l = powers;
	for (auto& q : l) { const PowerDef& d = powerDefs()[static_cast<size_t>(q.first)]; if (level) q.second = std::min(std::max(q.second, d.cap), q.second + d.hi * level / MostLevel); }
	return l;
}

int Item::nextLevel() const { for (int l = level + 1; l <= MostLevel; l++) if (at(l).lines() != lines()) return l; return 0; }
int Item::price() const { static constexpr int P[] = {8, 20, 45, 120}; return P[static_cast<size_t>(rarity)] + at(0).goldTo(level) / 2; }
int Item::goldTo(int to) const { static constexpr int P[] = {25, 60, 120}; int n = 0; for (int l = level; l < std::min(to, MostLevel); l++) n += P[l] * (2 + static_cast<int>(rarity)) / 2; return n; }
int Item::ironTo(int to) const { int n = 0; for (int l = level; l < std::min(to, MostLevel); l++) n += 1 << l; return n; }
int Item::soulsToTurn() const { static constexpr int P[] = {20, 35, 60, 90}; return P[static_cast<size_t>(rarity)] * (1 + std::min(turned, 4)); }

Item rollItem(Rng& r, Cls hero, int tier, Rarity least)
{
	Item it;
	const int up = std::min(tier, 8) * 3; // høyere opp er det oftere noe bra. Legendary kommer i en egen utgave
	const double u = r.next() * 100;
	it.rarity = std::max(least, u < 8 + up ? Rarity::Epic : u < 38 + up * 2 ? Rarity::Rare : Rarity::Common);
	const int who = r.next() < .75 ? static_cast<int>(hero) : r.range(0, HeroCount - 1);
	std::vector<int> l;
	for (size_t i = 0; i < baseDefs().size(); i++) if (baseDefs()[i].hero < 0 || baseDefs()[i].hero == who) l.push_back(static_cast<int>(i));
	it.base = r.pick(l);
	l.clear();
	for (size_t i = 0; i < powerDefs().size(); i++) { const PowerDef& d = powerDefs()[i]; if (d.least <= it.rarity && std::find(d.wears.begin(), d.wears.end(), it.def().wear) != d.wears.end()) l.push_back(static_cast<int>(i)); }
	l = r.shuffle(l);
	const size_t lines = std::min(l.size(), static_cast<size_t>(rarityDef(it.rarity).lines));
	for (size_t i = 0; i < lines; i++) { const PowerDef& d = powerDefs()[static_cast<size_t>(l[i])]; it.powers.push_back({l[i], r.range(d.lo, d.lo + (d.hi - d.lo) * std::min(tier + 1, 4) / 4)}); } // ting fra de første etasjene er svakere
	return it;
}

// ---------------------------------------------------------------- lageret
const Item* Gear::find(int id) const { for (const Item& i : items) if (i.id == id) return &i; return nullptr; }

bool Gear::wearer(int id, Cls& c, GearSpot& s) const
{
	for (int a = 0; id && a < HeroCount; a++) for (int b = 0; b < SpotCount; b++) if (worn[static_cast<size_t>(a)][static_cast<size_t>(b)] == id) { c = static_cast<Cls>(a); s = static_cast<GearSpot>(b); return true; }
	return false;
}

int Gear::capped(Stat s, int n)
{
	for (const PowerDef& d : powerDefs()) if (d.stat == s) return std::min(n, d.cap);
	return n;
}

int Gear::most(Stat s)
{
	switch (s)
	{
		case Stat::Haste: return 50;
		case Stat::Lifesteal: return 4;
		case Stat::DashCd: case Stat::Cooldown: case Stat::Armor: return 60;
		case Stat::Crit: case Stat::Greed: return 100;
		default: return 1 << 30;
	}
}

std::vector<std::pair<int, int>> Gear::compare(Cls c, const Item& it, const Item* old) const
{
	std::vector<std::pair<int, int>> up, down;
	for (size_t i = 0; i < powerDefs().size(); i++)
	{
		const Stat s = powerDefs()[i].stat; const int now = sum[static_cast<size_t>(c)][static_cast<size_t>(s)], n = total(c, s, now + it.stat(s) - (old ? old->stat(s) : 0)) - total(c, s, now);
		if (n) (n > 0 ? up : down).push_back({static_cast<int>(i), n});
	}
	up.insert(up.end(), down.begin(), down.end());
	return up;
}

/** Noe blir bedre, og ingenting dårligere. */
static bool gains(const std::vector<std::pair<int, int>>& l) { return !l.empty() && std::all_of(l.begin(), l.end(), [](const std::pair<int, int>& q) { return q.second > 0; }); }

bool Gear::better(Cls c, const Item& it) const
{
	if (it.def().hero >= 0 && it.def().hero != static_cast<int>(c)) return false;
	return gains(compare(c, it, find(on(c, best(c, it)))));
}

const char* Gear::same(Cls c, const Item& it) const
{
	for (const auto& q : it.lines()) { const PowerDef& d = powerDefs()[static_cast<size_t>(q.first)]; if (full(c, d.stat, sum[static_cast<size_t>(c)][static_cast<size_t>(d.stat)])) return "At the limit"; }
	return "No difference";
}

bool Gear::fits(const Item& it, Cls c, GearSpot s) { const BaseDef& d = it.def(); return spotDef(s).open && spotDef(s).wear == d.wear && (d.hero < 0 || d.hero == static_cast<int>(c)); }

int Gear::add(Item it)
{
	auto used = [&](int id) { return find(id) || strange.count(id); };
	if (next < 1 || next >= TopId) { next = 1; while (used(next)) next++; } // bare etter en skadet lagring
	while (used(next)) next++;
	it.id = next++;
	items.push_back(std::move(it));
	return items.back().id;
}

bool Gear::wear(Cls c, GearSpot s, int id)
{
	const Item* it = find(id);
	if (!it || !fits(*it, c, s)) return false;
	Cls who; GearSpot from;
	if (wearer(id, who, from)) worn[static_cast<size_t>(who)][static_cast<size_t>(from)] = 0;
	worn[static_cast<size_t>(c)][static_cast<size_t>(s)] = id;
	count();
	return true;
}

bool Gear::strip(Cls c, GearSpot s)
{
	int& id = worn[static_cast<size_t>(c)][static_cast<size_t>(s)];
	if (!id) return false;
	id = 0; count();
	return true;
}

bool Gear::spared(int id) const { for (const auto& h : kept) if (id && std::find(h.begin(), h.end(), id) != h.end()) return true; return false; }

void Gear::change(Cls c)
{
	auto& on_ = worn[static_cast<size_t>(c)]; auto& off = kept[static_cast<size_t>(c)];
	std::swap(on_, off);
	const auto want = on_; on_.fill(0); // én om gangen, så samme ting aldri er på to steder
	for (int i = 0; i < SpotCount; i++) { const Item* it = find(want[static_cast<size_t>(i)]); Cls who; GearSpot s; if (it && fits(*it, c, static_cast<GearSpot>(i)) && !wearer(it->id, who, s)) on_[static_cast<size_t>(i)] = it->id; }
	count();
}

void Gear::settle(bool keep, const Worn& before)
{
	if (keep) { for (Item& i : items) i.loose = false; return; }
	items.erase(std::remove_if(items.begin(), items.end(), [](const Item& i) { return i.loose; }), items.end());
	for (int c = 0; c < HeroCount; c++)
		for (int s = 0; s < SpotCount; s++)
		{
			int& id = worn[static_cast<size_t>(c)][static_cast<size_t>(s)];
			if (!id || find(id)) continue;
			// Det som ble mistet, var på. Helten tar på igjen det hen kom med, hvis det er ledig
			id = 0; const int old = before[static_cast<size_t>(c)][static_cast<size_t>(s)]; Cls a; GearSpot b;
			if (find(old) && !wearer(old, a, b)) id = old;
		}
	count();
}

void Gear::count()
{
	for (auto& q : sum) q.fill(0);
	for (size_t c = 0; c < worn.size(); c++)
		for (const int id : worn[c])
			if (const Item* it = id ? find(id) : nullptr) for (const auto& q : it->lines()) sum[c][static_cast<size_t>(powerDefs()[static_cast<size_t>(q.first)].stat)] += q.second;
}

GearSpot Gear::best(Cls c, const Item& it) const
{
	GearSpot to = GearSpot::Weapon; std::tuple<bool, bool, int, int> most_{false, false, -(1 << 30), -(1 << 30)};
	for (int i = 0; i < SpotCount; i++)
	{
		const GearSpot s = static_cast<GearSpot>(i);
		if (!fits(it, c, s)) continue;
		// Først en tom plass, så et bytte der ingenting blir dårligere, så det som gir mest. Er det likt, går den enkleste tingen ut
		const Item* has = find(on(c, s)); const std::vector<std::pair<int, int>> l = compare(c, it, has); int gain = 0;
		for (const auto& q : l) gain += q.second * 1000 / powerDefs()[static_cast<size_t>(q.first)].hi;
		const std::tuple<bool, bool, int, int> rank{!has, gains(l), gain, has ? -(static_cast<int>(has->rarity) * 100 + static_cast<int>(has->powers.size()) * 10 + has->level) : 0};
		if (rank > most_) { most_ = rank; to = s; }
	}
	return to;
}

// ---------------------------------------------------------------- The Forge
int Gear::sell(int id)
{
	const Item* it = find(id); Cls c; GearSpot s;
	if (!it || it->loose || it->rarity == Rarity::Legendary || turn.id == id || spared(id) || wearer(id, c, s)) return 0;
	const int n = it->price();
	if (sold.size() >= MostSold) sold.erase(sold.begin());
	sold.push_back(*it); items.erase(items.begin() + (it - items.data()));
	return n;
}

bool Gear::rebuy(size_t i)
{
	if (i >= sold.size()) return false;
	Item it = sold[i]; sold.erase(sold.begin() + static_cast<std::ptrdiff_t>(i));
	add(std::move(it));
	return true;
}

bool Gear::raise(int id)
{
	for (Item& i : items) if (i.id == id) if (const int l = i.nextLevel()) { i.level = l; count(); return true; }
	return false;
}

bool Gear::offer(int id, int line, Rng& r)
{
	const Item* it = find(id);
	if (!it || turn.id || line < 0 || line >= static_cast<int>(it->powers.size())) return false;
	// Tre ulike egenskaper som ikke er på tingen fra før. Den gamle kan komme igjen med et annet tall. Noen få passer overalt her, så det alltid er tre
	std::vector<int> l;
	for (size_t i = 0; i < powerDefs().size(); i++)
	{
		const PowerDef& d = powerDefs()[i]; const int n = static_cast<int>(i), now = it->powers[static_cast<size_t>(line)].first;
		if (d.least > it->rarity || (n != now && std::any_of(it->powers.begin(), it->powers.end(), [&](const std::pair<int, int>& q) { return q.first == n; }))) continue;
		if (n == now && d.lo == d.hi) continue;
		if (std::find(d.wears.begin(), d.wears.end(), it->def().wear) != d.wears.end() || d.stat == Stat::FloorHeal || d.stat == Stat::Greed || d.stat == Stat::Haste || d.stat == Stat::Cooldown) l.push_back(n);
	}
	l = r.shuffle(l); if (l.size() > 3) l.resize(3);
	turn = {id, line, {}};
	for (const int i : l)
	{
		const PowerDef& d = powerDefs()[static_cast<size_t>(i)]; const auto& now = it->powers[static_cast<size_t>(line)]; int n = r.range(d.lo, d.hi);
		if (i == now.first && n == now.second) n = n < d.hi ? n + 1 : d.lo;
		turn.to.push_back({i, n});
	}
	return true;
}

bool Gear::choose(int i)
{
	if (!turn.id || i >= static_cast<int>(turn.to.size())) return false;
	for (Item& it : items) if (it.id == turn.id) { it.turned++; if (i >= 0) it.powers[static_cast<size_t>(turn.line)] = turn.to[static_cast<size_t>(i)]; }
	turn = {}; count();
	return true;
}

// ---------------------------------------------------------------- lagringen
// gear=<id> <hva> <sjeldenhet> <egenskap>:<mengde> ...   og   wear=<id> <helt> <plass>
// sold=<id> ...   er det samme for det som kan kjøpes tilbake, og turn=<id> <plass> <egenskap>:<mengde> ... er valget som venter
std::string Gear::write() const
{
	std::ostringstream o;
	o << "nextgear=" << next << "\n";
	auto line = [&](const char* k, const Item& i)
	{
		o << k << i.id << " " << i.def().id << " " << rarityDef(i.rarity).id;
		for (const auto& q : i.powers) o << " " << powerDefs()[static_cast<size_t>(q.first)].id << ":" << q.second;
		if (i.level) o << " level:" << i.level;
		if (i.turned) o << " turned:" << i.turned;
		o << i.extra << "\n";
	};
	for (const Item& i : items) line("gear=", i);
	for (const Item& i : sold) line("sold=", i);
	if (turn.id) { o << "turn=" << turn.id << " " << turn.line; for (const auto& q : turn.to) o << " " << powerDefs()[static_cast<size_t>(q.first)].id << ":" << q.second; o << "\n"; }
	for (int c = 0; c < HeroCount; c++) for (int s = 0; s < SpotCount; s++) if (const int id = on(static_cast<Cls>(c), static_cast<GearSpot>(s))) o << "wear=" << id << " " << classDef(static_cast<Cls>(c)).id << " " << spotDef(static_cast<GearSpot>(s)).id << "\n";
	return o.str();
}

bool Gear::read(const std::string& k, int n, const std::string& rest)
{
	if (k == "nextgear") { next = std::max(next, std::min(n, TopId)); return true; }
	std::istringstream in(rest); std::string a, b;
	auto power = [](const std::string& w, std::pair<int, int>& q)
	{
		const size_t c = w.find(':');
		for (size_t i = 0; c != std::string::npos && i < powerDefs().size(); i++) if (w.substr(0, c) == powerDefs()[i].id) { q = {static_cast<int>(i), clampi(std::atoi(w.c_str() + c + 1), 0, 100)}; return true; }
		return false;
	};
	if (k == "turn")
	{
		int l = -1; in >> l; Turn w{n, l, {}}; std::pair<int, int> q;
		for (std::string s; in >> s;) { if (!power(s, q)) return false; w.to.push_back(q); }
		if (n < 1 || l < 0 || w.to.empty() || w.to.size() > 3) return false;
		turn = w; return true;
	}
	in >> a >> b;
	if (k == "wear")
	{
		for (int c = 0; c < HeroCount; c++) for (int s = 0; s < SpotCount; s++)
			if (a == classDef(static_cast<Cls>(c)).id && b == spotDef(static_cast<GearSpot>(s)).id)
			{
				const Item* it = find(n); Cls who; GearSpot at_;
				if (!it || !fits(*it, static_cast<Cls>(c), static_cast<GearSpot>(s))) return false;
				if (!on(static_cast<Cls>(c), static_cast<GearSpot>(s)) && !wearer(n, who, at_)) wear(static_cast<Cls>(c), static_cast<GearSpot>(s), n);
				return true;
			}
		return false;
	}
	if (k == "gear" && n > 0 && n < TopId) next = std::max(next, n + 1); // også når gjenstanden er ukjent, så ingen ny får samme id
	Item it; it.id = n; it.base = -1; int grade = -1;
	for (size_t i = 0; i < baseDefs().size(); i++) if (a == baseDefs()[i].id) it.base = static_cast<int>(i);
	for (int i = 0; i < 4; i++) if (b == rarityDef(static_cast<Rarity>(i)).id) grade = i;
	if (it.base < 0 || grade < 0 || n < 1) { if (k == "gear") strange.insert(n); return false; }
	it.rarity = static_cast<Rarity>(grade);
	for (std::string w; in >> w;)
	{
		std::pair<int, int> q;
		if (w.compare(0, 6, "level:") == 0) it.level = clampi(std::atoi(w.c_str() + 6), 0, Item::MostLevel);
		else if (w.compare(0, 7, "turned:") == 0) it.turned = clampi(std::atoi(w.c_str() + 7), 0, 9999);
		else if (power(w, q)) it.powers.push_back(q);
		else it.extra += " " + w;
	}
	auto same = [&](const Item& o) { return o.base == it.base && o.rarity == it.rarity && o.powers == it.powers && o.level == it.level && o.turned == it.turned && o.extra == it.extra; };
	if (k == "sold") { if (sold.size() < MostSold && std::none_of(sold.begin(), sold.end(), [&](const Item& o) { return o.id == n && same(o); })) sold.push_back(it); return true; }
	const Item* had = find(n);
	if (had && same(*had)) return true; // samme linje to ganger er samme gjenstand
	if (had || n >= TopId) { if (std::none_of(spare.begin(), spare.end(), [&](const Item& o) { return o.id == n && same(o); })) spare.push_back(it); }
	else items.push_back(it);
	return true;
}

void Gear::finish()
{
	for (Item& i : spare) add(std::move(i));
	spare.clear();
	// Et valg som ikke hører til noe, skal ikke stenge for nye
	if (const Item* i = find(turn.id); !i || turn.line >= static_cast<int>(i->powers.size())) turn = {};
}

int Game::worth(Cls c, Stat s) const
{
	return std::min(Gear::most(s), save.tree(c).stat(s) + save.gear.stat(c, s));
}
}
