// KILLING SPREE: drep mange etter hverandre uten pause. Ti gir fart, tjuefem gir ild rundt deg, og femti gir alt. Stopper man opp, er det over.
#include "TowerCore.h"

namespace tower
{
namespace
{
/** Så lenge kan man vente mellom to drap, i sekunder. Først når rekken har et trinn, er klokken streng nok til å merkes. */
constexpr double Window = 4.5;
/** Trinnene: hvor mange drap, fart i prosent (både gange og slag), flere sjeler i prosent, og ekstra skade. fire er radien på ilden i ruter. */
struct Tier { int kills, speed, souls, dmg; double fire; Sfx sound; const char* name; const char* color; };
constexpr Tier Tiers[] = {
	{10, 15, 20, 0, 0, Sfx::Spree, "Killing Spree", "#f8c860"},
	{25, 25, 40, 0, 1.55, Sfx::Blaze, "Blazing Spree", "#ff9a3c"},
	{50, 40, 100, 1, 2.1, Sfx::Rampage, "Rampage", "#ff5030"}};
/** Ilden svir så ofte, i sekunder. */
constexpr double ScorchEvery = .5;
const u32 Pale = hexColor("#f4ead0");
}

int Game::spreeTier() const { int k = 0; while (k < 3 && spree.kills >= Tiers[k].kills) k++; return k; }
int Game::spreeSpeed(const Player& h) const { const int k = spreeTier(); return k && !h.guest ? Tiers[k - 1].speed : 0; }
int Game::spreeSouls() const { const int k = spreeTier(); return k ? Tiers[k - 1].souls : 0; }
int Game::spreeDmg() const { const int k = spreeTier(); return k ? Tiers[k - 1].dmg : 0; }

/** Et drap til i rekken. */
void Game::streak()
{
	const int was = spreeTier();
	spree.kills++; spree.left = Window; spree.pop = 1;
	tallyTop("best spree", spree.kills);
	const int now = spreeTier();
	if (now == was) return;
	const Tier& q = Tiers[now - 1];
	spree.rise = 1;
	audio.play(q.sound);
	kick(.12 * now, 0);
	burst(p.x, p.y + .8, p.z, hexColor(q.color), 20 + 14 * now, 5);
}

/** Klokken og ilden i ett trinn. */
void Game::spreeing(double dt)
{
	Streak& q = spree;
	q.pop = std::max(0., q.pop - dt * 5); q.rise = std::max(0., q.rise - dt * .8); q.gone = std::max(0., q.gone - dt);
	const int k = spreeTier();
	audio.setSpree(k ? (k + clampd((q.kills - Tiers[k - 1].kills) / 25., 0, 1)) / 4 : 0);
	if (!q.kills) return;
	if (over > 0 || p.down || (win <= 0 && (q.left -= dt) <= 0))
	{
		if (k) { q.last = q.kills; q.gone = 1.6; audio.play(Sfx::Cooled); }
		q.kills = 0;
		return;
	}
	const double r = k ? Tiers[k - 1].fire : 0;
	if (r <= 0) { q.burn = 0; return; }
	if (spark() < dt * 14) { const double a = spark() * Tau; bits.push_back({p.x + std::cos(a) * r * .8, p.y + .3, p.z + std::sin(a) * r * .8, 0, 1.6, 0, .5, hexColor(Tiers[k - 1].color), 1.2, true}); }
	if ((q.burn -= dt) > 0) return;
	q.burn = ScorchEvery;
	const double x = p.x, z = p.z;
	const double rock = shake, halt = stop; // ilden skal ikke riste bildet eller stanse tiden
	for (const size_t i : around(p, r)) echoDamage(foes[i], p, 1, x, z, .5); // stille treff: ingen hjerter, og de teller ikke som slag
	shake = rock; stop = halt;
}

/** Flammer i ring rundt helten. */
void Game::drawSpree()
{
	const int k = spreeTier();
	if (!k || Tiers[k - 1].fire <= 0 || p.down) return;
	const double r = Tiers[k - 1].fire * .8; const int n = k > 2 ? 14 : 10;
	for (int i = 0; i < n; i++)
	{
		const double a = i * Tau / n + t * 1.3, x = p.x + std::cos(a) * r, z = p.z + std::sin(a) * r;
		if (cellAt(x, z) && !wallAt(x, z)) R.flame(x, groundH(x, z) + .02, z, (k > 2 ? 1.5 : 1.15) * std::min(1., spree.left * 1.5), t, i, "fire");
	}
	const u32 c = hexColor(Tiers[k - 1].color);
	R.ground(p.x, p.z, p.y, r + .3, [&](double a, double b, int X, int Y) { const double d = hyp(a, b) / r; return Ink{c, d < 1.15 && .02 + d * .3 > R.dither(X, Y) ? 1 : 0}; });
}

/** Telleren øverst: tallet, navnet, tiden som er igjen, og hva det gir. */
void Game::spreeSign()
{
	if (!save.spree || cardT > 0) return; // skiltet med navnet på stedet går foran
	const int k = spreeTier(), W = shownW();
	int y = tight() ? 40 : 50;
	if (horde.wave && horde.wave != Horde::Done) y += 22;
	const auto mid = [&](int at_, const std::string& s, u32 c, int scale, bool fancy) { U.text((W - U.textWidth(s, scale)) / 2, at_, s, c, scale, true, fancy); };
	if (!k)
	{
		if (spree.gone > 0) mid(y, std::to_string(spree.last) + " slain in one spree", Pale, 1, false);
		return;
	}
	const Tier& q = Tiers[k - 1]; const u32 c = hexColor(q.color);
	mid(y - rnd(spree.pop * 4), std::to_string(spree.kills), spree.pop > .6 ? Pale : c, 4, false);
	mid(y + 44, q.name, c, 1, false);
	const int w = 120, x = (W - w) / 2;
	U.rect(x - 1, y + 61, w + 2, 6, hexColor("#0b080c")); U.rect(x, y + 62, w, 4, hexColor("#33262e")); U.rect(x, y + 62, rnd(w * clampd(spree.left / Window, 0, 1)), 4, c);
	if (spree.rise > 0) mid(y + 72, "+" + std::to_string(q.speed) + "% speed   +" + std::to_string(q.souls) + "% souls" + (q.dmg ? "   +" + std::to_string(q.dmg) + " damage" : ""), Pale, 1, false);
}
}
