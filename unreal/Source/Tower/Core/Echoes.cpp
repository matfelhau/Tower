// Echoes: kreftene man velger mellom etter en etasje, det de gjør i kampen, og skjermen der man velger.
// Alt som treffer mange på en gang, venter til echoes(), så en lang kjede av eksplosjoner aldri blir et kall inni et kall.
#include "Ui.h"

namespace tower
{
using namespace ink;
namespace
{
const u32 Fire0 = hexColor("#fff3c8"), Fire1 = hexColor("#ffb14d"), Fire2 = hexColor("#db5033"), BoneCol = hexColor("#e8d7ac");
constexpr double BurnTime = 1.4, ClawTime = .26, PealTime = .45, BlastTime = .3, StepTime = 1.8, ThrallTime = 14;
constexpr size_t MaxShots = 150, MaxScorch = 60, MaxClaws = 30, MaxDoubles = 5, MaxThralls = 6;
const char* const Roman[] = {"", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X"};
std::string roman(int n) { return n <= 10 ? Roman[n] : "x" + std::to_string(n); }
/** Teller opp, og svarer om det var gang nummer n. */
bool nth(int& count, int n) { if (++count < n) return false; count = 0; return true; }
}

const EchoDef& echoDef(Echo e)
{
	static const EchoDef D[EchoCount] = {
		{"ember", "e_ember", "Ember Heart", "Your hits set enemies on fire.", "The fire bites one more time."},
		{"pyre", "e_pyre", "Pyre", "Burning enemies explode when they die.", "The explosions reach further."},
		{"wildfire", "e_wild", "Wildfire", "Explosions set everything near them on fire.", "Fire jumps further on its own."},
		{"splinter", "e_splinter", "Splinter", "Enemies burst into bone shards when they die.", "Three more shards."},
		{"marrow", "e_marrow", "Marrow", "Every tenth kill makes you bigger and stronger.", "You grow more often."},
		{"choir", "e_choir", "Bone Choir", "Two skeletal hands strike when you strike.", "Two more hands."},
		{"hungry", "e_hungry", "Hungry Souls", "Souls you pick up fly at your enemies.", "Each soul strikes harder."},
		{"step", "e_step", "Echoing Step", "Your dash leaves a copy that attacks.", "The copy stays longer."},
		{"toll", "e_toll", "Last Toll", "Every tenth hit rings a bell that strikes everyone.", "The bell rings more often."}};
	return D[static_cast<size_t>(e)];
}

const FamilyDef& familyDef(Family k)
{
	static const FamilyDef D[FamilyCount] = {
		{"flame", "Flame", "e_helflame", "Hel Flame", "The ground burns where you walk.", hexColor("#ff8a34"), hexColor("#5c1a12"), hexColor("#24090c")},
		{"bone", "Bone", "e_helbone", "Hel Bone", "The dead rise on your side.", hexColor("#e0c998"), hexColor("#4a392f"), hexColor("#1c1416")},
		{"soul", "Soul", "e_helsoul", "Hel Soul", "Abilities are ready again when you kill.", hexColor("#56e0b8"), hexColor("#0d4a4c"), hexColor("#061c20")}};
	return D[static_cast<size_t>(k)];
}

// ---------------------------------------------------------------- i kampen
void Game::ignite(Actor& f, Player& h)
{
	if (!f.alive() || f.burn > 0 || f.type == Foe::Dukke) return;
	f.burn = BurnTime; f.fire = std::max(1, stat(h, Stat::Burn)); f.burnBy = who(h);
	f.embers = std::max(0, level(Echo::Ember) - 1); f.charred = true;
}

void Game::echoDamage(Actor& f, Player& h, int dmg, double x, double z, double knock)
{
	quiet++;
	hitFoe(f, h, dmg, f.x - x, f.z - z, knock);
	quiet--;
}

/** Hvert treff, også fra en annen Echo. */
void Game::echoHit(Actor& f, Player& h)
{
	if (h.guest) return;
	if (level(Echo::Ember)) ignite(f, h);
	const int toll = level(Echo::Toll);
	static const int Every[] = {10, 6, 4, 3};
	if (toll && !quiet && nth(run.tolls, Every[std::min(3, toll - 1)]))
	{
		peals.push_back({f.x, f.z, 9});
		audio.play(Sfx::Souls, near(f.x, f.z));
	}
}

void Game::echoKill(Actor& f, Player& h)
{
	if (win > 0) return; // når sjefen faller, faller alle, og da er kampen over
	if (const int n = level(Echo::Marrow))
	{
		static const int Every[] = {10, 5, 3, 2};
		if (nth(run.marrow, Every[std::min(3, n - 1)])) { run.grown += 1 + std::max(0, n - 4); burst(p.x, p.y + .8, p.z, BoneCol, 18, 3); audio.play(Sfx::Bones, .8); }
	}
	if (const int n = level(Echo::Pyre); n && f.burn > 0)
	{
		f.burn = 0;
		blasts.push_back({f.x, f.z, std::min(5., 1.7 + .5 * (n - 1)), .07, 1 + n / 3});
	}
	if (const int n = level(Echo::Splinter))
	{
		// Er luften full av splinter, blir de som kommer, hardere i stedet for flere
		const int all = 5 + 3 * (n - 1), many = std::min({all, 20, static_cast<int>(MaxShots - std::min(MaxShots, shots.size()))});
		const double a0 = rand() * Tau;
		for (int i = 0; i < many; i++)
		{
			Shot s{}; s.mine = s.echo = true; s.by = who(h); s.dmg = 1 + (all - many) / 10; s.knock = 2; s.life = .42; s.kind = 0;
			shoot(f.x, f.z, a0 + i * Tau / many, 10, s);
		}
	}
	if (run.hel(Family::Bone) && nth(run.raised, 4))
	{
		risen.push_back({f.x, f.z, h.dir, ThrallTime}); // de døde kan selv gi en ny, så den får plass først når alle har slått
		burst(f.x, f.y + .3, f.z, hexColor("#6af0d0"), 18, 3);
		audio.play(Sfx::Rise, near(f.x, f.z) * .6);
	}
	if (run.hel(Family::Soul)) for (int i = 0; i < heroes; i++) party[static_cast<size_t>(i)].cool.fill(0);
}

/** Beinhendene slår når helten slår. */
void Game::echoStrike(Player& h)
{
	const int hands = h.guest ? 0 : level(Echo::Choir) * 2;
	if (!hands) return;
	std::vector<size_t> l = around(h, 3.4);
	std::sort(l.begin(), l.end(), [&](size_t a, size_t b) { return hyp(foes[a].x - h.x, foes[a].z - h.z) < hyp(foes[b].x - h.x, foes[b].z - h.z); });
	const int n = std::min(hands, static_cast<int>(l.size()));
	for (int i = 0; i < n; i++)
	{
		Actor& f = foes[l[static_cast<size_t>(i)]];
		if (claws.size() < MaxClaws) claws.push_back({f.x, f.z, h.dir});
		// Er det flere hender enn fiender, slår noen av dem den samme
		echoDamage(f, h, hands / n + (i < hands % n), h.x, h.z, 3);
	}
}

void Game::echoDash(Player& h)
{
	const int n = h.guest ? 0 : level(Echo::Step);
	if (!n) return;
	if (doubles.size() >= MaxDoubles) doubles.erase(doubles.begin());
	doubles.push_back({h.cls, who(h), h.x, h.z, h.dir, std::min(12., StepTime * n)});
}

void Game::echoSoul(Player& h, double x, double z)
{
	const int n = h.guest ? 0 : level(Echo::Hungry);
	if (!n || shots.size() >= MaxShots) return;
	if (std::none_of(foes.begin(), foes.end(), [&](const Actor& f) { return f.alive() && f.type != Foe::Dukke && hyp(f.x - x, f.z - z) < 9; })) return;
	Shot s{}; s.mine = s.echo = true; s.by = who(h); s.dmg = n; s.knock = 3; s.life = 2.2; s.kind = 5;
	shoot(h.x, h.z, h.dir, 9, s);
}

void Game::echoes(double dt)
{
	// Eksplosjonene venter et øyeblikk, så en kjede ruller gjennom flokken
	for (size_t i = 0; i < blasts.size(); i++)
	{
		if (blasts[i].wait <= 0) { blasts[i].t += dt; continue; }
		if ((blasts[i].wait -= dt) > 0) continue;
		const Blast b = blasts[i]; // listen kan vokse under slagene
		burst(b.x, .6, b.z, Fire1, 14, 5); audio.play(Sfx::Flame, near(b.x, b.z) * .8);
		quiet++; kick(.08, 0); quiet--;
		smashAll(b.x, b.z, b.r);
		for (size_t k = 0; k < foes.size(); k++)
			if (Actor& f = foes[k]; f.alive() && hyp(f.x - b.x, f.z - b.z) < b.r) { echoDamage(f, p, b.dmg, b.x, b.z, 4); if (level(Echo::Wildfire)) ignite(f, p); }
	}
	blasts.erase(std::remove_if(blasts.begin(), blasts.end(), [](const Blast& b) { return b.t > BlastTime; }), blasts.end());

	for (size_t i = 0; i < peals.size(); i++)
	{
		if (peals[i].t <= 0)
		{
			const Peal q = peals[i];
			const int dmg = 1 + std::max(0, level(Echo::Toll) - 4);
			for (size_t k = 0; k < foes.size(); k++) if (Actor& f = foes[k]; f.alive() && f.st != St::Idle && f.type != Foe::Dukke && hyp(f.x - q.x, f.z - q.z) < q.r) echoDamage(f, p, dmg, q.x, q.z, 2);
		}
		peals[i].t += dt;
	}
	peals.erase(std::remove_if(peals.begin(), peals.end(), [](const Peal& q) { return q.t > PealTime; }), peals.end());

	if (run.hel(Family::Flame) && over <= 0)
		for (int i = 0; i < heroes; i++)
		{
			const Player& h = party[static_cast<size_t>(i)];
			if (h.down || h.guest || std::any_of(scorched.begin(), scorched.end(), [&](const Scorch& q) { return hyp(q.x - h.x, q.z - h.z) < .55 && q.t > 1; })) continue;
			if (scorched.size() >= MaxScorch) scorched.erase(scorched.begin());
			scorched.push_back({h.x, h.z, 2.8});
		}
	for (Scorch& q : scorched) q.t -= dt;
	scorched.erase(std::remove_if(scorched.begin(), scorched.end(), [](const Scorch& q) { return q.t <= 0; }), scorched.end());
	if ((jumpT -= dt) <= 0)
	{
		jumpT = .4;
		for (Actor& f : foes) if (f.alive() && !f.D->fly && std::any_of(scorched.begin(), scorched.end(), [&](const Scorch& q) { return hyp(q.x - f.x, q.z - f.z) < .7; })) ignite(f, p);
		if (const int n = level(Echo::Wildfire); n > 1)
		{
			// Bare de som brant fra før, smitter, så ilden går ett hopp om gangen
			std::vector<size_t> hot; for (size_t i = 0; i < foes.size(); i++) if (foes[i].alive() && foes[i].burn > 0) hot.push_back(i);
			for (const size_t i : hot)
			{
				Actor* to = nullptr; double least = std::min(5., .9 + .5 * n);
				for (Actor& f : foes) if (const double d = hyp(f.x - foes[i].x, f.z - foes[i].z); f.alive() && f.burn <= 0 && !f.charred && f.type != Foe::Dukke && d < least) { least = d; to = &f; }
				if (to) ignite(*to, p);
			}
		}
	}

	for (Claw& c : claws) c.t += dt;
	claws.erase(std::remove_if(claws.begin(), claws.end(), [](const Claw& c) { return c.t > ClawTime; }), claws.end());

	for (Double& c : doubles)
	{
		c.left -= dt; c.next -= dt; c.hit = std::max(0., c.hit - dt / .4);
		if (c.next > 0) continue;
		int best = -1; double least = 2.3;
		for (size_t i = 0; i < foes.size(); i++) if (const double d = hyp(foes[i].x - c.x, foes[i].z - c.z); foes[i].alive() && foes[i].st != St::Rise && d < least && !barred(c.x, c.z, foes[i].x, foes[i].z)) { least = d; best = static_cast<int>(i); }
		if (best < 0) continue;
		c.next = .5; c.hit = 1; c.dir = std::atan2(foes[static_cast<size_t>(best)].x - c.x, foes[static_cast<size_t>(best)].z - c.z);
		Player& h = party[static_cast<size_t>(c.by)];
		for (size_t i = 0; i < foes.size(); i++) if (hyp(foes[i].x - c.x, foes[i].z - c.z) < 2.3 && std::fabs(wrapAngle(std::atan2(foes[i].x - c.x, foes[i].z - c.z) - c.dir)) < 1) echoDamage(foes[i], h, 1 + level(Echo::Step) / 3, c.x, c.z, 3);
	}
	doubles.erase(std::remove_if(doubles.begin(), doubles.end(), [](const Double& c) { return c.left <= 0; }), doubles.end());

	for (Thrall& s : thralls)
	{
		s.left -= dt; s.cd -= dt; s.hit = std::max(0., s.hit - dt / .5); s.walking = false;
		int best = -1; double least = 7;
		for (size_t i = 0; i < foes.size(); i++) if (const double d = hyp(foes[i].x - s.x, foes[i].z - s.z); foes[i].alive() && foes[i].st != St::Rise && foes[i].type != Foe::Dukke && d < least && !barred(s.x, s.z, foes[i].x, foes[i].z)) { least = d; best = static_cast<int>(i); }
		double x = p.x - s.x, z = p.z - s.z, d = hyp(x, z), stay = 1.8;
		if (best >= 0) { x = foes[static_cast<size_t>(best)].x - s.x; z = foes[static_cast<size_t>(best)].z - s.z; d = least; stay = 1; }
		if (best >= 0 && d < 1.25)
		{
			s.dir = std::atan2(x, z);
			if (s.cd <= 0) { s.cd = .9; s.hit = 1; echoDamage(foes[static_cast<size_t>(best)], p, 1 + run.grown / 4, s.x, s.z, 3); }
		}
		else if (d > stay)
		{
			const double vx = x / d * 3.2 * dt, vz = z / d * 3.2 * dt;
			if (stand(s.x + vx, s.z)) s.x += vx;
			if (stand(s.x, s.z + vz)) s.z += vz;
			s.dir = std::atan2(x, z); s.walking = true; s.ph += dt * 8;
		}
	}
	thralls.erase(std::remove_if(thralls.begin(), thralls.end(), [](const Thrall& s) { return s.left <= 0; }), thralls.end());
	thralls.insert(thralls.end(), risen.begin(), risen.end()); risen.clear();
	if (thralls.size() > MaxThralls) thralls.erase(thralls.begin(), thralls.end() - static_cast<std::ptrdiff_t>(MaxThralls));
}

// ---------------------------------------------------------------- bildet
/** Det som ligger på gulvet, under figurene. */
void Game::drawEchoFloor()
{
	for (const Scorch& q : scorched)
	{
		const double k = std::min(1., q.t / .8);
		R.ground(q.x, q.z, groundH(q.x, q.z), .55, [&](double a, double b, int X, int Y)
		{
			const double d = hyp(a, b) / .55, v = (1 - d) * k * (.8 + .2 * std::sin(t * 9 + a * 11 + b * 7));
			return d > 1 ? Ink{} : Ink{v > .55 ? Fire1 : Fire2, v > R.dither(X, Y) * .9 ? 1 : 0};
		});
	}
	for (const Blast& b : blasts)
	{
		if (b.wait > 0) continue;
		const double k = b.t / BlastTime, r = b.r * (.35 + .65 * std::sqrt(k));
		R.ground(b.x, b.z, 0, r, [&](double a, double c, int X, int Y) { const double d = hyp(a, c) / r; return d > 1 ? Ink{} : d > .9 ? Ink{k < .5 ? Fire0 : Fire1, 2} : Ink{d > .6 ? Fire2 : Fire1, (1 - k) * d > R.dither(X, Y) * .7 ? 1 : 0}; });
	}
	for (const Peal& q : peals)
	{
		const double r = q.r * std::sqrt(q.t / PealTime);
		if (r > .2) R.ground(q.x, q.z, 0, r, [&](double a, double b, int, int) { const double d = r - hyp(a, b); return d < 0 || d > .3 ? Ink{} : Ink{hexColor(d < .1 ? "#d8fff0" : "#56e0b8"), d < .1 ? 2 : 1}; });
	}
}

void Game::drawEchoes()
{
	for (const Double& c : doubles)
	{
		const Sheet& s = assets.sheets.at(classDef(c.cls).id);
		if (c.left < .4 && fl(t * 20) % 2) continue;
		ActorStyle o; o.half = o.rim = hexColor("#56e0b8");
		R.actor(s, c.hit > 0 ? R.frame(s, "atk", c.dir, std::min(9, fl((1 - c.hit) * 10))) : R.frame(s, "idle", c.dir, fl(t * 4.5) % 6), c.x, groundH(c.x, c.z), c.z, o);
	}
	const Sheet& bones = assets.sheets.at("skjelett");
	for (const Thrall& s : thralls)
	{
		ActorStyle o; o.rim = hexColor("#6af0d0"); o.dissolve = s.left < .6 ? 1 - s.left / .6 : s.left > ThrallTime - .6 ? (s.left - ThrallTime + .6) / .6 : 0;
		R.actor(bones, s.hit > 0 ? R.frame(bones, "atk", s.dir, 4 + std::min(3, fl((1 - s.hit) * 4))) : s.walking ? R.frame(bones, "walk", s.dir, fl(s.ph) % 8) : R.frame(bones, "idle", s.dir, fl(t * 3.2) % 4), s.x, groundH(s.x, s.z), s.z, o);
	}
	// Hånden faller ovenfra, med fingrene spredt
	for (const Claw& c : claws)
	{
		const double k = std::min(1., c.t / .12), y = groundH(c.x, c.z) + 2.1 - 1.3 * k * k, z = Renderer::depth(c.x, y, c.z) - .8;
		if (c.t > .19 && fl(c.t * 60) % 2) continue;
		int X, Y; R.project(c.x, y, c.z, X, Y);
		const u32 light = hexColor("#fbf3d6"), dark = hexColor("#cdb388");
		auto bone = [&](int x0, int y0, int x1, int y1)
		{
			for (const auto& q : {std::pair<int, int>{-1, 0}, {1, 0}, {0, 1}, {0, -1}}) R.line(X + x0 + q.first, Y + y0 + q.second, X + x1 + q.first, Y + y1 + q.second, z + .01, [&](double) { return R.Ink0; });
			R.line(X + x0, Y + y0, X + x1, Y + y1, z, [&](double v) { return v < .2 || v > .8 ? light : dark; });
		};
		bone(-1, -22, -1, -9); bone(2, -22, 2, -9);
		for (int i = -2; i <= 2; i++) { const int wide = i * (k < 1 ? 4 : 3); bone(i * 2, -8, wide, -2); bone(wide, -2, wide - i, 5 - std::abs(i)); }
	}
}

// ---------------------------------------------------------------- valget
bool Game::useful(Echo e) const
{
	const bool burns = level(Echo::Ember) || skill(p, Stat::Burn);
	if (e == Echo::Pyre) return burns;
	if (e == Echo::Wildfire) return level(Echo::Pyre) || level(Echo::Wildfire) || p.cls == Cls::Wizard;
	return true;
}

void Game::offer(Gift g)
{
	// Frøet til etasjen avgjør, så samme runde gir samme valg
	const u32 seed = run.plan[static_cast<size_t>(run.i)].seed * 31u + static_cast<u32>(run.i) + 7u + static_cast<u32>(g) * 977u;
	Rng r(seed);
	std::vector<Echo> l;
	for (int i = 0; i < EchoCount; i++) if (useful(static_cast<Echo>(i))) l.push_back(static_cast<Echo>(i));
	l = r.shuffle(l);
	std::copy_n(l.begin(), offers.size(), offers.begin());
	gift = g; if (g == Gift::Bargain) curse_ = nextCurse(seed);
	mode = Mode::Echoes; focus = g == Gift::Three ? 0 : 1; chooseT = uiT; saveDirty = true;
}

void Game::gain(Echo e)
{
	const Family k = familyOf(e);
	const bool before = run.hel(k);
	run.echo[static_cast<size_t>(e)]++;
	const std::string id = std::string("echo.") + echoDef(e).id;
	tally("taken." + id); tallyFirst("first." + id); tallyTop("top." + id, level(e));
	static const Sfx One[] = {Sfx::Flame, Sfx::Bones, Sfx::Souls}, All[] = {Sfx::FlameAll, Sfx::BonesAll, Sfx::SoulsAll};
	const bool woke = !before && run.hel(k);
	if (woke) { const std::string hel = std::string("hel.") + familyDef(k).id; tally("woken." + hel); tallyFirst("first." + hel); }
	audio.play((woke ? All : One)[static_cast<size_t>(k)]);
}

Game::Cards Game::cards() const
{
	const int W = shownW(), H = shownH(); const bool s = tight();
	const int w = s ? 184 : 208, h = s ? 212 : gift == Gift::One ? 286 : 274, gap = s ? 16 : 30;
	return {w, h, gap, (W - w * 3 - gap * 2) / 2, s ? std::max(62, H / 2 - 118) : H / 2 - 154};
}

void Game::choosing()
{
	if (gift != Gift::One) { giftButtons(); return; }
	const Cards c = cards();
	buttons.clear();
	for (int i = 0; i < 3; i++) buttons.push_back({FirstEcho + i, c.x + i * (c.w + c.gap), c.y, c.w, c.h, echoDef(offers[static_cast<size_t>(i)]).name, 1});
	focus = clampi(focus, 0, 2);
	if (uiT - chooseT < .4) return; // så et siste slag ikke velger noe
	int over_ = -1;
	const int mx = mouseAtX(), my = mouseAtY();
	for (int i = 0; i < 3; i++) { const Button& b = buttons[static_cast<size_t>(i)]; if (hasMouse && mx >= b.x && my >= b.y - 10 && mx < b.x + b.w && my < b.y + b.h) over_ = i; }
	if (over_ >= 0 && over_ != focus && (in_.mouseMoved || in_.click)) { focus = over_; audio.play(Sfx::Click, .6); }
	for (int i = 0; i < 3; i++) if (in_.digit[static_cast<size_t>(i)]) { press(FirstEcho + i); return; }
	if ((in_.click && over_ >= 0) || in_.accept) { press(FirstEcho + focus); return; }
	const int d = in_.right - in_.left;
	if (d) { focus = (focus + d + 3) % 3; audio.play(Sfx::Click); }
}

/** Et lite merke for en Echo man har, med nivået i hjørnet. */
void Game::echoIcon(Echo e, int x, int y)
{
	const u32 c = familyDef(familyOf(e)).color;
	box(x, y, 28, 28, blend(c, Line, .45), blend(c, Ground, .86));
	pic(echoDef(e).icon, x + 2, y + 2);
	if (level(e) > 1) right(x + 27, y + 16, std::to_string(level(e)), Bright);
}

void Game::echoRow(int cx, int y)
{
	int n = 0; for (int i = 0; i < EchoCount; i++) n += run.echo[static_cast<size_t>(i)] > 0;
	for (const int q : run.curse) n += q > 0;
	if (!n) return;
	if (y + 50 < shownH()) middle(cx, y, "You carry", Dim); else y -= 14; // på en liten skjerm er ikonene nok
	int x = cx - (n * 34 - 6) / 2;
	for (int i = 0; i < EchoCount; i++) if (run.echo[static_cast<size_t>(i)]) { echoIcon(static_cast<Echo>(i), x, y + 20); x += 34; }
	for (int i = 0; i < CurseCount; i++) if (run.curse[static_cast<size_t>(i)]) { curseIcon(static_cast<Curse>(i), x, y + 20); x += 34; }
}

/** Det man har, under spill: en rad per familie. Svarer med hvor neste rad kan stå. */
int Game::echoStrip(int x, int y)
{
	for (int k = 0; k < FamilyCount; k++)
	{
		const bool whole_ = run.hel(static_cast<Family>(k)); int X = x; bool any = false;
		if (whole_) { const FamilyDef& K = familyDef(static_cast<Family>(k)); U.rect(x - 1, y - 1, 36, 36, Line); U.rect(x, y, 34, 34, K.color); U.rect(x + 2, y + 2, 30, 30, Line); U.rect(x + 3, y + 3, 28, 28, K.mid); pic(K.icon, x + 5, y + 5); X += 40; }
		for (int i = k * 3; i < k * 3 + 3; i++) if (run.echo[static_cast<size_t>(i)]) { echoIcon(static_cast<Echo>(i), X, y + (whole_ ? 3 : 0)); X += 33; any = true; }
		if (any) y += whole_ ? 40 : 34;
	}
	bool any = false;
	for (int i = 0; i < CurseCount; i++) if (run.curse[static_cast<size_t>(i)]) { curseIcon(static_cast<Curse>(i), x, y); x += 33; any = true; }
	if (any) y += 34;
	return y;
}

int Game::cardTop(const char* icon, const char* name, u32 c, u32 mid, u32 deep, int x, int y, int w, int h, bool on)
{
	const bool s = tight();
	if (on) for (int i = 4; i > 0; i--) { const int g = 4 + i * 2; U.rect(x - g, y - g, w + g * 2, h + g * 2, blend(c, Line, .62 + i * .08)); }
	U.rect(x - 4, y - 4, w + 8, h + 8, Line); U.rect(x - 3, y - 3, w + 6, h + 6, on ? Gold : Rust); U.rect(x - 1, y - 1, w + 2, h + 2, Line); U.rect(x, y, w, h, Ground);
	const int ah = s ? 72 : 128, aw = w - 16;
	U.rect(x + 8, y + 8, aw, ah, deep);
	for (int b = 0; b < ah; b += 2) for (int a = 0; a < aw; a += 2) { const double d = 1 - hyp((a - aw / 2.) / (aw * .62), (b - ah * .52) / (ah * .7)); if (d > .05 + R.dither(a / 2, b / 2)) U.rect(x + 8 + a, y + 8 + b, 2, 2, mid); }
	const u32 edge = on ? c : blend(c, Line, .45);
	U.rect(x + 8, y + 8, aw, 1, edge); U.rect(x + 8, y + 7 + ah, aw, 1, edge); U.rect(x + 8, y + 8, 1, ah, edge); U.rect(x + 7 + aw, y + 8, 1, ah, edge);
	for (const int a : {x - 6, x + w - 3}) for (const int b : {y - 6, y + h - 3}) { U.rect(a - 1, b - 1, 11, 11, Line); U.rect(a, b, 9, 9, on ? Gold : Edge); U.rect(a + 2, b + 2, 5, 5, Line); U.rect(a + 3, b + 3, 3, 3, c); }
	const int big = s ? 48 : 96; pic(std::string(icon) + "48", x + (w - big) / 2, y + 8 + (ah - big) / 2, big / 48);
	int ty = y + ah + (s ? 14 : 20);
	const int fits = U.textWidth(name, 2) <= w - 12 ? 2 : 1;
	U.text(x + (w - U.textWidth(name, fits)) / 2, ty + (fits > 1 ? 0 : 6), name, on ? Bright : Text, fits, true, on && fits > 1);
	ty += s ? 24 : 30;
	return ty;
}

void Game::echoCard(Echo e, int x, int y, int w, int h, bool on, int key)
{
	const bool s = tight();
	const EchoDef& D = echoDef(e); const Family k = familyOf(e); const FamilyDef& K = familyDef(k);
	const int own = level(e), first = static_cast<int>(k) * 3;
	if (on) y -= s ? 6 : 10;
	int ty = cardTop(D.icon, D.name, K.color, K.mid, K.deep, x, y, w, h, on);
	middle(x + w / 2, ty, std::string(K.name) + (own ? "  " + roman(own) + " > " + roman(own + 1) : ""), K.color);
	ty += s ? 17 : 22;
	for (const std::string& l : U.wrap(own ? D.again : D.first, w - 24)) { middle(x + w / 2, ty, l, Text); ty += s ? 14 : 17; }
	int have = 0; for (int i = first; i < first + 3; i++) have += run.echo[static_cast<size_t>(i)] > 0;
	if (!own && have == 2)
	{
		const int by = y + h - 42;
		U.rect(x + 1, by, w - 2, 41, blend(K.color, Ground, .78)); U.rect(x + 1, by, w - 2, 1, K.color);
		const int in = s ? 6 : 12; pic(K.icon, x + in, by + 8); U.text(x + in + 30, by + 6, std::string("Wakes ") + K.hel, K.color, 1, true); U.text(x + in + 30, by + 22, "You will have all three", Dim, 1, true);
	}
	else for (int i = 0; i < 3; i++)
	{
		const Echo q = static_cast<Echo>(first + i); const bool has_ = level(q) > 0, me = q == e; const int a = x + w / 2 - 30 + i * 22, by = y + h - 26;
		U.rect(a, by, 16, 16, Line); U.rect(a + 1, by + 1, 14, 14, has_ ? K.color : me ? Gold : hexColor("#3a2c40")); U.rect(a + 3, by + 3, 10, 10, has_ ? blend(K.color, Ground, .55) : hexColor("#130d17"));
		if (has_ || me) pic(std::string(echoDef(q).icon) + "14", a + 1, by + 1);
	}
	if (key) keycap(x + w / 2 - 6, y + h + (s ? 9 : 13), std::to_string(key));
}

void Game::echoScreen()
{
	if (gift != Gift::One) { giftScreen(); return; }
	const bool s = tight(); const Cards c = cards(); const int cx = shownW() / 2;
	R.dim(2);
	const int scale_ = s ? 2 : 3, ty = s ? 8 : c.y - 82;
	U.text(cx - U.textWidth("Choose an Echo", scale_) / 2, ty, "Choose an Echo", Bright, scale_, true, true);
	middle(cx, ty + (s ? 25 : 46), "Floor " + std::to_string(run.i + 1) + " cleared. It stays with you until you fall.", Dim);
	for (int n = 0; n < 4; n++) if (const int i = n == 3 ? focus : n; n == 3 || n != focus) echoCard(offers[static_cast<size_t>(i)], c.x + i * (c.w + c.gap), c.y, c.w, c.h, i == focus, i + 1);
	echoRow(cx, c.y + c.h + (s ? 28 : 54));
}
}
