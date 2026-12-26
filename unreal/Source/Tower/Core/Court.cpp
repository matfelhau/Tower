// THE DROWNED QUEEN: sjefen i The Sunken Court. Hun får vannet til å stige i tre trinn, kaller de druknede opp av det, og svømmer under det.
// Når det er steget, går det en bølge utover hver gang hun kommer opp. Steinene i salen er alltid tørre, og der når hun deg bare med ankeret. Kulde fryser vannet: isen bærer deg, og hun kan ikke synke gjennom den.
// Alt varsles av kroppen hennes, av skyggen under vannet eller av ringer i vannet.
#include "TowerCore.h"

namespace tower
{
namespace
{
/** Vannet på hvert trinn: ankler, knær og livet. Gulvet i salen ligger på CourtFloor. Trinn null er når hun er slått. */
constexpr double Levels[] = {-.75, -.54, -.28, -.05};
constexpr double RiseSpeed = .26 / 1.3;
/** Hvor lenge det høyeste vannet står, og hvor lenge det er lavere før det stiger igjen. */
constexpr double HighTime = 15, LowTime = 12;
/** Så mye saktere går man i vann til anklene og i vann til livet. */
constexpr double Ankle = .94, Waist = .64;

constexpr double CallTime = 1.6, CallAt = .55, RingTime = .8, CallEvery = 17;
constexpr double SinkTime = .55, SwimTime = 1.3, SwimSpeed = 5, UpWarn = .55, UpTime = .3, UpR = 1.35, Deep = 4.6;
constexpr double AnchorWind = .8, SecondWind = .62, AnchorLong = 2.9, AnchorWide = .75, StuckTime = 1, FirstWait = .6, Wait = .7;
/** Er helten lenger unna enn dette, svømmer hun dit i stedet for å gå. */
constexpr double Far_ = 3.1;
constexpr double WaveSpeed = 4.4, WaveEnd = 7.5;
/** Så lenge blir hun oppe før hun kan dukke igjen. */ constexpr double Breath = 3.2;
constexpr int MostDrowned = 4, BlowsPerDive = 2;
constexpr double Up_ = 1.6; // så lenge ligger hun over ende når isen tvinger henne opp
double ease(double v) { v = clampd(v, 0, 1); return v * v * (3 - 2 * v); }
}

bool Game::iced(double x, double z) const { return std::any_of(court.ice.begin(), court.ice.end(), [&](const Ice& q) { return hyp(q.x - x, q.z - z) < q.r; }); }

/** Hvor fort man kommer fram der man står. */
double Game::wading(const Player& h) const { return F.spec.theme != Theme::Hoffet ? .55 : lerp(Ankle, Waist, clampd((water - h.y - .08) / .49, 0, 1)); }

/** Vannet, ringene og isen i ett trinn. */
void Game::tide(double dt)
{
	Court& c = court;
	const Actor* q = boss();
	if (q && c.on)
	{
		// Det høyeste vannet synker litt av seg selv, og kommer tilbake
		c.since += dt;
		if (c.called > 1 && c.since > (c.level > 2 ? HighTime : LowTime)) { c.level = c.level > 2 ? 2 : 3; c.since = 0; audio.play(Sfx::Rise); }
	}
	else if (!q) c.level = 0;
	const double goal = Levels[c.level];
	c.base += clampd(goal - c.base, -dt * RiseSpeed, dt * RiseSpeed);
	water = c.base + std::sin(ft * 1.4) * .008;
	for (Surge& w : c.waves)
	{
		w.r += dt * WaveSpeed;
		if (q) for (Player* h : standing()) if (std::fabs(hyp(h->x - w.x, h->z - w.z) - w.r) < .3 && groundH(h->x, h->z) < water - .02) hurt(*h, 1, q->D->name);
	}
	c.waves.erase(std::remove_if(c.waves.begin(), c.waves.end(), [](const Surge& w) { return w.r > WaveEnd; }), c.waves.end());
	for (Ice& i : c.ice) i.t -= dt;
	c.ice.erase(std::remove_if(c.ice.begin(), c.ice.end(), [](const Ice& i) { return i.t <= 0; }), c.ice.end());
	for (Ripple& r : c.rings)
	{
		r.t += dt;
		if (r.t < RingTime || r.done) continue;
		r.done = true;
		if (!q) continue;
		Actor& f = foes[static_cast<size_t>(spawn(Foe::Druknet, r.x, r.z, true))];
		f.y = CourtFloor - 1.6;
		splash(r.x, r.z, 16);
		audio.play(Sfx::Drowned, near(r.x, r.z));
	}
	c.rings.erase(std::remove_if(c.rings.begin(), c.rings.end(), [](const Ripple& r) { return r.t > RingTime + .5; }), c.rings.end());
}

void Game::splash(double x, double z, int n)
{
	for (int i = 0; i < n; i++)
	{
		const double a = spark() * Tau, s = 1 + spark() * 2;
		bits.push_back({x + std::sin(a) * .5, water, z + std::cos(a) * .5, std::sin(a) * s, 2.4 + spark() * 2.2, std::cos(a) * s, .55, hexColor(i % 3 ? "#8fe0d0" : "#dffcf4"), i % 4 ? 1. : 1.3, false});
	}
}

/** Fryser vannet i en sirkel. Er hun under isen, må hun opp. */
void Game::freeze(double x, double z, double r, double time)
{
	if (F.spec.theme != Theme::Hoffet || groundH(x, z) >= water) return;
	for (Ice& q : court.ice) if (hyp(q.x - x, q.z - z) < .6) { q.r = std::max(q.r, r); q.t = std::max(q.t, time); return; }
	court.ice.push_back({x, z, r, time});
}

/** Tre ringer viser hvor de druknede kommer opp. */
void Game::call(int n)
{
	const auto here = static_cast<int>(std::count_if(foes.begin(), foes.end(), [](const Actor& f) { return f.type == Foe::Druknet && f.alive(); }));
	std::vector<int> l;
	for (size_t k = 0; k < F.cells.size(); k++)
	{
		const Cell& c = F.cells[k];
		const Player& h = nearest(c.i, c.j);
		if (const double d = hyp(c.i - h.x, c.j - h.z); c.isFree() && c.h < 0 && d > 2.4 && d < 6 && !iced(c.i, c.j)) l.push_back(static_cast<int>(k));
	}
	for (int i = 0; i < std::min(n, MostDrowned - here) && !l.empty(); i++)
	{
		const Cell& c = F.cells[static_cast<size_t>(rng.pick(l))];
		if (std::any_of(court.rings.begin(), court.rings.end(), [&](const Ripple& r) { return hyp(r.x - c.i, r.z - c.j) < 1.5; })) continue;
		court.rings.push_back({static_cast<double>(c.i), static_cast<double>(c.j), -.12 * i, false});
	}
	audio.play(Sfx::Ripple);
}

/** Hun går, løfter vannet, slår med ankeret, eller synker og kommer opp et annet sted. */
void Game::queen(Actor& f, Player& h, double dt)
{
	Court& c = court;
	f.y = groundH(f.x, f.z);
	if (f.st == St::Idle) return;
	if (!c.on) { c.on = true; c.act = Court::Walk; c.wait = FirstWait; c.t = 0; f.under = false; f.st = St::Chase; }
	meet(f);
	const auto go = [&](Court::Act a) { c.act = a; c.t = 0; f.st = a == Court::Anchor ? St::Wind : a == Court::Stuck ? St::Rest : St::Chase; };
	const double dx = h.x - f.x, dz = h.z - f.z, d = std::max(hyp(dx, dz), .01), face = std::atan2(dx, dz), was = c.t;
	const auto turn = [&](double speed) { f.dir += wrapAngle(face - f.dir) * (1 - std::exp(-dt * speed)); };
	c.t += dt; c.wait -= dt; c.calling -= dt; c.breath -= dt;
	switch (c.act)
	{
	case Court::Walk:
	{
		turn(7);
		if (d > 1.5)
		{
			const double v = f.D->speed * (f.cold > 0 ? f.chill : 1) * (lit(f) ? .55 : 1) * dt, x = f.x, z = f.z;
			if (stand(f.x + dx / d * v, f.z, .3)) f.x += dx / d * v;
			if (stand(f.x, f.z + dz / d * v, .3)) f.z += dz / d * v;
			f.walking = true; f.stride += hyp(f.x - x, f.z - z);
		}
		if (c.wait > 0) break;
		const double left = static_cast<double>(f.hp) / f.max;
		if ((c.called == 0 && left < .67) || (c.called == 1 && left < .34)) { c.called++; c.level++; c.since = 0; c.calling = CallEvery; go(Court::Call); audio.play(Sfx::Rise); }
		else if (c.calling <= 0) { c.calling = CallEvery; go(Court::Call); }
		else if ((d > Far_ || c.blows >= BlowsPerDive) && c.breath <= 0 && f.y < water && !iced(f.x, f.z)) { c.blows = 0; go(Court::Sink); audio.play(Sfx::Dive, near(f.x, f.z)); }
		else if (d < AnchorLong * .85) { c.blows++; c.again = c.called > 0; f.t = f.wl = AnchorWind * (left < .34 ? .85 : 1); go(Court::Anchor); audio.play(Sfx::Lash, near(f.x, f.z) * .7); }
		break;
	}
	case Court::Call:
		turn(3);
		if (was < CallAt && c.t >= CallAt) { call(c.called > 0 ? 3 : 2); kick(.2, 0); }
		if (c.t >= CallTime) { go(Court::Walk); c.wait = Wait; }
		break;
	case Court::Anchor:
		if (c.t < f.wl * .55) turn(8);
		f.t = f.wl - c.t;
		if (f.t > 0) break;
		f.atk = 1;
		for (Player* q : standing())
		{
			const double a = q->x - f.x, b = q->z - f.z, along = a * std::sin(f.dir) + b * std::cos(f.dir), side = std::fabs(a * std::cos(f.dir) - b * std::sin(f.dir));
			if (along > -.3 && along < AnchorLong && side < AnchorWide) hurt(*q, 1, f.D->name);
		}
		for (double s = .8; s < AnchorLong; s += .7) smashAll(f.x + std::sin(f.dir) * s, f.z + std::cos(f.dir) * s, AnchorWide);
		burst(f.x + std::sin(f.dir) * 2, f.y + .15, f.z + std::cos(f.dir) * 2, hexColor("#a08a78"), 26, 5);
		splash(f.x + std::sin(f.dir) * 2, f.z + std::cos(f.dir) * 2, 14);
		audio.play(Sfx::Slam, near(f.x, f.z)); kick(.45, .04);
		// Når vannet har steget, slår hun to ganger på rad
		if (c.again) { c.again = false; f.t = f.wl = SecondWind; go(Court::Anchor); audio.play(Sfx::Lash, near(f.x, f.z) * .7); }
		else go(Court::Stuck);
		break;
	case Court::Stuck:
		if (c.t >= StuckTime + c.held) { c.held = 0; go(Court::Walk); c.wait = Wait * .6; }
		break;
	case Court::Sink:
		f.y -= Deep * ease((c.t - .15) / (SinkTime - .15));
		if (was < .3 && c.t >= .3) splash(f.x, f.z, 26);
		if (c.t >= SinkTime) { f.under = true; f.burn = 0; go(Court::Swim); }
		break;
	case Court::Swim:
	{
		// Skyggen kan ikke gli under steinene eller isen
		const double v = std::min(d, SwimSpeed * dt);
		const auto deep = [&](double x, double z) { return stand(x, z, .35) && groundH(x, z) < water - .02 && !iced(x, z); };
		if (deep(f.x + dx / d * v, f.z)) f.x += dx / d * v;
		if (deep(f.x, f.z + dz / d * v)) f.z += dz / d * v;
		f.dir = face; f.y = groundH(f.x, f.z) - Deep;
		if (c.t >= SwimTime || d < .4) { go(Court::Warn); audio.play(Sfx::Ripple, near(f.x, f.z)); }
		break;
	}
	case Court::Warn:
		f.y -= Deep;
		if (c.t < UpWarn) break;
		f.under = false; go(Court::Up);
		splash(f.x, f.z, 40); kick(.4, 0); audio.play(Sfx::Surface, near(f.x, f.z));
		if (c.called > 0) c.waves.push_back({f.x, f.z, UpR - .3}); // er vannet dypt nok, går det en bølge utover
		for (Player* q : standing()) if (hyp(q->x - f.x, q->z - f.z) < UpR && q->y < -.1) hurt(*q, 1, f.D->name);
		break;
	case Court::Up:
		turn(8); f.y -= Deep * (1 - ease(c.t / UpTime));
		if (c.t >= UpTime + .35) { go(Court::Walk); c.wait = .1; c.breath = Breath; }
		break;
	}
	if (f.under && iced(f.x, f.z))
	{
		// Isen tvinger henne opp, og hun blir liggende
		f.under = false; c.held = Up_ - StuckTime; go(Court::Stuck); splash(f.x, f.z, 30); audio.play(Sfx::Surface, near(f.x, f.z)); kick(.3, 0);
	}
}

int Game::queenFrame(const Actor& f) const
{
	const Sheet& s = *f.sheet; const Court& c = court;
	switch (c.act)
	{
	case Court::Call: return R.frame(s, "cast", f.dir, c.t < .4 ? fl(c.t / .13) : c.t < 1.3 ? 3 + fl(c.t * 6) % 3 : c.t < 1.45 ? 6 : 7);
	case Court::Anchor: return R.frame(s, "atk", f.dir, clampi(fl((1 - f.t / f.wl) * 4.6), 0, 3));
	case Court::Stuck: return R.frame(s, "atk", f.dir, c.t < .06 ? 4 : c.t < StuckTime + c.held - .25 ? 5 : c.t < StuckTime + c.held - .1 ? 6 : 7);
	case Court::Sink: return R.frame(s, "dive", f.dir, std::min(5, fl(c.t / SinkTime * 7)));
	case Court::Swim: case Court::Warn: return R.frame(s, "dive", f.dir, 5);
	case Court::Up: return R.frame(s, "dive", f.dir, clampi(5 - fl(c.t / (UpTime + .35) * 6), 0, 5));
	default: return f.walking ? R.frame(s, "walk", f.dir, fl(f.stride / 1.9 * 8) % 8) : R.frame(s, "idle", f.dir, fl(t * 3.2) % 4);
	}
}

/** Det som synes på vannflaten: ringene, skyggen hennes og isen. Bare der vannet ligger øverst, så figurer og steiner dekker. */
void Game::drawCourt()
{
	static const u32 Light = hexColor("#9fe8c8"), Mid = hexColor("#2f9a92"), Dark = hexColor("#03131b"), Dim = hexColor("#062c36");
	static const u32 Frost[] = {hexColor("#6fb8cc"), hexColor("#94d4e0"), hexColor("#b9e8ee"), hexColor("#effcff")};
	const Court& c = court;
	const Actor* q = boss();
	const bool waits = q && !c.on && !arriving();
	double shade = 0, warn = 0;
	if (q && (q->under || waits)) shade = 1;
	if (q && c.act == Court::Sink && c.on) shade = clampd((c.t - .3) / .25, 0, 1);
	if (q && c.act == Court::Warn && c.on) warn = c.t / UpWarn;
	if (q && c.act == Court::Up && c.on) shade = clampd(1 - c.t / UpTime, 0, 1);
	struct Loop { double x, z, r; int n; }; std::vector<Loop> loops;
	for (const Ripple& r : c.rings) if (r.t > 0) loops.push_back({r.x, r.z, .3 + std::fmod(r.t * 1.3, 1.), 3});
	if (warn > 0) loops.push_back({q->x, q->z, lerp(.4, UpR, warn), 2});
	if (q && !q->under && c.on && q->y > CourtFloor - .3 && q->y < water) loops.push_back({q->x, q->z, 1 + .1 * std::sin(t * 3), 1});
	for (const Player* h : standing()) if (h->y < water - .02) loops.push_back({h->x, h->z, .55 + .06 * std::sin(t * 5), 1});
	int ox, oy; R.project(0, 0, 0, ox, oy);
	/** Punktene på vannflaten mellom least og r fra (x, z). fn får avstanden langs x og z, og kvadratet av den samlede. */
	const auto surface = [&](double x, double z, double least, double r, auto fn)
	{
		const double top = Renderer::DY * water + .02, most = r * r, inner = least * least;
		const int X0 = ox + fl((x - z) * 24), Y0 = oy + fl((x + z) * 12 - water * Renderer::KY);
		for (int b = std::max(0, fl(Y0 - r * 17) - 1); b < std::min(R.VH, cei(Y0 + r * 17) + 2); b++)
		{
			const double s = (b - oy + .5 + water * Renderer::KY) / 12, off = (b - Y0) / (r * 17), half = r * 34 * std::sqrt(std::max(.02, 1 - off * off)) + 2, deep = Renderer::DX * s + top;
			for (int a = std::max(0, fl(X0 - half)); a < std::min(R.VW, cei(X0 + half) + 1); a++)
			{
				const size_t at_ = static_cast<size_t>(b * R.VW + a);
				const double d = (a - ox + .5) / 24, dx = (s + d) / 2 - x, dz = (s - d) / 2 - z, q2 = dx * dx + dz * dz;
				if (q2 <= most && q2 >= inner && R.ZB[at_] > deep) fn(dx, dz, q2, a - ox, b - oy, R.FB[at_]);
			}
		}
	};
	if (shade > 0) surface(q->x, q->z, 0, 1.75, [&](double a, double b, double q2, int X, int Y, u32& o)
	{
		const double v = std::sqrt(q2) / (1.05 * shade * (1 + .25 * warn)) + std::sin(a * 6 + t * 5) * .1 + std::sin(b * 7 - t * 4) * .1;
		if (v < .72) o = Dark; else if (v < 1 && ((X + Y) & 1)) o = Dim; else if (v > 1.18 && v < 1.27) o = warn > 0 ? Light : Mid;
	});
	for (const Loop& l : loops) for (int k = 0; k < l.n; k++) if (const double e = l.r - k * .38; e > 0) surface(l.x, l.z, std::max(0., e - .05), e + .05, [&](double, double, double, int, int, u32& o) { o = k ? Mid : Light; });
	for (const Surge& w : c.waves) surface(w.x, w.z, std::max(0., w.r - .6), w.r + .12, [&](double, double, double q2, int X, int Y, u32& o)
	{
		if (q2 > (w.r - .06) * (w.r - .06)) o = Frost[3]; else if (q2 > (w.r - .3) * (w.r - .3)) o = Light; else if ((X + Y) & 1) o = Mid;
	});
	// Isen er flak rundt punkter som ligger spredt, ett i hver rute på 1,25
	constexpr double Scale = .8; constexpr int Side = 12;
	const auto spot = [](int a, int b, int k) { u32 v = static_cast<u32>(a) * 374761393u + static_cast<u32>(b) * 668265263u + static_cast<u32>(k) * 2246822519u; v = (v ^ v >> 13) * 1274126177u; return ((v ^ v >> 16) & 1023) / 1024.; };
	for (const Ice& i : c.ice)
	{
		const double r = i.r * std::min(1., i.t * 2);
		const int left = fl((i.x - r * 1.1) * Scale) - 1, back = fl((i.z - r * 1.1) * Scale) - 1;
		std::array<std::pair<double, double>, Side * Side> at_;
		for (int m = 0; m < Side; m++) for (int n = 0; n < Side; n++) at_[static_cast<size_t>(m * Side + n)] = {m + spot(left + m, back + n, 0), n + spot(left + m, back + n, 1)};
		surface(i.x, i.z, 0, r * 1.09, [&](double a, double b, double q2, int X, int Y, u32& o)
		{
			bool rim = false;
			if (q2 > r * r * .7) { const double e = std::atan2(a, b), v = std::sqrt(q2) + .06 * r * std::sin(e * 7) + .03 * r * std::sin(e * 17); if (v > r) return; rim = r - v < .1; }
			const double x = i.x + a, z = i.z + b, x1 = x * Scale - left, z1 = z * Scale - back; const int u = static_cast<int>(x1), w = static_cast<int>(z1); double b1 = 99, b2 = 99;
			for (int m = std::max(0, u - 1); m < std::min(Side, u + 2); m++) for (int n = std::max(0, w - 1); n < std::min(Side, w + 2); n++) { const auto& [c1, c2] = at_[static_cast<size_t>(m * Side + n)]; const double e = (x1 - c1) * (x1 - c1) + (z1 - c2) * (z1 - c2); if (e < b1) { b2 = b1; b1 = e; } else b2 = std::min(b2, e); }
			const double gap = std::sqrt(b2) - std::sqrt(b1);
			o = rim || gap < .045 ? Frost[3] : gap < .09 ? Frost[0] : Frost[clampi(fl(1 + .9 * std::sin(x * 1.7 + z * .6) + .5 * std::sin(z * 2.9) + R.dither(X, Y) * .8), 0, 2)];
		});
	}
}
}
