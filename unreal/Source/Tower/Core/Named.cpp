// THE NAMED DEAD: en vanlig fiende i stor utgave, med navn og to krefter. Vennene rundt den får litt av begge så lenge den lever.
// Hvert par av krefter har sin egen figur (tools/pixel/named.py). Navnet er laget av kreftene: Orrin the Burning Wall.
#include "TowerCore.h"

namespace tower
{
namespace
{
/** Så langt rekker hjelpen til vennene. */
constexpr double Bond = 9;
/** Sporet: så lenge brenner det, og så lenge tar det før det svir. */
constexpr double BlazeTime = 2.4, BlazeWarm = .4, BlazeReach = .45, BlazeGap = .4;
constexpr double RimeTime = 5.5, RimeSize = 2.9, RimeGrow = .55;
/** Kroken: hvor langt og fort den går, og hvor fort den drar. */
constexpr double ChainReach = 6.6, ChainSpeed = 15, HaulSpeed = 11, HaulEnd = 1.25;
constexpr double HookEvery = 5.5, RimeEvery = 8, CallEvery = 9;
constexpr int Calls = 2, CallMany = 2, Crowded = 14, ChestSouls = 8;
/** Så mange står den blant, regnet med seg selv. I en større flokk blir den for hard. */
constexpr int Followers = 4;
/** Så lenge henger en venns slag i helten. */
constexpr double StingTime = 1.6;
enum { HookDue, RimeDue, CallDue };
const u32 Fire2 = hexColor("#e0702c"), Steel = hexColor("#c4ccd2"), Iron = hexColor("#717a84"), Dark = hexColor("#15161c");

double soft(double k) { k = clampd(k, 0, 1); return k * k * (3 - 2 * k); }
/** Et fast, tilfeldig tall mellom 0 og 1 for et sted. */
double grain(double a, double b) { const double s = std::sin(a * 127.1 + b * 311.7) * 43758.5; return s - std::floor(s); }

/** Isen er lik hver gang, så sprekkene regnes bare ut én gang. what 0: avstanden til nærmeste sprekk, 1: hvor langt ut kanten går i denne retningen. */
double crack(double a, double b, int what)
{
	constexpr int Half = 96; constexpr double Fine = 32; // ruter per flis
	static const std::vector<std::array<float, 2>> Map = []
	{
		std::vector<std::array<float, 2>> m;
		for (int v = -Half; v < Half; v++) for (int u = -Half; u < Half; u++)
		{
			const double x = (u + .5) / Fine, z = (v + .5) / Fine, an = std::atan2(x, z); const int ix = fl(x * 1.6), iz = fl(z * 1.6);
			double first = 9, second = 9;
			for (int i = -1; i < 2; i++) for (int j = -1; j < 2; j++)
			{
				const double e = hyp(x * 1.6 - (ix + i + grain(ix + i, iz + j)), z * 1.6 - (iz + j + grain(iz + j, ix + i + 7)));
				if (e < first) { second = first; first = e; } else if (e < second) second = e;
			}
			m.push_back({static_cast<float>(second - first), static_cast<float>(.86 + .1 * std::sin(an * 5 + 1) + .05 * std::sin(an * 13))});
		}
		return m;
	}();
	return Map[static_cast<size_t>(clampi(fl(b * Fine) + Half, 0, Half * 2 - 1) * Half * 2 + clampi(fl(a * Fine) + Half, 0, Half * 2 - 1))][static_cast<size_t>(what)];
}
}

const MightDef& mightDef(Might q)
{
	static const MightDef D[] = {
		{"Burning", "Flame", "Leaves a burning trail", "Its friends light the floor when they fall", hexColor("#ff9a3c")},
		{"Unbroken", "Wall", "Shares its shield", "Its friends block one hit", hexColor("#f8c860")},
		{"Twofold", "Mirror", "Splits in two", "Its friends rise once more as wraiths", hexColor("#c07cf0")},
		{"Hungry", "Hook", "Drags you in", "Blows from its friends slow you", hexColor("#f0604a")},
		{"Frozen", "Winter", "Freezes the floor", "Blows from its friends chill you", hexColor("#7fe4f4")},
		{"Howling", "Horn", "Calls for help", "Its friends move faster", hexColor("#7fe8b0")}};
	return D[static_cast<int>(q)];
}

const NamedDef& namedDef(int i)
{
	using P = Might;
	static const NamedDef D[NamedCount] = {
		{"ildmur", "Orrin", Foe::Skjelett, P::Flame, P::Wall}, {"tofrost", "Edda", Foe::Skjelett, P::Mirror, P::Winter}, {"ildkrok", "Bram", Foe::Skjelett, P::Flame, P::Hook},
		{"murhorn", "Godric", Foe::Skjelett, P::Wall, P::Horn}, {"krokhorn", "Hale", Foe::Skjelett, P::Hook, P::Horn}, {"frostkrok", "Maeve", Foe::Gast, P::Winter, P::Hook},
		{"ildhorn", "Sorrel", Foe::Gast, P::Flame, P::Horn}, {"tokrok", "Wren", Foe::Gast, P::Mirror, P::Hook}, {"frosthorn", "Isolde", Foe::Gast, P::Winter, P::Horn},
		{"ildto", "Ansel", Foe::Gast, P::Flame, P::Mirror}, {"hornto", "Osric", Foe::Druknet, P::Horn, P::Mirror}, {"murkrok", "Tobias", Foe::Druknet, P::Wall, P::Hook},
		{"murfrost", "Agnes", Foe::Druknet, P::Wall, P::Winter}, {"ildfrost", "Merek", Foe::Druknet, P::Flame, P::Winter}, {"murto", "Ulric", Foe::Druknet, P::Wall, P::Mirror}};
	return D[clampi(i, 0, NamedCount - 1)];
}

std::string namedName(int i)
{
	const NamedDef& d = namedDef(i);
	return std::string(d.name) + " the " + mightDef(d.first).first + " " + mightDef(d.second).second;
}

/** Navnet på det som slo helten. */
std::string Game::called(const Actor& f) const { return f.named >= 0 ? namedName(f.named) : f.D->name; }

bool Game::owns(const Actor& f, Might q) const
{
	if (f.named < 0 || (f.twin && q == Might::Mirror)) return false; // speilbildet deler seg ikke igjen
	const NamedDef& d = namedDef(f.named);
	return d.first == q || d.second == q;
}

/** En venn av en levende navngitt som er våken og nær nok, har litt av kraften. */
bool Game::gifted(const Actor& f, Might q) const
{
	if (!roster.any || f.named >= 0 || f.type == Foe::Dukke || f.type == Foe::Tyv) return false;
	return std::any_of(foes.begin(), foes.end(), [&](const Actor& e) { return e.named >= 0 && e.alive() && e.st != St::Idle && owns(e, q) && hyp(e.x - f.x, e.z - f.z) < Bond; });
}

/** Kreftene et slag fra denne fienden setter igjen i helten. */
int Game::venom(const Actor& f) const { return (gifted(f, Might::Hook) ? Mired : 0) | (gifted(f, Might::Winter) ? Numb : 0); }

void Game::sting(Player& h, int what)
{
	if (what & Mired) h.mired = StingTime;
	if (what & Numb) h.numb = StingTime;
	if (what) burst(h.x, h.y + .6, h.z, mightDef(what & Mired ? Might::Hook : Might::Winter).color, 10, 2.5);
}

/** Hvor mye saktere helten går. Begge deler samtidig gjør ikke helten hjelpeløs. */
double Game::dragged(const Player& h) const { return std::max(.6, (h.mired > 0 ? .7 : 1) * (h.numb > 0 ? .78 : 1)); }
bool Game::slippery(double x, double z) const { return std::any_of(roster.rime.begin(), roster.rime.end(), [&](const Rime& q) { return hyp(q.x - x, q.z - z) < RimeSize * soft(q.t / RimeGrow) * .9; }); }

int Game::rouse(int which, double x, double z)
{
	const int i = spawn(namedDef(which).base, x, z);
	Actor& f = foes[static_cast<size_t>(i)];
	f.named = clampi(which, 0, NamedCount - 1); f.elite = true; f.sz = 1.65; f.reach = 1.75; f.trick = Trick::None;
	f.sheet = &assets.sheets.at(std::string("n_") + namedDef(which).id);
	f.hp = f.max = 14 + 4 * F.spec.grade + run.loop * 6 + stairLife(Foe::Vokter);
	f.due = {.1, 1.4, .3}; f.ward = owns(f, Might::Wall) ? 3 : 0; f.wakeX = f.x; f.wakeZ = f.z;
	roster.any = true;
	return i;
}

/** Bytter ut en vanlig fiende med en navngitt. Aldri bak den første døren, og høyst én i etasjen til man er langt oppe. */
void Game::christen()
{
	const FloorSpec& s = F.spec;
	const bool stair = run.endless;
	if (s.hub || F.theme().boss || s.goal == Goal::Boss || (stair ? run.i < 5 : s.grade < 1 || !run.i || s.road == Road::Gear)) return; // veien til gear har flere og sterkere fiender fra før
	Rng r{s.seed ^ 0x4e414d45u};
	const bool high = stair ? run.i >= 24 : s.grade > 1 && s.depth > 2 && run.loop > 0;
	int many = r.next() < (stair ? std::min(.6, .25 + run.i * .01) : .4);
	many += many && high && r.next() < .35;
	const int home = F.start_().room; int before = -1;
	for (; many > 0; many--)
	{
		// Den tar plassen til den som har flest venner rundt seg, men ikke midt i en stor flokk
		int best = -1, most = 0;
		for (size_t i = 0; i < foes.size(); i++)
		{
			const Actor& f = foes[i];
			const Cell* c = cellAt(f.x, f.z);
			const bool plain = f.type == Foe::Skjelett || f.type == Foe::Gast || f.type == Foe::Druknet || f.type == Foe::Bueskytter || f.type == Foe::Vakt;
			if (!plain || f.elite || f.named >= 0 || !c || c->room < 0 || c->room == home || c->room == before || c->cage >= 0) continue;
			const int near_ = static_cast<int>(std::count_if(foes.begin(), foes.end(), [&](const Actor& e) { return hyp(e.x - f.x, e.z - f.z) < 6; }));
			if (near_ > most && near_ <= Followers) { most = near_; best = static_cast<int>(i); }
		}
		if (best < 0) return;
		int which = fl(r.next() * NamedCount);
		if (std::any_of(foes.begin(), foes.end(), [&](const Actor& e) { return e.named == which; })) which = (which + 1) % NamedCount;
		const double x = foes[static_cast<size_t>(best)].x, z = foes[static_cast<size_t>(best)].z;
		before = cellAt(x, z)->room;
		foes.erase(foes.begin() + best);
		rouse(which, x, z);
	}
}

/** Bruker en av kreftene hvis det er tid for den. Da tar den sats som til et vanlig slag. */
bool Game::invoke(Actor& f, double d, double face)
{
	Move m; double wait;
	if (owns(f, Might::Hook) && f.due[HookDue] <= 0 && d > 2.1 && d < ChainReach - .6 && f.clear) { m = Move::Kast; wait = .75; f.due[HookDue] = HookEvery; }
	else if (owns(f, Might::Winter) && f.due[RimeDue] <= 0 && d < 4) { m = Move::Frys; wait = .85; f.due[RimeDue] = RimeEvery; }
	else if (owns(f, Might::Horn) && f.due[CallDue] <= 0 && f.calls < Calls && std::count_if(foes.begin(), foes.end(), [](const Actor& e) { return e.alive() && e.st != St::Idle; }) < Crowded) { m = Move::Rop; wait = .9; f.due[CallDue] = CallEvery; }
	else return false;
	f.move = m; f.st = St::Wind; f.t = f.wl = wait; f.dir = face;
	return true;
}

/** Kraften virker, i det satsen er over. */
void Game::unleash(Actor& f)
{
	switch (f.move)
	{
	case Move::Kast:
		roster.chains.push_back({f.x, f.z, f.dir, .5, 0, f.named, -1, false});
		f.t = 1; audio.play(Sfx::Lunge, near(f.x, f.z));
		break;
	case Move::Frys:
		roster.rime.push_back({f.x, f.z, 0});
		burst(f.x, .1, f.z, mightDef(Might::Winter).color, 40, 5); kick(.25, 0); audio.play(Sfx::Boom, near(f.x, f.z));
		break;
	case Move::Rop:
	{
		f.calls++; audio.play(Sfx::Wave, near(f.x, f.z)); kick(.2, 0);
		std::vector<int> l;
		for (size_t n = 0; n < F.cells.size(); n++) { const Cell& c = F.cells[n]; const double d = hyp(c.i - f.x, c.j - f.z); if (c.isFree() && d > 1.5 && d < 4.5 && hyp(c.i - p.x, c.j - p.z) > 1.8 && !barred(f.x, f.z, c.i, c.j)) l.push_back(static_cast<int>(n)); }
		for (int i = 0; i < CallMany && !l.empty(); i++) { const Cell& c = F.cells[static_cast<size_t>(rng.pick(l))]; roster.risers.push_back({F.spec.theme == Theme::Druknet ? Foe::Druknet : i ? Foe::Gast : Foe::Skjelett, static_cast<double>(c.i), static_cast<double>(c.j)}); }
		break;
	}
	default: break;
	}
}

/** Kroken på vei ut, og helten på vei inn. Den som dasher, går fri. */
void Game::haul(Chain& q, double dt)
{
	q.t += dt;
	const double sx = std::sin(q.dir), sz = std::cos(q.dir);
	if (q.hero >= 0)
	{
		Player& h = party[static_cast<size_t>(q.hero)];
		const double dx = q.x - h.x, dz = q.z - h.z, d = std::max(hyp(dx, dz), .01), v = HaulSpeed * dt;
		q.len = d; q.dir = std::atan2(-dx, -dz);
		const bool ok = d > HaulEnd && !h.down && h.dash <= 0 && q.t < 1.2 && stand(h.x + dx / d * v, h.z + dz / d * v);
		if (!ok) { q.gone = true; return; }
		h.x += dx / d * v; h.z += dz / d * v; h.vx = h.vz = 0;
		return;
	}
	q.len += ChainSpeed * dt;
	const double x = q.x + sx * q.len, z = q.z + sz * q.len;
	if (q.len > ChainReach || wallAt(x, z) || barred(q.x, q.z, x, z)) { q.gone = true; burst(x, .5, z, Iron, 6, 2); return; }
	for (Player* h : standing())
		if (hyp(h->x - x, h->z - z) < .5 && h->dash <= 0 && h->inv <= 0)
		{
			q.hero = who(*h); q.t = 0;
			burst(h->x, h->y + .9, h->z, mightDef(Might::Hook).color, 16, 3); kick(.3, .05); audio.play(Sfx::Block, near(h->x, h->z));
			return;
		}
}

/** Alt som hører til de navngitte, i ett trinn. */
void Game::named(double dt)
{
	for (int i = 0; i < heroes; i++) { Player& h = party[static_cast<size_t>(i)]; h.mired -= dt; h.numb -= dt; }
	if (!roster.any) return;
	std::vector<Actor> twins;
	for (Actor& f : foes)
	{
		if (!f.alive() || f.st == St::Idle || f.st == St::Rise) continue;
		if (f.named < 0) { if (!f.warded && gifted(f, Might::Wall)) { f.warded = true; f.ward = std::max(f.ward, 1); } continue; }
		for (double& q : f.due) q -= dt;
		if (owns(f, Might::Flame) && hyp(f.x - f.wakeX, f.z - f.wakeZ) > BlazeGap) { ablaze(f.wakeX, f.wakeZ, f.named); f.wakeX = f.x; f.wakeZ = f.z; }
		if (f.half || f.hp * 2 > f.max) continue;
		f.half = true;
		if (owns(f, Might::Wall)) { f.ward = std::max(f.ward, 2); audio.play(Sfx::Seal, near(f.x, f.z)); }
		if (owns(f, Might::Mirror))
		{
			// Var den midt i en kraft, prøver den igjen straks. Speilbildet er litt etter, så de to ikke slår i takt
			f.st = St::Rest; f.t = .7; for (double& q : f.due) q = std::min(q, .6);
			f.hp = (f.hp * 2 + 2) / 3; // to halve er farligere enn én hel, så begge tåler mindre
			Actor e = f; e.twin = true; e.t += .45; for (double& q : e.due) q += 1.6; e.burn = 0; e.ph += 1.7; e.kx = e.kz = 0;
			const double a = f.dir + (Tau / 2) / 2;
			for (const double s : {1.3, -1.3, .9, -.9}) if (stand(f.x + std::sin(a) * s, f.z + std::cos(a) * s, .2) && !barred(f.x, f.z, f.x + std::sin(a) * s, f.z + std::cos(a) * s)) { e.x += std::sin(a) * s; e.z += std::cos(a) * s; break; }
			e.wakeX = e.x; e.wakeZ = e.z; twins.push_back(e);
			burst(f.x, f.y + 1.2, f.z, mightDef(Might::Mirror).color, 44, 5); kick(.3, .06); audio.play(Sfx::Hex, near(f.x, f.z));
		}
	}
	foes.insert(foes.end(), twins.begin(), twins.end());
	const std::vector<Riser> risers = std::move(roster.risers); roster.risers.clear();
	for (const Riser& q : risers) if (foes.size() < 60) { Actor& f = foes[static_cast<size_t>(spawn(q.type, q.x, q.z, true))]; f.shade = true; }
	for (Blaze& q : roster.trail)
	{
		q.t += dt;
		if (q.t > BlazeWarm && q.t < BlazeTime - .3) for (Player* h : standing()) if (hyp(h->x - q.x, h->z - q.z) < BlazeReach) hurt(*h, 1, namedName(q.who));
	}
	for (Rime& q : roster.rime) q.t += dt;
	for (Chain& q : roster.chains) haul(q, dt);
	roster.trail.erase(std::remove_if(roster.trail.begin(), roster.trail.end(), [](const Blaze& q) { return q.t > BlazeTime; }), roster.trail.end());
	roster.rime.erase(std::remove_if(roster.rime.begin(), roster.rime.end(), [](const Rime& q) { return q.t > RimeTime; }), roster.rime.end());
	roster.chains.erase(std::remove_if(roster.chains.begin(), roster.chains.end(), [](const Chain& q) { return q.gone; }), roster.chains.end());
}

/** Tenner gulvet på ett sted, men ikke to ganger. */
void Game::ablaze(double x, double z, int by)
{
	if (roster.trail.size() >= 60 || !cellAt(x, z) || std::any_of(roster.trail.begin(), roster.trail.end(), [&](const Blaze& q) { return q.t < 1 && hyp(q.x - x, q.z - z) < .3; })) return;
	roster.trail.push_back({x, z, 0, by});
}

/** En fiende faller. Vennene bruker opp det de har fått, og den siste med navnet slipper en kiste. Svarer med om den er ferdig behandlet. */
bool Game::laid(Actor& f)
{
	if (f.named < 0)
	{
		if (gifted(f, Might::Flame)) for (const double a : {0., 2.1, 4.2}) ablaze(f.x + std::sin(a) * .35, f.z + std::cos(a) * .35, bearer(f, Might::Flame));
		if (gifted(f, Might::Mirror) && !f.shade && !f.D->fly) roster.risers.push_back({Foe::Gjenferd, f.x, f.z});
		return f.shade;
	}
	for (const Actor& e : foes) if (&e != &f && e.named == f.named && e.alive()) return true; // speilbildet står ennå
	const std::string id = namedDef(f.named).id;
	// Bare det som er dens eget: en annen navngitt kan fortsatt leve
	const auto own = [&](const auto& q) { return q.who == f.named; };
	for (const Blaze& q : roster.trail) if (own(q)) burst(q.x, .2, q.z, Fire2, 2, 1);
	roster.trail.erase(std::remove_if(roster.trail.begin(), roster.trail.end(), own), roster.trail.end());
	roster.chains.erase(std::remove_if(roster.chains.begin(), roster.chains.end(), own), roster.chains.end());
	tally("named"); tally("slain.named." + id);
	const Cell& c = F.cells[static_cast<size_t>(f.safe)];
	Pot chest{}; chest.kind = 3; chest.x = c.i; chest.z = c.j; chest.loot = ChestSouls; chest.rich = true; chest.glow = mightDef(namedDef(f.named).first).color;
	chest.shut = t + .5; // ellers åpner slaget som feller den, også kisten
	pots.push_back(chest);
	souls.push_back({static_cast<double>(c.i), static_cast<double>(c.j), 0, false, false});
	for (Player* h : standing()) heal(*h, 2);
	burst(f.x, 1.2, f.z, chest.glow, 60, 7); kick(.45, .12); audio.play(Sfx::Unnamed);
	say(namedName(f.named), "The name is laid to rest. Take its chest.");
	return true;
}

int Game::bearer(const Actor& f, Might q) const
{
	for (const Actor& e : foes) if (e.named >= 0 && e.alive() && owns(e, q) && hyp(e.x - f.x, e.z - f.z) < Bond) return e.named;
	return 0;
}

// ---------------------------------------------------------------- bildet
/** Arkene har færre bilder enn vanlige fiender: to i ro og fem i slaget. */
int Game::namedFrame(const Actor& f) const
{
	static const int After[] = {2, 3, 4, 4};
	const Sheet& s = *f.sheet;
	if (f.st == St::Dead) return R.frame(s, "die", f.dir, clampi(fl((1 - f.t / .5) * 7), 0, 5));
	if (f.st == St::Wind) return R.frame(s, "atk", f.dir, f.t / f.wl < .55 ? 1 : 0);
	if (f.atk > 0) return R.frame(s, "atk", f.dir, After[clampi(fl((1 - f.atk) * 4), 0, 3)]);
	if (f.walking) return R.frame(s, "walk", f.dir, fl(f.stride / 1.9 * 8 + f.ph) % 8);
	return R.frame(s, "idle", f.dir, fl((t + f.ph) * 2) % 2);
}

/** Svidd og frosset gulv, under figurene. */
void Game::drawNamedFloor()
{
	static const u32 Ash = hexColor("#1a0f0c"), Ice[] = {hexColor("#4d8fb0"), hexColor("#74b8cf"), hexColor("#a4dbe6"), hexColor("#e6fbff")};
	for (const Blaze& q : roster.trail) R.ground(q.x, q.z, groundH(q.x, q.z), .36, [&](double a, double b, int, int) { return hyp(a, b) < .24 + .1 * grain(std::floor(a * 9), std::floor(b * 9) + q.x) ? Ink{Ash, 1} : Ink{}; });
	for (const Rime& q : roster.rime)
	{
		const double r = RimeSize * soft(q.t / RimeGrow), left = clampd((RimeTime - q.t) / .9, 0, 1);
		R.ground(q.x, q.z, 0, r + .1, [&](double a, double b, int X, int Y)
		{
			const double d = hyp(a, b), k = crack(a, b, 1), edge = r * k;
			if (d > edge || left < R.dither(X, Y)) return Ink{};
			return Ink{crack(a, b, 0) < .06 ? Ice[3] : d > edge - .1 ? Ice[2] : Ice[clampi(fl(.9 + .9 * std::sin(a * 1.7 + b * .6)), 0, 1)], d > edge - .35 ? 1 : 2};
		});
	}
}

void Game::drawLink(double x0, double y0, double z0, double x1, double y1, double z1)
{
	const auto dot = [&](double x, double y, double z, double r, u32 rim, u32 core)
	{
		int X, Y; R.project(x, y, z, X, Y); const double d = Renderer::depth(x, y, z) - .2; const int q = cei(r);
		for (int b = -q; b <= q; b++) for (int a = -q; a <= q; a++) if (const double e = hyp(a, b); e <= r) R.pxz(X + a, Y + b, e < r * .55 ? core : rim, d);
	};
	const double dx = x1 - x0, dy = y1 - y0, dz = z1 - z0, l = std::max(hyp(dx, dz), .01), ex = dx / l, ez = dz / l; const int n = std::max(1, fl(l * 9));
	for (int i = 0; i <= n; i++) { const double k = static_cast<double>(i) / n; dot(x0 + dx * k, y0 + dy * k - .25 * std::sin((Tau / 2) * k), z0 + dz * k, i % 2 ? 1.6 : 1.1, Dark, i % 2 ? Steel : Iron); }
	for (int i = 0; i <= 14; i++) { const double w = i / 14. * 3.9, a = .2 * std::sin(w), b = .2 - .2 * std::cos(w); dot(x1 + ex * a + ez * b, y1, z1 + ez * a - ex * b, 2.4 - i * .1, hexColor("#3a4350"), hexColor("#e6fbff")); }
}

/** Flammene, kjettingen og båndet til vennene, over figurene. */
void Game::drawNamed()
{
	static const u32 Fire[] = {hexColor("#c23a14"), hexColor("#f0761e"), hexColor("#ffb63a"), hexColor("#ffe88a"), hexColor("#fffbe0")};
	for (size_t i = 0; i < roster.trail.size(); i++)
	{
		const Blaze& q = roster.trail[i]; const double k = std::min({1., q.t / BlazeWarm, (BlazeTime - q.t) / .4}), ph = q.x * 3 + q.z * 5, y = groundH(q.x, q.z);
		if (k <= 0) continue;
		int X, Y; R.project(q.x, y, q.z, X, Y); const double z = Renderer::depth(q.x, y, q.z) - .12, h = (12 + 5 * std::sin(t * 17 + ph)) * k, w = 4.6 * k;
		for (int b = -2; b <= fl(h); b++)
		{
			const double u = std::max(0., b / h), half = std::max(.4, w * std::pow(1 - u, .75) * (b < 0 ? .7 : 1)), lean = 2.4 * u * std::sin(t * 13 + ph + u * 3);
			for (int a = -6; a <= 6; a++) if (const double d = std::fabs(a - lean) / half; d <= 1) R.pxz(X + a, Y - b, Fire[clampi(4 - fl(d * 2.4 + u * 3.2), 0, 4)], z);
		}
		if (i % 3 == 0) R.glow(q.x, y + .2, q.z, 13 * k, Fire[1]);
	}
	for (const Chain& q : roster.chains) { const double x = q.x + std::sin(q.dir) * q.len, z = q.z + std::cos(q.dir) * q.len; drawLink(q.x, 1.5, q.z, x, q.hero >= 0 ? .95 : lerp(1.5, .8, q.len / ChainReach), z); }
	for (const Actor& f : foes)
	{
		if (f.named < 0 || !f.alive() || f.st == St::Idle) continue;
		if (f.st == St::Wind && f.move == Move::Kast) { const double a = t * 11, r = 1.05; drawLink(f.x, f.y + 2.2, f.z, f.x + std::sin(a) * r, f.y + 2.45, f.z + std::cos(a) * r); }
		if (f.st == St::Wind && f.move == Move::Frys) R.glow(f.x, .3, f.z, 26 * (1 - f.t / f.wl), mightDef(Might::Winter).color);
		// Gnister fra den navngitte til hver venn viser hvem som får hjelp
		const NamedDef& d = namedDef(f.named); int many = 0;
		for (const Actor& e : foes)
		{
			if (e.named >= 0 || !e.alive() || e.st == St::Idle || hyp(e.x - f.x, e.z - f.z) > Bond || ++many > 6) continue;
			for (int i = 0; i < 5; i++)
			{
				const double k = std::fmod(i / 5. + t * .55 + e.ph, 1), x = lerp(f.x, e.x, k), z = lerp(f.z, e.z, k), y = lerp(1.7, .9, k) + .4 * std::sin((Tau / 2) * k);
				int X, Y; R.project(x, y, z, X, Y); const u32 c = mightDef(i % 2 ? d.first : d.second).color;
				R.pxz(X, Y, c, Renderer::depth(x, y, z) - .1); R.pxz(X + 1, Y, mix(c, R.Ink0), Renderer::depth(x, y, z) - .1);
			}
		}
	}
}

/** Skiltet øverst med navnet, livet og kreftene. */
void Game::namedSign()
{
	if (!roster.any || cardT > 0 || (horde.wave && horde.wave != Horde::Done)) return;
	const Actor* f = nullptr; double least = 11;
	for (const Actor& e : foes) if (const double d = hyp(e.x - p.x, e.z - p.z); e.named >= 0 && e.alive() && e.st != St::Idle && d < least) { least = d; f = &e; }
	if (!f) return;
	const NamedDef& q = namedDef(f->named); const u32 c = mightDef(q.first).color; int hp = 0;
	for (const Actor& e : foes) if (e.named == f->named && e.alive()) hp += std::max(0, e.hp);
	const std::string a = namedName(f->named), b = std::string(mightDef(q.first).text) + "  +  " + mightDef(q.second).text;
	const int W = shownW(), M = tight() ? 12 : 16, size = tight() ? 1 : 2, wide = std::max(U.textWidth(a, size), U.textWidth(b)), w = wide + 32, x = (W - w) / 2, bar = size == 2 ? 31 : 19, h = bar + 25;
	U.rect(x - 2, M - 2, w + 4, h + 4, hexColor("#0b0610")); U.rect(x - 1, M - 1, w + 2, h + 2, c); U.rect(x, M, w, h, hexColor("#150f18"));
	U.text((W - U.textWidth(a, size)) / 2, M + 5, a, c, size, true);
	U.rect(x + 12, M + bar, w - 24, 5, hexColor("#3a1a20")); U.rect(x + 12, M + bar, rnd((w - 24) * clampd(static_cast<double>(hp) / f->max, 0, 1)), 5, hexColor("#d8322c"));
	U.text((W - U.textWidth(b)) / 2, M + bar + 10, b, hexColor("#f3e6c8"), 1, true);
}
}
