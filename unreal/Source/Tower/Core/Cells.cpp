// THE ENDLESS CELLS: spakene, dørene som åpner seg, fangene, og vennen som blir med.
// Rommene står i Rooms.cpp, og hvem som sitter hvor, bestemmes i Gen.cpp.
#include "TowerCore.h"

namespace tower
{
namespace
{
/** Spaken går over på tre bilder, og først da begynner døren å gå. Tidene er de samme som i skissen, i sekunder. */
constexpr double LeverStep = .06, LeverTime = .18;
const double CellSteps[] = {.11, .19, .27}, PortSteps[] = {.16, .28, .38};
/** Fangen venter litt når døren er åpen, og går så ut. Først da ser man hvem det er. */
constexpr double OutTime = .25, WalkTime = .65, TalkRange = 4.2;

// Tonen er sporet: vennene ber om noe eller lover noe, fiendene vil ha deg nærmere
const char* const Kind[] = {"Free me. I can still fight.", "They took my name, not my courage.", "I know the way up. Let me help.", "Please. The guards come back at night."};
const char* const Cruel[] = {"Closer. Let me see you.", "I have waited so long for company.", "You smell warm.", "Open it. Open it. Open it."};
const char* const Thanks[] = {"Thank you. I am with you.", "Stay close. I will cover you."};
const char* const Taunt[] = {"Fool.", "At last."};
/** Dempet, så den ikke roper før man vet hvem det er. */
const u32 Pale = hexColor("#d8c8a8"), Warm = hexColor("#a8e0a0"), Angry = hexColor("#ff6a4a");
}

/** En venn slåss med sverd som Warrior eller bue som Hunter. */
Cls Game::guise(const Cage& c) const { return c.line % 2 ? Cls::Hunter : Cls::Warrior; }

/** Hvor langt fangen har gått fra plassen sin mot døren, fra 0 til 1. En fiende bak en jerndør og en skatt går ikke. */
static double walked(const Cage& c, const Bars& b, const Latch& q)
{
	return c.who == Inmate::Treasure || b.kind != Bars::Cell || !q.open ? 0 : clampd((q.t - LeverTime - CellSteps[2] - OutTime) / WalkTime, 0, 1);
}

bool Game::barred(double x0, double z0, double x1, double z1) const
{
	const int n = std::max(1, cei(hyp(x1 - x0, z1 - z0) / .2));
	for (size_t i = 0; i < F.bars.size(); i++)
	{
		if (latches[i].open) continue;
		for (int k = 0; k <= n; k++) { const int c = at(rnd(x0 + (x1 - x0) * k / n), rnd(z0 + (z1 - z0) * k / n)); if (std::find(F.bars[i].tiles.begin(), F.bars[i].tiles.end(), c) != F.bars[i].tiles.end()) return true; }
	}
	return false;
}

/** Det fangen sier bak gitteret. */
std::string Game::whisper(const Cage& c) const
{
	if (c.who == Inmate::Treasure) return "";
	if (F.bars[static_cast<size_t>(c.bars)].kind == Bars::Iron) return "Something heavy breathes behind the door.";
	if (c.mute) return "...";
	return (c.who == Inmate::Friend ? Kind : Cruel)[c.line % 4];
}

void Game::pull(int bars)
{
	Latch& l = latches[static_cast<size_t>(bars)];
	if (l.pulled) return;
	l.pulled = true; l.t = 0;
	tally("levers");
	const Cell& c = F.cells[static_cast<size_t>(F.bars[static_cast<size_t>(bars)].lever)];
	audio.play(Sfx::Lever, near(c.i, c.j));
}

/** Spakene og dørene i ett trinn. */
void Game::cells(double dt)
{
	const std::vector<Thing> l = things();
	reachFor(l);
	if (leaving >= 0 || over > 0 || p.down) close = -1;
	if (close >= 0)
	{
		const int i = l[static_cast<size_t>(close)].i;
		if (in_.use || (useBot && (botOpens || F.bars[static_cast<size_t>(i)].kind == Bars::Port))) { in_.use = false; pull(i); close = -1; }
	}
	const auto guards = [&](const Cell* c) { return c && c->room >= 0 && F.rooms[static_cast<size_t>(c->room)].def >= 0 && roomDefs()[static_cast<size_t>(F.rooms[static_cast<size_t>(c->room)].def)].kin == KinGuard ? c->room : -1; };
	if (const int room = alarmed ? -1 : guards(cellAt(p.x, p.z)); room >= 0)
		if (std::any_of(foes.begin(), foes.end(), [&](const Actor& f) { return f.alive() && guards(cellAt(f.x, f.z)) == room; })) { alarmed = true; audio.play(Sfx::Alarm, .8); }
	for (Speech& s : speech) s.t -= dt;
	speech.erase(std::remove_if(speech.begin(), speech.end(), [](const Speech& s) { return s.t <= 0; }), speech.end());
	for (size_t i = 0; i < latches.size(); i++)
	{
		Latch& q = latches[i];
		if (!q.pulled || q.freed) continue;
		const Bars& b = F.bars[i];
		const double was = q.t, done = LeverTime + (b.kind == Bars::Port ? PortSteps[2] : CellSteps[2]);
		q.t += dt;
		if (was < LeverTime && q.t >= LeverTime) audio.play(Sfx::Bars, near(b.x, b.z));
		if (!q.open && q.t >= done)
		{
			q.open = true;
			for (const int n : b.tiles) F.cells[static_cast<size_t>(n)].solid = false;
			field(); // alle finner den nye veien med en gang
			burst(b.x, .3, b.z, hexColor("#8b7467"), 12, 2.5);
			look();
		}
		const bool walks = b.cage >= 0 && b.kind == Bars::Cell && F.cages[static_cast<size_t>(b.cage)].who != Inmate::Treasure;
		if (q.open && q.t >= done + OutTime + (walks ? WalkTime : 0)) { q.freed = true; if (b.cage >= 0) release(b.cage); }
	}
}

/** Slipper ut den som sitter i cellen. */
void Game::release(int cage)
{
	const Cage& c = F.cages[static_cast<size_t>(cage)];
	const Bars& b = F.bars[static_cast<size_t>(c.bars)];
	const Cell& s = F.cells[static_cast<size_t>(c.spot)];
	const double dir = b.fx ? Tau / 4 : 0, k = walked(c, b, latches[static_cast<size_t>(c.bars)]), x = lerp(s.i, b.x, k), z = lerp(s.j, b.z, k);
	tally("cells");
	if (c.who == Inmate::Friend && heroes < static_cast<int>(party.size()))
	{
		Player& h = join(guise(c));
		h.guest = true; h.hp = h.max = 4; h.x = h.ox = x; h.z = h.oz = z; h.y = h.oy = s.h; h.safe = c.spot; h.dir = h.face = dir;
		field();
		speech.push_back({Thanks[c.line / 4 % 2], h.x, 2.1, h.z, 2.4, false});
		tally("friends freed");
		audio.play(Sfx::Friend, near(h.x, h.z));
	}
	else if (c.who == Inmate::Enemy)
	{
		Actor& f = foes[static_cast<size_t>(spawn(c.foe, x, z))];
		if (b.kind == Bars::Iron || c.line % 2) { f.elite = true; f.hp = f.max = f.max * 2 + 1; }
		f.st = St::Rest; f.t = FoeWait; f.dir = dir; f.show = c.foe == Foe::Falsk ? ShowTime : 0;
		speech.push_back({Taunt[c.line / 4 % 2], f.x, 2.2 * f.sz, f.z, FoeWait + .4, true});
		audio.play(Sfx::Fiend, near(f.x, f.z));
		kick(.2, 0);
	}
}

/** En venn styrer seg selv: går mot den nærmeste våkne fienden når det er fri bane, og følger ellers etter spilleren. */
void Game::ally(Player& h)
{
	h.ctl = Control();
	if (h.down) return;
	const ClassDef& C = classDef(h.cls);
	const Actor* foe_ = nullptr; double best = 8;
	// Vennen trenger .26 til hver side for å gå, men ser en fiende gjennom en litt smalere åpning
	const auto clear = [&](double x, double z, double r) { const double d = hyp(x - h.x, z - h.z); for (double s = .3; s < d; s += .3) if (!stand(h.x + (x - h.x) / d * s, h.z + (z - h.z) / d * s, r)) return false; return true; };
	for (const Actor& f : foes)
	{
		const double d = hyp(f.x - h.x, f.z - h.z);
		if (f.alive() && f.type != Foe::Dukke && f.st != St::Rise && f.st != St::Pile && (f.st != St::Idle || d < 4) && d < best && clear(f.x, f.z, .2)) { best = d; foe_ = &f; }
	}
	const Cell* c = cellAt(h.x, h.z);
	// Rett fram når det er fri bane, ellers til den naboruten som er nærmest målet
	const auto toward = [&](double x, double z, const std::vector<int>& steps, double& gx, double& gz)
	{
		gx = x; gz = z;
		if (!c || steps.empty() || clear(x, z, .26)) return;
		int least = steps[static_cast<size_t>(at(c->i, c->j))];
		for (const int m : {at(c->i + 1, c->j), at(c->i - 1, c->j), at(c->i, c->j + 1), at(c->i, c->j - 1)})
			if (m >= 0 && steps[static_cast<size_t>(m)] >= 0 && steps[static_cast<size_t>(m)] < least) { least = steps[static_cast<size_t>(m)]; gx = m / GridN; gz = m % GridN; }
	};
	const double away = hyp(p.x - h.x, p.z - h.z);
	if (foe_ && away < 10)
	{
		const double dx = (foe_->x - h.x) / std::max(best, .01), dz = (foe_->z - h.z) / std::max(best, .01), near_ = C.melee ? 1.4 : 5.5;
		h.ctl.aims = true; h.ctl.dir = std::atan2(dx, dz);
		h.ctl.attack = best < near_ + (C.melee ? .3 : 1);
		const double go = best > near_ ? 1 : !C.melee && best < 3 ? -.8 : 0;
		h.ctl.x = dx * go; h.ctl.z = dz * go;
		if (const Cell* e = go > 0 && !clear(foe_->x, foe_->z, .26) ? cellAt(foe_->x, foe_->z) : nullptr)
		{
			double gx, gz; toward(foe_->x, foe_->z, flood(F.cells, at(e->i, e->j)), gx, gz);
			const double l = std::max(hyp(gx - h.x, gz - h.z), .01);
			h.ctl.x = (gx - h.x) / l; h.ctl.z = (gz - h.z) / l;
		}
		// Et kast til siden når slaget er på vei
		if (foe_->st == St::Wind && foe_->t < .2 && best < foe_->reach + .3 && foe_->move == Move::Hugg && h.dcd <= -1.5) { h.ctl.dash = true; h.ctl.x = dz; h.ctl.z = -dx; h.ctl.attack = false; }
		return;
	}
	if (away < 2 || !c) return;
	double gx, gz; toward(p.x, p.z, paths[0], gx, gz);
	const double l = std::max(hyp(gx - h.x, gz - h.z), .01), k = std::min(1., away - 1.6);
	h.ctl.x = (gx - h.x) / l * k; h.ctl.z = (gz - h.z) / l * k;
}

/** Dørene, portene og spakene slik de står nå. */
void Game::drawBars()
{
	for (size_t i = 0; i < F.bars.size(); i++)
	{
		const Bars& b = F.bars[i]; const Latch& q = latches[i];
		static const char* const Lever[] = {"spak", "spak1", "spak2", "spakpaa"};
		const Cell& c = F.cells[static_cast<size_t>(b.lever)];
		R.moving(Lever[q.pulled ? std::min(3, 1 + fl(q.t / LeverStep)) : 0], c.i, c.h, c.j);
		const double t_ = q.pulled ? q.t - LeverTime : -1; const double* steps = b.kind == Bars::Port ? PortSteps : CellSteps;
		const int k = t_ < 0 ? 0 : t_ < steps[0] ? 1 : t_ < steps[1] ? 2 : t_ < steps[2] ? 3 : 4;
		static const char* const Name[3][5] = {{"celledor", "celledor1", "celledor2", "celledor3", "celleaapen"}, {"isolat", "isolat1", "isolat2", "isolat3", "isolataapen"}, {"port3", "port3_1", "port3_2", "port3_3", "port3aapen"}};
		R.moving((std::string(Name[b.kind][k]) + (b.fx ? "X" : "Z")).c_str(), b.x, 0, b.z);
	}
}

/** Fangene sitter bak gitteret, reiser seg når døren går opp, og går ut. Venn og fiende ser like ut helt til de er ute. Bak en jerndør ser man bare en mørk skikkelse. */
void Game::drawInmates()
{
	for (const Cage& c : F.cages)
	{
		const Bars& b = F.bars[static_cast<size_t>(c.bars)];
		if (c.who == Inmate::Treasure || latches[static_cast<size_t>(c.bars)].freed) continue;
		const Cell& s = F.cells[static_cast<size_t>(c.spot)];
		const double dir = b.fx ? Tau / 4 : 0;
		if (b.kind == Bars::Iron)
		{
			const Sheet& S = assets.sheets.at(foeDef(c.foe).id);
			ActorStyle o; o.dark = true;
			R.actor(S, R.frame(S, "idle", dir, fl(t * 3.2 + c.line) % 4), s.i, s.h, s.j, o);
			continue;
		}
		const Latch& q = latches[static_cast<size_t>(c.bars)];
		const double k = walked(c, b, q), x = lerp(s.i, b.x, k), z = lerp(s.j, b.z, k);
		const bool up = q.pulled && q.t > LeverTime;
		const Sheet& S = assets.sheets.at(up ? "prisonerfri" : "prisoner");
		R.shadow(x, z, s.h, .3);
		R.actor(S, !up ? R.frame(S, "rest", dir, fl(t * 1.6 + c.line) % 4) : k > 0 ? R.frame(S, "walk", dir, fl(k * 8) % 8) : R.frame(S, "idle", dir, fl(t * 3.2) % 4), x, s.h, z, ActorStyle());
	}
}

/** Det fangene sier: hviskingen fra den nærmeste cellen, og replikkene når de kommer ut. */
void Game::murmurs()
{
	const auto line = [&](const std::string& s, double x, double y, double z, u32 c)
	{
		int X, Y; R.project(x, y, z, X, Y);
		const int w = U.textWidth(s), W = fl(viewW * pixelScale / textScale), H = fl(viewH * pixelScale / textScale);
		const int a = rnd((X - R.subX) * pixelScale / textScale) - w / 2, b = rnd((Y - R.subY) * pixelScale / textScale) - 16;
		if (a + w < 0 || a > W || b < -20 || b > H) return;
		U.text(clampi(a, 8, std::max(8, W - w - 8)), std::max(b, cardT > 0 ? 112 : 8), s, c, 1, true);
	};
	if (mode != Mode::Play || leaving >= 0) return;
	for (const Speech& s : speech) line(s.text, s.x, s.y, s.z, s.bad ? Angry : Warm);
	const Cage* best = nullptr; double d = TalkRange;
	for (const Cage& c : F.cages)
	{
		const Bars& b = F.bars[static_cast<size_t>(c.bars)];
		if (latches[static_cast<size_t>(c.bars)].pulled || c.who == Inmate::Treasure) continue;
		if (const double e = hyp(b.x - p.x, b.z - p.z); e < d) { d = e; best = &c; }
	}
	if (best) { const Cell& s = F.cells[static_cast<size_t>(best->spot)]; line(whisper(*best), s.i, F.bars[static_cast<size_t>(best->bars)].kind == Bars::Iron ? 2.6 : 2.3, s.j, Pale); }
}
}
