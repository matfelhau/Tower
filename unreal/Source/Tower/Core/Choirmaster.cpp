// THE CHOIRMASTER: sjefen i The Unlit Choir. Alt han og de tre sangerne gjør, skjer på et slag i musikken.
// Når hver stemme slår ut, står i Choir::hits (Audio.cpp). Her står det hva som skjer, og hvor lenge før det varsles.
// Et angrep slår bare ut når det er varslet, med lys på gulvet eller med kroppen, så kampen kan vinnes uten lyd.
#include "TowerCore.h"

namespace tower
{
namespace
{
/** Ett slag i sekunder. */
constexpr double OneBeat = Choir::Beat;
constexpr int Bar = 4;
/** Slag mellom varselet og angrepet. */
constexpr double RoseLead = 3, SoloRoseLead = 2, WaveLead = 1, BodyLead = 1.5;
constexpr double RoseR = 1.35, BlowR = 2.3, WaveSpeed = 4, WaveReach = 8.5, NoteSpeed = 4.4, NoteTurn = .3;
/** Så nær går han før han blir stående og dirigere. */
constexpr double Near = 1.7;
/** Så lenge står lyssøylen etter at et vindu har slått ut. */
constexpr double PillarTime = .2;
/** Er helten så nær, flyr det ingen noter, for de kunne ingen rukket å gå unna. */
constexpr double TooNear = 2.4;
/** En sanger som er frosset eller slått over ende så lenge, mister tonen sin. */
constexpr double Mute = .5;
constexpr const char* Colors[] = {"#ffd070", "#ff4a50", "#58f0b0", "#ffd070", "#ffd070"};

/** Det han synger når han er alene, i samme rekkefølge som slagene i Choir::hits(Choir::Alone). */
enum class Verse { Rose, Wave, Note, Blow, Rest };
constexpr Verse Solo[] = {Verse::Rose, Verse::Rest, Verse::Rose, Verse::Wave, Verse::Note, Verse::Rest, Verse::Note, Verse::Rose, Verse::Rest, Verse::Rose, Verse::Blow, Verse::Note, Verse::Rest, Verse::Rose};
constexpr size_t SoloCount = std::size(Solo);
double leadOf(Verse v) { return v == Verse::Rose ? SoloRoseLead : v == Verse::Wave || v == Verse::Blow ? BodyLead : 0; }

/** Kaller fn(nummer, slag) for hvert slag stemmen har mellom from og to, forskjøvet lead slag fram i tid. Alt er i slag fra begynnelsen av sangen. */
template <class Fn> void each(int voice, double lead, double from, double to, Fn fn)
{
	const std::vector<double>& l = Choir::hits(voice);
	for (int round = std::max(0, fl(from / Choir::Round)); round * Choir::Round <= to + lead; round++)
		for (size_t i = 0; i < l.size(); i++) if (const double h = l[i] + round * Choir::Round; h - lead > from && h - lead <= to) fn(i, h);
}
/** Legger lyset l til fargen c. */
u32 plus(u32 c, u32 l, double k)
{
	if (k <= 0) return c;
	u32 o = 0xff000000u;
	for (int b = 0; b < 24; b += 8) o |= static_cast<u32>(std::min(255, static_cast<int>((c >> b & 255) + (l >> b & 255) * k))) << b;
	return o;
}
}

Actor* Game::singer(int part)
{
	for (Actor& f : foes) if (f.part == part && f.alive()) return &f;
	return nullptr;
}
bool Game::solo() const { return song.alone >= 0 && song.time >= song.alone; }

/** Musikken i ett trinn: varslene først, så det som slår ut. */
void Game::sing(double dt)
{
	Actor* m = boss();
	if (!song.on)
	{
		if (!m || arriveT < 0 || arriving() || m->st == St::Idle) return;
		song.on = true;
	}
	else song.time += dt;
	audio.setPlace(song.time);
	unsigned mask = 0;
	for (int v = 0; v < Choir::Master; v++) if (singer(v)) mask |= 1u << v;
	if (m) mask |= 1u << (mask || !solo() ? Choir::Master : Choir::Alone);
	audio.setVoices(mask);
	const double from = song.done / OneBeat, to = song.time / OneBeat;
	song.done = song.time;
	if (!m || over > 0) { song.roses.clear(); return; }
	if (song.alone < 0 && !(mask & 7u)) song.alone = (std::floor(to / Bar) + 2) * Bar * OneBeat; // minst en hel takt til å puste i

	const auto awake = [&](int v) { Actor* f = singer(v); return f && f->stun < Mute ? f : nullptr; };
	each(Choir::Gold, RoseLead, from, to, [&](size_t, double h) { if (Actor* f = awake(Choir::Gold)) light(Choir::Gold, h * OneBeat, *f, 3); });
	each(Choir::Red, 0, from, to, [&](size_t, double h) { if (Actor* f = awake(Choir::Red); f && h >= WaveLead) wave(*f); });
	each(Choir::Green, 0, from, to, [&](size_t, double) { if (Actor* f = awake(Choir::Green)) notes(*f, 1); });
	if (song.alone < 0)
	{
		each(Choir::Master, BodyLead, from, to, [&](size_t, double) { raise(*m, Move::Hugg); });
		each(Choir::Master, 0, from, to, [&](size_t, double) { if (m->st == St::Wind) blow(*m); });
	}
	else for (size_t i = 0; i < SoloCount; i++)
	{
		const Verse v = Solo[i]; const double lead = leadOf(v), start = song.alone / OneBeat;
		if (lead > 0) each(Choir::Alone, lead, from, to, [&](size_t k, double h) { if (k % SoloCount != i || h - lead < start) return; if (v == Verse::Rose) light(Choir::Alone, h * OneBeat, *m, 1); else raise(*m, v == Verse::Wave ? Move::Bolge : Move::Hugg); });
		if (v != Verse::Rose) each(Choir::Alone, 0, from, to, [&](size_t k, double h)
		{
			if (k % SoloCount != i || h - lead < start) return;
			if (v == Verse::Rest) return;
			if (v == Verse::Note) notes(*m, 3); else if (m->st == St::Wind) { if (v == Verse::Wave) wave(*m); else blow(*m); }
		});
	}
	// Vinduene slår ut
	bool struck = false;
	for (const Rose& r : song.roses)
	{
		if (r.at > song.time) continue;
		struck = true;
		for (Player* h : standing()) if (hyp(h->x - r.x, h->z - r.z) < RoseR) hurt(*h, 1, foeDef(r.part == Choir::Gold ? Foe::Sanger : Foe::Kormester).name);
		smashAll(r.x, r.z, RoseR);
		burst(r.x, .2, r.z, hexColor("#fff4d0"), 14, 4);
		fx.push_back({false, r.x, .1, r.z, -1, 0, false, 0});
	}
	if (struck) audio.play(Sfx::Toll);
	song.roses.erase(std::remove_if(song.roses.begin(), song.roses.end(), [&](const Rose& r) { return r.at <= song.time; }), song.roses.end());
	for (Ring& r : rings) if (r.part >= 0 && r.r > WaveReach) r.gone = true;
}

/** Tenner n vinduer på gulvet: ett under helten, ett dit helten er på vei, og ett ved siden av. */
void Game::light(int part, double at_, const Actor& from, int n)
{
	for (Player* h : standing())
	{
		const double side = rand() * Tau;
		for (int i = 0; i < n; i++)
		{
			double x = h->x, z = h->z;
			if (i == 1) { const double v = hyp(h->vx, h->vz), a = v > .5 ? std::atan2(h->vx, h->vz) : std::atan2(from.x - h->x, from.z - h->z); x += std::sin(a) * 2.7; z += std::cos(a) * 2.7; }
			if (i == 2) { x += std::sin(side) * 3; z += std::cos(side) * 3; }
			if (const Cell* c = cellAt(x, z); !c || !c->isFree()) continue;
			song.roses.push_back({x, z, song.time, at_, part});
		}
	}
}

/** Noter mot helten, spredt som en vifte. */
void Game::notes(Actor& f, int n)
{
	const Player& h = nearest(f.x, f.z);
	if (hyp(h.x - f.x, h.z - f.z) < TooNear) return;
	const double a = std::atan2(h.x - f.x, h.z - f.z);
	Shot s{}; s.dmg = 1; s.why = f.D->name; s.life = 3; s.kind = 6;
	for (int i = 0; i < n; i++) { const double b = a + (i - (n - 1) / 2.) * NoteTurn; shoot(f.x + std::sin(b) * .5, f.z + std::cos(b) * .5, b, NoteSpeed, s); }
	audio.play(Sfx::Hex, near(f.x, f.z) * .6);
}

/** En bølge av lys ut fra den som synger. Man kaster seg gjennom den. */
void Game::wave(Actor& f)
{
	rings.push_back({f.x, f.z, .3, false, WaveSpeed, f.part < 0 ? static_cast<int>(Choir::Alone) : f.part});
	audio.play(Sfx::Toll, near(f.x, f.z));
	if (f.part < 0) { f.atk = 1; f.st = St::Chase; kick(.25, 0); }
}

/** Han kutter begge stokkene ned, og alt nær ham rister. */
void Game::blow(Actor& f)
{
	f.atk = 1; f.st = St::Chase;
	for (Player* h : standing()) if (hyp(h->x - f.x, h->z - f.z) < BlowR) hurt(*h, 1, f.D->name);
	burst(f.x + std::sin(f.dir) * .8, .15, f.z + std::cos(f.dir) * .8, hexColor("#ffd070"), 26, 5);
	audio.play(Sfx::Toll, near(f.x, f.z));
	kick(.4, 0);
}

/** Han løfter stokkene, og slår dem ned om BodyLead slag: rett ned rundt seg, eller som en bølge utover. */
void Game::raise(Actor& f, Move how) { f.st = St::Wind; f.move = how; f.t = f.wl = BodyLead * OneBeat; }

/** Hver sanger står på plassen sin. Dirigenten går mot helten mellom slagene. */
void Game::chorus(Actor& f, Player& h, double dt)
{
	f.stun = std::max(0., f.stun - dt);
	if (!song.on || !f.alive()) return;
	meet(f);
	const double dx = h.x - f.x, dz = h.z - f.z, d = std::max(hyp(dx, dz), .01);
	if (f.st == St::Idle || f.st == St::Rest) f.st = St::Chase;
	if (f.stun <= 0) f.dir += wrapAngle(std::atan2(dx, dz) - f.dir) * (1 - std::exp(-dt * (f.st == St::Wind ? 3 : 7)));
	if (f.part >= 0 || f.st == St::Wind || f.atk > 0 || d < Near) return;
	const double v = f.D->speed * (lit(f) ? .55 : 1) * (f.cold > 0 ? f.chill : 1) * (solo() ? 1.4 : 1) * dt;
	const double x = f.x, z = f.z;
	if (stand(f.x + dx / d * v, f.z, .3)) f.x += dx / d * v;
	if (stand(f.x, f.z + dz / d * v, .3)) f.z += dz / d * v;
	f.walking = true; f.stride += hyp(f.x - x, f.z - z);
}

/** En sanger er borte: angrepet i hennes farge stopper med en gang. */
void Game::hushed(const Actor& f)
{
	song.roses.erase(std::remove_if(song.roses.begin(), song.roses.end(), [&](const Rose& r) { return r.part == f.part; }), song.roses.end());
	for (Ring& r : rings) if (r.part == f.part) r.gone = true;
	if (f.part == Choir::Green) for (Shot& s : shots) if (s.kind == 6) { s.gone = true; burst(s.x, s.y, s.z, hexColor(Colors[Choir::Green]), 6, 2); }
	burst(f.x, f.y + 1, f.z, hexColor(Colors[f.part]), 30, 4);
}

/** Bildet av den som synger: dirigenten viser alltid hvilket slag musikken er på. */
int Game::songFrame(const Actor& f) const
{
	const Sheet& s = *f.sheet;
	const double beat = song.time / OneBeat;
	if (f.part >= 0) return R.frame(s, f.stun > 0 ? "idle" : "sing", f.dir, fl(beat * 2) % 8);
	if (f.st == St::Wind) return R.frame(s, "atk", f.dir, clampi(fl((1 - f.t / f.wl) * 4.6), 0, 3));
	if (f.atk > 0) return R.frame(s, "atk", f.dir, 4 + fl((1 - f.atk) * 4));
	return R.frame(s, song.alone >= 0 ? "wail" : "conduct", f.dir, fl(beat * 2) % 8);
}

/** Alt lyset på gulvet. Det legges til etter mørket, så det synes overalt i salen. */
void Game::drawSong()
{
	const double now = song.time, beat = now / OneBeat, pulse = std::pow(1 - (beat - std::floor(beat)), 1.6);
	const u32 pale = hexColor("#fff4d0"), deep = hexColor("#ff8a30");
	int ox, oy; R.project(0, 0, 0, ox, oy);
	// Legger fargen l oppå gulvet. fn gir styrken i hvert punkt
	const auto shine = [&](double x, double z, double r, u32 l, auto fn)
	{
		R.ground(x, z, 0, r, [&](double a, double b, int X, int Y)
		{
			const double k = fn(a, b, X, Y);
			return k <= 0 ? Ink{} : Ink{plus(R.FB[static_cast<size_t>((Y + oy) * R.VW + X + ox)], l, k), 2};
		});
	};
	const auto steps = [&](double k, int X, int Y) { return std::floor(k * 6 + R.dither(X, Y) + .47) / 6; };

	for (Actor& f : foes) if (f.alive() && (f.part >= 0 || f.type == Foe::Kormester))
	{
		// Skinnet rundt den som synger slår med musikken, og trekker seg sammen slaget før hun slår ut
		const int v = f.part < 0 ? static_cast<int>(solo() ? Choir::Alone : Choir::Master) : f.part;
		const double left = Choir::next(v, now) / OneBeat, warn = f.part == Choir::Gold || f.part < 0 ? 0 : clampd(1 - left / WaveLead, 0, 1);
		const double r = (f.part < 0 ? 2.1 : 1.7) * (1 - .35 * warn), k = .28 + .3 * pulse + .6 * warn;
		const u32 c = hexColor(Colors[v]);
		shine(f.x, f.z, r, c, [&](double a, double b, int X, int Y) { const double q = 1 - hyp(a, b) / r; return q <= 0 ? 0 : steps(q * q * k * 1.6, X, Y); });
		// Der stokkene slår ned: en ring rundt ham som fylles mens han løfter dem. Før en bølge trekker ringen seg sammen i stedet
		if (f.type == Foe::Kormester && f.st == St::Wind)
		{
			const double w = clampd(1 - f.t / f.wl, 0, 1);
			if (f.move == Move::Bolge) shine(f.x, f.z, BlowR, c, [&](double a, double b, int, int) { const double q = std::fabs(hyp(a, b) - lerp(BlowR, .4, w)); return q < .09 ? .4 + .8 * w : 0; });
			else shine(f.x, f.z, BlowR, c, [&](double a, double b, int X, int Y) { const double q = hyp(a, b) / BlowR; return q > 1 ? 0 : q > .93 ? .3 + .6 * w : q < w ? steps(.16 + .24 * w, X, Y) : 0; });
		}
		// Figuren lyses opp av sitt eget lys
		int cx, cy; R.project(f.x, f.y, f.z, cx, cy);
		const double z0 = Renderer::depth(f.x, f.y, f.z), glow = .35 + .55 * std::min(1., k);
		for (int Y = std::max(0, cy - 110); Y < std::min(R.VH, cy + 12); Y++) for (int X = std::max(0, cx - 44); X < std::min(R.VW, cx + 45); X++)
		{
			const size_t at_ = static_cast<size_t>(Y * R.VW + X);
			const double up = std::max(0., (cy - Y) / Renderer::KY);
			if (std::fabs(R.ZB[at_] - (z0 + Renderer::DY * up)) > .75 || std::fabs(R.ZB[at_] - Renderer::DX * (Y - oy + .5) / 12) < .1) continue;
			R.FB[at_] = plus(plus(R.FB[at_], R.FB[at_], glow * (1 - .12 * up)), c, .06 * glow);
		}
	}
	for (const Rose& r : song.roses)
	{
		// Et rosevindu: ring, tolv blad og kjerne. Det blir sterkere for hvert slag
		const double s = clampd((now - r.lit) / std::max(.01, r.at - r.lit), 0, 1), on = std::min(1., (now - r.lit) * 8);
		const double k = on * (.5 + .7 * s + .25 * pulse);
		shine(r.x, r.z, RoseR, hexColor("#ffd070"), [&](double a, double b, int X, int Y)
		{
			const double q = hyp(a, b) / RoseR, v = std::atan2(a, b);
			if (q > 1) return 0.;
			if (std::fabs(q - .93) > .07 && (std::fabs(q - .4) < .035 || (q > .4 && std::fabs(std::sin(v * 6)) < .09 / q))) return 0.;
			return .9 * steps((q > .86 ? 1. : q > .4 ? .62 + .3 * std::cos(v * 12) : .95 * s) * k, X, Y);
		});
		shine(r.x, r.z, RoseR, deep, [&](double a, double b, int X, int Y) { const double q = hyp(a, b) / RoseR; return q < .4 || q > .86 || fl((std::atan2(a, b) + Tau / 2) / Tau * 12) & 1 ? 0. : steps(.35 * k, X, Y); });
	}
	for (const Ring& r : rings) if (r.part >= 0)
	{
		const double fade_ = clampd((WaveReach - r.r) / 2, 0, 1);
		const u32 c = hexColor(Colors[r.part]);
		shine(r.x, r.z, r.r + .1, c, [&](double a, double b, int X, int Y)
		{
			const double q = hyp(a, b) - r.r;
			return q > .06 || q < -1.5 ? 0. : (q > -.14 ? 1.25 : std::pow(1 + (q + .14) / 1.36, 2.2) * .7 * (std::sin(q * 21) > -.2 ? 1 : .55)) * steps(fade_, X, Y);
		});
		shine(r.x, r.z, r.r + .1, pale, [&](double a, double b, int, int) { const double q = hyp(a, b) - r.r; return q > 0 || q < -.07 ? 0. : .6 * fade_; });
	}
	// Lyssøylene når vinduene slår ut
	for (const Effect& e : fx)
	{
		if (e.boom || e.side) continue;
		const double left = clampd(1 - e.t / PillarTime, 0, 1);
		int cx, cy; R.project(e.x, 0, e.z, cx, cy);
		const double rx = RoseR * 24 * 1.386, ry = rx / 2;
		for (int X = std::max(0, cei(cx - rx)); X <= std::min(R.VW - 1, fl(cx + rx)); X++)
		{
			const double u = (X - cx) / rx, edge = 1 - std::fabs(u), foot = cy + ry * std::sqrt(std::max(0., 1 - u * u)), shade = std::fabs(std::sin(u * 7 + 1)) < .25 ? .55 : 1;
			const u32 c = std::fabs(u) < .4 ? pale : hexColor("#ffd070");
			for (int Y = 0; Y < std::min(R.VH, cei(foot)); Y++) { const size_t at_ = static_cast<size_t>(Y * R.VW + X); R.FB[at_] = plus(R.FB[at_], c, std::floor((.3 + .55 * edge) * (1 - clampd((cy - Y) / 150., 0, 1) * .85) * left * shade * 5 + R.dither(X - ox, Y - oy) + .47) / 5); }
		}
	}
	static const char* const Note[] = {"...###", "...#.#", "...#.#", "...#..", ".###..", "####..", "####..", ".##..."};
	for (const Shot& s : shots) if (s.kind == 6)
	{
		int X, Y; const double y = s.y + .12 * std::sin(now * 9 + s.dir);
		R.glow(s.x, y, s.z, 14, hexColor("#2fae86")); R.glow(s.x, y, s.z, 9, hexColor(Colors[Choir::Green]));
		R.project(s.x, y, s.z, X, Y);
		for (int pass = 0; pass < 2; pass++) for (int j = 0; j < 8; j++) for (int i = 0; i < 6; i++)
		{
			if (Note[j][i] != '#') continue;
			if (pass) { R.px(X - 3 + i, Y - 4 + j, j < 4 || i < 2 ? hexColor("#e8fff4") : hexColor(Colors[Choir::Green])); continue; }
			for (int u = -1; u < 2; u++) for (int v = -1; v < 2; v++) R.px(X - 3 + i + u, Y - 4 + j + v, hexColor("#06261c"));
		}
	}
}
}
