// THE GRAVE ROBBER: en liten tyv med en stor sekk. Han slår aldri. Ser han helten, løper han mot en portal, og hvert slag får ham til å miste noe.
#include "TowerCore.h"

namespace tower
{
namespace
{
/** Så nær må helten være før tyven ser ham, og så langt unna høres klirringen. */
constexpr double Sight = 6.5, Hearing = 13;
constexpr double Startle = .4, Flinch = .16, OpenTime = .6, LeapTime = .62, ShutTime = .35;
/** Portalen ligger så mange skritt unna, og åpner seg når han er så nær. */
constexpr int FarLeast = 15, FarMost = 26, OpenAt = 6;
/** Kommer han ikke videre på så lenge, tar han neste rute med makt. */
constexpr double Patience = .5;
constexpr int SackSouls = 9, HeartBack = 1;
const u32 Coin = hexColor("#f8dc72"), OldCoin = hexColor("#c28529");
}

/** Noen ganger er han i etasjen. Aldri bak den første døren eller hos en sjef. */
void Game::burgle()
{
	const FloorSpec& s = F.spec;
	if (s.hub || F.theme().boss || s.goal == Goal::Boss || (run.endless ? run.i < 3 : s.grade < 1)) return;
	Rng r{s.seed ^ 0x54595645u};
	if (r.next() >= .22) return;
	const int home = F.start_().room; std::vector<int> l;
	const std::vector<int> way_ = flood(F.cells, F.start);
	for (size_t n = 0; n < F.cells.size(); n++) { const Cell& c = F.cells[n]; if (c.isFree() && c.room >= 0 && c.room != home && c.room != F.horde && c.cage < 0 && !c.keep && way_[n] > 8) l.push_back(static_cast<int>(n)); }
	if (l.empty()) return;
	const Cell& c = F.cells[static_cast<size_t>(r.pick(l))];
	spawn(Foe::Tyv, c.i, c.j);
}

/** Velger hvor portalen skal være: langt nok unna til en jakt, og helst ikke forbi helten. */
bool Game::portalFor(const Actor& f, const Player& h)
{
	const int from = std::max(0, f.safe);
	const std::vector<int> near_ = flood(F.cells, from), mine = flood(F.cells, h.safe);
	std::vector<int> good, any; int most = 0;
	for (const int d : near_) most = std::max(most, d);
	for (size_t n = 0; n < F.cells.size(); n++)
	{
		const int d = near_[n]; const Cell& c = F.cells[n];
		if (d < std::min(FarLeast, most) || d > FarMost || c.keep || c.cage >= 0) continue;
		any.push_back(static_cast<int>(n));
		// Med ledig gulv rundt, så portalen ikke står halvt bak en vegg
		bool airy = c.room >= 0; for (const int m : {at(c.i + 1, c.j), at(c.i - 1, c.j), at(c.i, c.j + 1), at(c.i, c.j - 1)}) airy &= m >= 0 && F.cells[static_cast<size_t>(m)].isFree();
		if (airy && mine[n] > d) good.push_back(static_cast<int>(n));
	}
	const std::vector<int>& l = good.empty() ? any : good;
	if (l.empty()) return false;
	heist.cell = rng.pick(l); heist.way = flood(F.cells, heist.cell); heist.open = -1;
	return true;
}

/** Tyven i ett trinn. */
void Game::sneak(Actor& f, Player& h, double dt)
{
	Heist& q = heist;
	const double d = hyp(h.x - f.x, h.z - f.z);
	if ((q.jingle -= dt) <= 0) { q.jingle = f.st == St::Idle ? 2.2 : .55; if (d < Hearing) audio.play(Sfx::Jingle, near(f.x, f.z) * (1 - d / Hearing * .6)); }
	if (f.st == St::Idle)
	{
		if (d > Sight || barred(f.x, f.z, h.x, h.z)) return;
		for (double s = .5; s < d; s += .5) if (wallAt(f.x + (h.x - f.x) / d * s, f.z + (h.z - f.z) / d * s)) return;
		f.st = St::Chase;
	}
	if (q.run < 0) { q.run = 0; f.dir = std::atan2(h.x - f.x, h.z - f.z); f.show = Startle; meet(f); q.wasX = f.x; q.wasZ = f.z; }
	q.run += dt;
	if (q.leap >= 0)
	{
		// Han er i portalen, og kan ikke lenger stanses
		if ((q.leap += dt) < LeapTime) return;
		f.st = St::Dead; f.t = 0; q.gone = 0; tally("robber.escaped");
		say("The Grave Robber got away", "His sack was still full.");
		return;
	}
	if (f.show > 0) return;
	const int i = rnd(f.x), j = rnd(f.z), n = at(i, j);
	if (q.cell < 0 || n < 0 || q.way[static_cast<size_t>(n)] < 0 || !F.cells[static_cast<size_t>(q.cell)].isFree())
	{
		// En port kan ha stengt veien. Da finner han et nytt sted
		if ((q.think -= dt) > 0) return;
		q.think = .25; if (!portalFor(f, h)) return;
	}
	const int left = n < 0 ? 0 : std::max(0, q.way[static_cast<size_t>(n)]);
	const Cell& end = F.cells[static_cast<size_t>(q.cell)];
	if (left <= OpenAt && q.open < 0) { q.open = 0; audio.play(Sfx::Portal, near(end.i, end.j)); }
	if (hyp(f.x - end.i, f.z - end.j) < .3 && q.open >= OpenTime) { q.leap = 0; f.x = end.i; f.z = end.j; return; }
	// Neste rute på veien
	int to = q.cell, best = left;
	for (const int m : {at(i + 1, j), at(i - 1, j), at(i, j + 1), at(i, j - 1)}) if (m >= 0 && q.way[static_cast<size_t>(m)] >= 0 && q.way[static_cast<size_t>(m)] < best && F.cells[static_cast<size_t>(m)].isFree()) { best = q.way[static_cast<size_t>(m)]; to = m; }
	const double tx = to / GridN - f.x, tz = to % GridN - f.z, l = std::max(hyp(tx, tz), 1e-6), v = std::min(l, f.D->speed * dt * (lit(f) ? .7 : 1) * (f.cold > 0 ? f.chill : 1) * (1 + .15 * run.cursed(Curse::Swift)));
	if (f.stun > 0) { f.stun -= dt; return; }
	const double nx = f.x + tx / l * v, nz = f.z + tz / l * v;
	if (stand(nx, f.z, .2)) f.x = nx;
	if (stand(f.x, nz, .2)) f.z = nz;
	if (v > 1e-4) { f.dir += wrapAngle(std::atan2(tx, tz) - f.dir) * (1 - std::exp(-dt * 16)); f.walking = true; f.stride += v; }
	pass(f, tx / l, tz / l, v, dt, 0);
	if (hyp(f.x - q.wasX, f.z - q.wasZ) > .25) { q.wasX = f.x; q.wasZ = f.z; q.still = 0; }
	else if ((q.still += dt) > Patience && l > .3) { f.x = to / GridN; f.z = to % GridN; q.still = 0; }
	if (spark() < dt * 5) bits.push_back({f.x, f.y + .9, f.z, spark() - .5, 1, spark() - .5, .7, Coin, 1.2, false});
}

/** Et slag treffer: han rykker til og mister noe fra sekken. */
void Game::spill(Actor& f)
{
	f.stun = std::max(f.stun, Flinch); f.show = f.st == St::Idle || heist.run < 0 ? f.show : 0;
	for (int i = 0; i < 9; i++) { const double a = spark() * Tau, v = 1 + spark() * 2; bits.push_back({f.x, f.y + 1, f.z, std::sin(a) * v, 2 + spark() * 2, std::cos(a) * v, 1.1, i % 3 ? Coin : OldCoin, 1.4, false}); }
	const double a = rand() * Tau;
	souls.push_back({f.x + std::sin(a) * .4, f.z + std::cos(a) * .4, 0, false, false, true});
	earn(2, 0);
	audio.play(Sfx::Jingle, near(f.x, f.z));
}

/** Sekken sprekker. Bak dørene ligger det alltid gear i den. I The Endless Stair er sjansen som for en kiste. */
void Game::burstSack(Actor& f)
{
	for (int i = 0; i < 34; i++) { const double a = spark() * Tau, v = 1 + spark() * 4; bits.push_back({f.x, f.y + .8, f.z, std::sin(a) * v, 2 + spark() * 4, std::cos(a) * v, 1.6, i % 3 ? Coin : OldCoin, 1.5, false}); }
	for (int i = 0; i < SackSouls; i++) { const double a = i * Tau / SackSouls; souls.push_back({f.x + std::sin(a) * .7, f.z + std::cos(a) * .7, -i * .05, false, false, true}); }
	earn(12 + 6 * std::min(tier(), 8), 1); // mer enn en vanlig kiste, mindre enn en sjef
	if (!run.endless || luck.next() < .7 * scarce()) drop(f.x, f.z, Rarity::Rare);
	for (Player* h : standing()) heal(*h, HeartBack);
	heist.gone = 0; tally("robber.caught");
	kick(.3, .06); audio.play(Sfx::Sack, near(f.x, f.z));
	say("The sack bursts", "The Grave Robber will steal no more tonight.");
}

int Game::robberFrame(const Actor& f) const
{
	const Sheet& s = *f.sheet;
	if (f.st == St::Dead) return R.frame(s, "die", f.dir, clampi(fl((1 - f.t / .5) * 7), 0, 5));
	if (heist.leap >= 0) return R.frame(s, "atk", f.dir, clampi(fl(heist.leap / LeapTime * 8), 0, 7));
	if (f.show > 0) return R.frame(s, "hit", f.dir, 0);
	if (f.stun > 0) return R.frame(s, "hit", f.dir, f.stun > Flinch / 2 ? 0 : 1);
	if (f.walking) return R.frame(s, "walk", f.dir, fl(f.stride / 1.65 * 8) % 8);
	return R.frame(s, "idle", f.dir, fl(t * 2.4 + f.ph) % 4);
}

/** Portalen: et stående, virvlende hull med gullkant. */
void Game::drawPortal()
{
	if (heist.cell < 0 || heist.open < 0) return;
	const Cell& c = F.cells[static_cast<size_t>(heist.cell)];
	double k = clampd(heist.open / OpenTime, 0, 1); if (heist.gone >= 0) k *= clampd(1 - heist.gone / ShutTime, 0, 1);
	k = k * k * (3 - 2 * k); if (k <= .02) return;
	static const u32 Swirl[] = {hexColor("#120c2a"), hexColor("#2a1a5c"), hexColor("#4a34a0"), hexColor("#7a62d8"), hexColor("#b8a4ff")};
	R.ground(c.i, c.j, c.h, 1.6, [&](double a, double b, int X, int Y) { const double r = hyp(a, b); return Ink{Coin, r < 1.5 * k && R.dither(X, Y) < .55 * (1 - r / 1.6) ? 1 : 0}; });
	int X, Y; R.project(c.i, c.h + 1, c.j, X, Y);
	const double z = Renderer::depth(c.i, c.h, c.j) + .25, A = 19 * k, B = 33 * k;
	for (int b = -36; b <= 36; b++) for (int a = -22; a <= 22; a++)
	{
		const double an = std::atan2(b / B, a / A), r = hyp(a / A, b / B) + .05 * std::sin(an * 5 + t * 9) + .03 * std::sin(an * 9 - t * 13);
		if (r > 1.06) continue;
		R.pxz(X + a, Y + b, r > .98 ? OldCoin : r > .88 ? Coin : Swirl[clampi(fl((std::sin(an * 3 + r * 9 - t * 12) + 1) * 1.6 + r * 1.6), 0, 4)], z);
	}
	R.glow(c.i, c.h + 1, c.j, 34 * k, Swirl[3]);
}
}
