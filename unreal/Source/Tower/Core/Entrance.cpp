// Sjefens entré. Dørene låses, kameraet glir bort til sjefen, sjefen gjør sitt, og navnet kommer på skjermen.
// Alt annet står stille imens. En ny sjef trenger bare en linje i Entrances.
#include "TowerCore.h"

namespace tower
{
namespace
{
/** Hele entréen varer så lenge, i sekunder. Har man møtt sjefen før, begynner den et stykke uti. */
constexpr double Length = 2, Shortcut = 1, SkipFrom = .15, NearBoss = 10, Settle = .8;
/** Tregheten når sjefen faller: hvor lenge, og hvor fort alt går. */
constexpr double SlowTime = .9, SlowPace = .25;

/** beats er når kroppen treffer gulvet, sound når lyden starter, og title når navnet kommer. */
struct Entrance { Foe who; const char* line; Sfx sfx; double sound, title; std::vector<double> beats; bool walks; };
const Entrance& entrance(Foe f)
{
	static const Entrance D[] = {
		{Foe::Klokkeren, "He never stopped ringing for the dead", Sfx::Ringer, .9, 1.0, {.9}, false},
		{Foe::Kormester, "The dead still sing for him", Sfx::Maestro, .1, 1.0, {.9}, false},
		{Foe::Dronning, "She took the sea down with her", Sfx::Queen, .1, 1.0, {}, false},
		{Foe::Vokter, "No key has ever left this hall", Sfx::Warden, .1, 1.15, {.1, .6, 1.1}, true}};
	for (const Entrance& e : D) if (e.who == f) return e;
	static const Entrance Plain{Foe::Dukke, "", Sfx::Roar, .3, .6, {}, false};
	return Plain;
}
}

/** Kalles når en etasje er lastet. */
void Game::expectBoss() { arriveT = F.theme().boss ? -1 : Length; arriveWait = Settle; slowT = 0; }

/** Ett trinn av entréen. Gir sant så lenge resten av spillet skal stå stille. */
bool Game::arrive(double dt)
{
	if (arriveT >= Length) return false;
	Actor* b = boss();
	if (!b) { arriveT = Length; return false; }
	const Entrance& e = entrance(b->type);
	if (arriveT < 0)
	{
		// Vent til helten er kommet inn, eller sjefen blir truffet
		arriveWait -= dt;
		if (!b->met && (arriveWait > 0 || hyp(b->x - p.x, b->z - p.z) > NearBoss)) return false;
		const auto it = save.stats.count.find(std::string("fights.boss.") + b->D->id);
		arriveT = arriveFrom = it != save.stats.count.end() && it->second > (b->met ? 1 : 0) ? Shortcut * .6 : 0;
		meet(*b);
		b->dir = std::atan2(p.x - b->x, p.z - b->z);
		cardT = 0; p.dash = 0; p.want = p.wantDash = 0;
		audio.play(Sfx::Seal);
		kick(.15, 0);
	}
	const double was = arriveT, now = arriveT += dt;
	const auto at_ = [&](double q) { return now >= q && (was < q || was == arriveFrom) && q >= arriveFrom - .11; };
	if (at_(e.sound)) audio.play(e.sfx);
	if (at_(e.title)) audio.play(Sfx::Herald);
	for (const double q : e.beats) if (at_(q))
	{
		kick(e.beats.size() > 1 ? .25 : .7, 0);
		burst(b->x + std::sin(b->dir) * .8, .15, b->z + std::cos(b->dir) * .8, hexColor("#a08a78"), e.beats.size() > 1 ? 16 : 60, e.beats.size() > 1 ? 3 : 7);
	}
	if (b->type == Foe::Dronning) { b->under = false; b->y = CourtFloor - 4.6 * clampd(1 - now / .8, 0, 1); if (at_(.3) || at_(1.1)) splash(b->x, b->z, 40); } // hun stiger opp av vannet
	if (now >= Length - (arriveFrom > 0 ? Length - arriveFrom - Shortcut : 0)) greet(*b);
	return true;
}

/** Entréen er over, og kampen begynner. */
void Game::greet(Actor& b)
{
	arriveT = Length; fight = run.time;
	b.st = St::Rest; b.t = .5;
	p.inv = std::max(p.inv, .4);
}

/** Et trykk hopper over entréen. Trykket skal ikke gjøre noe annet. */
void Game::skipArrival()
{
	if (!arriving()) return;
	const bool go = arriveT - arriveFrom > SkipFrom && (in_.click || in_.use || in_.accept || in_.dash || std::count(in_.cast.begin(), in_.cast.end(), true));
	in_.click = in_.use = in_.accept = in_.dash = false; in_.cast.fill(false);
	if (!go) return;
	in_.attack = in_.attackByMouse = false; pressed = Input();
	if (Actor* b = boss()) greet(*b);
}

/** Hvor fort tiden går. Bare et øyeblikk etter at sjefen er slått, går den sakte. */
double Game::pace(double dt)
{
	if (slowT <= 0) return dt;
	slowT -= dt; stop = std::min(stop, .02); // den korte stansen i et hardt slag ville vart i et helt sekund
	return dt * SlowPace;
}
void Game::slowDown() { slowT = SlowTime; }

/** Bildet av sjefen under entréen: klokken løftes og slås i gulvet, eller tunge skritt framover. */
int Game::arrivalFrame(const Actor& f) const
{
	const Sheet& s = *f.sheet; const Entrance& e = entrance(f.type);
	const double q = arriveT;
	if (e.walks && q < e.beats.back()) return R.frame(s, "walk", f.dir, fl(q * 8 + 4) % 8);
	if (!e.walks && !e.beats.empty())
	{
		const double hit = e.beats[0];
		if (q < hit) return R.frame(s, "atk", f.dir, clampi(fl((q - .25) / (hit - .25) * 4), 0, 3));
		if (q < hit + .6) return R.frame(s, "atk", f.dir, std::min(7, 4 + fl((q - hit) / .6 * 4)));
	}
	if (f.type == Foe::Dronning) return R.frame(s, q < .8 ? "dive" : "cast", f.dir, q < .8 ? 5 - std::min(4, fl(q * 5)) : q < 1.6 ? 3 + fl(q * 6) % 3 : 7);
	return R.frame(s, "idle", f.dir, fl(t * 3.2) % 4);
}

/** Den som går inn, kommer fra litt lenger bak. */
double Game::arrivalBack(const Actor& f) const
{
	const Entrance& e = entrance(f.type);
	return e.walks ? 1.3 * clampd(1 - arriveT / e.beats.back(), 0, 1) : 0;
}

/** Støtbølgen når klokken treffer gulvet. Den er bare til pynt og skader ingen. */
void Game::drawShock()
{
	const Actor* b = boss();
	if (!b) return;
	const Entrance& e = entrance(b->type);
	const bool big = e.beats.size() == 1;
	for (const double q : e.beats)
	{
		const double k = (arriveT - q) / (big ? .7 : .35);
		if (k < 0 || k > 1) continue;
		const double r = (big ? 4.5 : 1.6) * (1 - (1 - k) * (1 - k)), wide = big ? .22 * (1 - k) + .05 : .07;
		R.ground(b->x, b->z, 0, r + .1, [&](double x, double z, int X, int Y)
		{
			const double d = r - hyp(x, z);
			if (d < 0 || d > wide * 3 || (k > .6 && ((X + Y) & 1))) return Ink{};
			return d < wide ? Ink{hexColor(k < .45 ? "#ffb14d" : "#c8602c"), 2} : Ink{hexColor("#c8602c"), big && ((X + Y) & 1) ? 1 : 0};
		});
		if (big && k < .5) R.glow(b->x + std::sin(b->dir) * .8, .3, b->z + std::cos(b->dir) * .8, rnd(46 * (1 - k)), hexColor("#ff9040"));
	}
}

/** Svarte felt øverst og nederst, og navnet i gull. */
void Game::drawArrival()
{
	const Actor* b = boss();
	if (!b) return;
	const Entrance& e = entrance(b->type);
	const double q = arriveT - arriveFrom, in = clampd(q / .25, 0, 1), k = in * in * (3 - 2 * in);
	const int top = rnd(U.H * .08 * k), low = rnd(U.H * .2 * k);
	U.rect(0, 0, U.W, top, 0xff000000u | R.Ink0); U.rect(0, U.H - low, U.W, low, 0xff000000u | R.Ink0);
	if (arriveT < e.title) return;
	const auto center = [&](int y, const std::string& s, u32 c, int scale, bool title) { U.text((U.W - U.textWidth(s, scale)) / 2, y, s, c, scale, true, title); };
	const int y = U.H - low, late = rnd((1 - clampd((arriveT - e.title) / .12, 0, 1)) * 10);
	center(y + low / 2 - 40 + late, b->D->name, hexColor("#f8c860"), 4, true);
	if (arriveT > e.title + .15) center(y + low / 2 + 18, e.line, hexColor("#e8dcc0"), 1, false);
}
}
