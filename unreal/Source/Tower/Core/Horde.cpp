// THE HORDE: et rom som låser seg og fylles med svake fiender i tre bølger. Jo raskere det ryddes, jo bedre er kisten.
// Hvor rommet, portene og kisten er, bestemmes i Gen.cpp. Hvilken etasje i runden som får det, trekkes i planDoor.
#include "TowerCore.h"

namespace tower
{
namespace
{
/** Fiender per bølge. For hver runde i tårnet kommer det LoopMore flere. */
constexpr int Crowd[] = {14, 20, 26}, LoopMore = 4, MostAtOnce = 28;
/** En ny bølge venter til det er så få igjen av den forrige. */
constexpr int Few = 2;
/** Høyst så mange slår samtidig. Resten trenger seg på. */
constexpr int Strikers = 3;
/** Hver så mange fiender slipper en sjel. */
constexpr int SoulEvery = 8;
constexpr double GateTime = .35, FirstWait = .7, WaveWait = .5, RiseGap = .07;
/** Dør ingen på så lenge, er noe galt, og rommet åpnes. */
constexpr double GiveUp = 45;
/** Kistene: den som passer til tiden, i sekunder. */
struct Prize { double time; int souls; const char* name; const char* color; };
constexpr Prize Prizes[] = {{35, 12, "A golden chest", "#ffcf5a"}, {55, 8, "A silver chest", "#c8d4e4"}, {1e9, 4, "An iron chest", "#a08468"}};
const Prize& prizeFor(double time) { for (const Prize& q : Prizes) if (time < q.time) return q; return Prizes[2]; }

/** De som er mange og dør fort. Bare slike som går på gulvet, for de som flyr, kommer gjennom vegger. */
std::array<Foe, 2> crowdOf(Theme t)
{
	switch (t)
	{
	case Theme::Druknet: return {Foe::Druknet, Foe::Skjelett};
	default: return {Foe::Skjelett, Foe::Gast};
	}
}
}

/** Åpner eller stenger portene. */
void Game::bolt(bool shut)
{
	for (const Bars& b : F.gates)
	{
		for (const int n : b.tiles) F.cells[static_cast<size_t>(n)].solid = shut;
		burst(b.x, .3, b.z, hexColor("#8b7467"), 12, 2.5);
	}
	horde.gate = 0; horde.shut = shut;
	audio.play(shut ? Sfx::Seal : Sfx::Bars);
	field();
	look();
}

/** The Horde i ett trinn. */
void Game::hordes(double dt)
{
	Horde& q = horde;
	const auto inside = [&](double x, double z) { const Cell* c = cellAt(x, z); return c && c->room == F.horde; };
	q.gate += dt;
	if (q.wave == Horde::Done) return;
	if (!q.wave)
	{
		// Alle heltene må være godt innenfor
		if (leaving >= 0 || over > 0 || p.down) return;
		for (const Player* h : standing()) { if (!inside(h->x, h->z)) return; for (const Bars& b : F.gates) if (hyp(h->x - b.x, h->z - b.z) < 2.6) return; }
		q = Horde(); q.wave = 1; q.wait = FirstWait;
		bolt(true); kick(.35, 0);
		// Noen i åpningen skyves tilbake til gangen utenfor
		for (Actor& f : foes) for (const Bars& b : F.gates) if (f.alive() && !f.D->fly && std::max(std::fabs(f.x - b.x), std::fabs(f.z - b.z)) < 1.8)
		{
			double best = 1e9; int to = -1;
			for (size_t n = 0; n < F.cells.size(); n++) { const Cell& c = F.cells[n]; const double d = hyp(c.i - f.x, c.j - f.z); if (c.isFree() && c.room != F.horde && d < best) { best = d; to = static_cast<int>(n); } }
			if (to >= 0) { f.x = to / GridN; f.z = to % GridN; f.safe = to; }
		}
		audio.play(Sfx::Wave);
		say("The Horde", "Clear the room. The faster, the better the chest.");
		return;
	}
	q.time += dt; q.still += dt;
	int left = 0;
	for (const Actor& f : foes) left += f.horde && f.alive();
	if (q.still > GiveUp) { for (Actor& f : foes) if (f.horde && f.alive()) kill(f); q.coming = left = 0; q.wave = Horde::Waves; }
	if ((q.wait -= dt) > 0) return;
	if (q.coming < 0) q.coming = Crowd[q.wave - 1] + run.loop * LoopMore;
	if (q.coming > 0)
	{
		if (left >= MostAtOnce) return;
		std::vector<int> l;
		for (size_t n = 0; n < F.cells.size(); n++)
		{
			const Cell& c = F.cells[n];
			if (c.room != F.horde || !c.isFree()) continue;
			const double d = hyp(c.i - p.x, c.j - p.z);
			if (d > 3 && std::none_of(foes.begin(), foes.end(), [&](const Actor& f) { return f.alive() && hyp(f.x - c.i, f.z - c.j) < .8; })) l.push_back(static_cast<int>(n));
		}
		q.wait = RiseGap;
		if (l.empty()) return;
		const Cell& c = F.cells[static_cast<size_t>(rng.pick(l))];
		Actor& f = foes[static_cast<size_t>(spawn(crowdOf(F.spec.theme)[rand() < .35 ? 1 : 0], c.i, c.j, true))];
		f.horde = true; f.hp = f.max = rand() < .2 ? 2 : 1;
		q.coming--;
		return;
	}
	if (q.wave < Horde::Waves)
	{
		if (left > Few) return;
		q.wave++; q.coming = -1; q.wait = WaveWait; q.still = 0;
		audio.play(Sfx::Wave); kick(.2, 0);
		return;
	}
	if (left > 0) return;
	// Ryddet
	q.wave = Horde::Done;
	bolt(false);
	const Prize& w = prizeFor(q.time);
	Pot c = F.prize; c.loot = w.souls; c.glow = hexColor(w.color);
	pots.push_back(c);
	burst(c.x, .5, c.z, c.glow, 40, 5);
	R.addLight({c.x, 1.4, c.z, .9, 4, false});
	kick(.3, 0);
	audio.play(Sfx::Cleared);
	tally("hordes");
	char s[64]; std::snprintf(s, sizeof(s), "%s, for %d seconds.", w.name, fl(q.time));
	say("The room is clear", s);
}

/** En av flokken er død. De teller ikke mot målet for etasjen. */
void Game::thinned(const Actor& f)
{
	horde.still = 0;
	if (++horde.slain % SoulEvery == 0) souls.push_back({f.x, f.z, 0, false, false, true});
}

/** Så mange slår alt samtidig, så denne må vente på tur. */
bool Game::queued(const Actor& f) const
{
	return f.horde && std::count_if(foes.begin(), foes.end(), [](const Actor& e) { return e.horde && e.st == St::Wind; }) >= Strikers;
}

/** Portene henger over åpningene før det smeller. Kisten får et skinn på gulvet etter hvor god den er. */
void Game::drawHorde()
{
	static const char* const Name[] = {"port3", "port3_1", "port3_2", "port3_3", "port3aapen"};
	const int k = std::min(4, fl(horde.gate / GateTime * 5));
	for (const Bars& b : F.gates) R.moving((std::string(Name[horde.shut ? 4 - k : horde.wave ? k : 4]) + (b.fx ? "X" : "Z")).c_str(), b.x, 0, b.z);
}

void Game::drawGlow()
{
	for (const Pot& q : pots) if (q.glow && !q.gone) R.ground(q.x, q.z, groundH(q.x, q.z), 1.3, [&](double a, double b, int X, int Y) { return Ink{q.glow, 1 - hyp(a, b) / (1.15 + .1 * std::sin(t * 3)) > .1 + R.dither(X, Y) * .8 ? 1 : 0}; });
}

/** Skiltet øverst mens det står på. */
void Game::hordeSign()
{
	if (!horde.wave || horde.wave == Horde::Done || cardT > 0) return;
	const int W = shownW(), M = tight() ? 12 : 16, w = 210, x = (W - w) / 2, h = 46;
	U.rect(x - 2, M - 2, w + 4, h + 4, hexColor("#0b080c")); U.rect(x - 1, M - 1, w + 2, h + 2, hexColor("#8a5434")); U.rect(x, M, w, h, hexColor("#17121a"));
	const std::string a = "The Horde", b = "Wave " + std::to_string(horde.wave) + " of " + std::to_string(Horde::Waves), c = "Slain " + std::to_string(horde.slain);
	U.text((W - U.textWidth(a, 2)) / 2, M + 4, a, hexColor("#f8c860"), 2, true, true);
	const int wide = U.textWidth(b) + 18 + U.textWidth(c), l = (W - wide) / 2;
	U.text(l, M + 29, b, hexColor("#f4ead0"), 1, true); U.text(l + wide - U.textWidth(c), M + 29, c, hexColor("#f4ead0"), 1, true);
	// Hvor god kisten blir akkurat nå
	const Prize& q = prizeFor(horde.time); const double from = &q == Prizes ? 0 : (&q)[-1].time, to = std::min(q.time, 90.);
	U.rect(x, M + h - 3, rnd(w * clampd(1 - (horde.time - from) / (to - from), 0, 1)), 3, hexColor(q.color));
}
}
