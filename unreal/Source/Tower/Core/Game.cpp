// SPILLET: kamp, fiender, lover, runder og tegningen av hvert bilde. Menyer og HUD ligger i Ui.cpp.
#include "TowerCore.h"

namespace tower
{
namespace
{
const u32 Fire0 = hexColor("#fffbe0"), Fire1 = hexColor("#ffd36a"), Fire2 = hexColor("#e0702c"), BoneCol = hexColor("#f4e8cc");
}

bool Game::init(const u8* data, size_t size, u32 seed)
{
	if (!assets.load(data, size)) return false;
	rng = Rng(seed);
	R.init(assets);
	U.A = &assets;
	for (int i = 0; i < 46; i++) { const double a = rand(), b = rand(); motes.push_back({a, b, .3 + rand()}); }
	resize(1280, 720);
	audio.load(assets.sounds);
	audio.setMute(save.mute);
	showMenu();
	return true;
}

/** Hele trinn, så hver piksel blir et rent kvadrat på skjermen. */
void Game::resize(int screenW, int screenH)
{
	pixelScale = std::max(1, rnd(std::min(screenW / 500., screenH / 280.) + .1));
	const int w = std::max(320, (screenW + pixelScale - 1) / pixelScale), h = std::max(200, (screenH + pixelScale - 1) / pixelScale);
	if (w != R.VW || h != R.VH) R.size(w, h);
	textScale = std::max(1, rnd(std::min(screenW / 800., screenH / 480.)));
	const int uw = std::max(560, (screenW + textScale - 1) / textScale), uh = std::max(340, (screenH + textScale - 1) / textScale);
	if (uw != U.W || uh != U.H) U.size(uw, uh);
}

void Game::tick(double dt, const Input& in)
{
	dt = std::min(dt, .033);
	in_ = in;
	if (in.mouseMoved || in.click || in.attackByMouse) mouseUsed = true;
	if (in.usesPad || (in.attack && !in.attackByMouse)) mouseUsed = false;
	mouseX = in.mouseX; mouseY = in.mouseY; hasMouse = in.hasMouse;
	if ((in.pause || in.map) && (mode == Mode::Play || mode == Mode::Pause)) { pause(mode == Mode::Play); in_.back = false; }
	else if (mode == Mode::Play && in.dash) dash();
	step(dt);
	draw(mode == Mode::Pause || fromPause ? 0 : dt);
}

// ---------------------------------------------------------------- etasjen
bool Game::stand(double x, double z, double r)
{
	for (const double a : {-r, r}) for (const double b : {-r, r}) { const Cell* c = cellAt(x + a, z + b); if (!c || !c->isFree()) return false; }
	return true;
}

bool Game::wallAt(double x, double z)
{
	const int n = at(rnd(x), rnd(z));
	if (n < 0) return false;
	const Cell* c = F.cell(n);
	return R.wallSet[static_cast<size_t>(n)] || (c && c->solid);
}

void Game::loadFloor(const FloorSpec& spec, bool realRun)
{
	foes.clear(); shots.clear(); souls.clear(); rings.clear(); bits.clear(); fx.clear(); candles.clear();
	laterT = 0;
	F = spec.hub ? buildHub() : buildFloor(spec);
	Rng r(spec.seed);
	got = 0; open = false; ft = 0; tideN = 0; win = 0; laterT = 0;
	water = has(Rule::Tidevann) ? -1 : -9;
	R.build(F);
	for (const int n : F.lights) { const Cell& c = F.cells[static_cast<size_t>(n)]; candles.push_back({static_cast<double>(c.i), static_cast<double>(c.j), c.h, 0, false}); }
	if (spec.hub) for (Candle& l : candles) { l.on = true; l.v = 1; R.addLight({l.x, 2, l.z, 1.2, 8, false}); }
	const Cell& s = F.start_();
	p.x = s.i; p.z = s.j; p.y = s.h; p.safe = F.start; p.dash = 0; p.inv = 1.5; p.blink = p.wet = false;
	for (const FoeSpawn& f : F.foes) spawn(f.type, F.cells[static_cast<size_t>(f.cell)].i, F.cells[static_cast<size_t>(f.cell)].j);
	if (save.hasGhost && realRun && save.ghostDoor == run.door && save.ghostDepth == spec.depth && !F.theme().boss)
	{
		std::vector<int> l;
		for (size_t n = 0; n < F.cells.size(); n++) { const Cell& c = F.cells[n]; if (c.isFree() && c.room >= 0 && c.room != s.room && !c.keep) l.push_back(static_cast<int>(n)); }
		if (!l.empty()) { const Cell& c = F.cells[static_cast<size_t>(r.pick(l))]; spawn(Foe::Minne, c.i, c.j); }
	}
	lookX = p.x; lookZ = p.z; lookY = 0;
	if (spec.hub) lookX = lookZ = 19.6;
	seen.assign(F.cells.size(), 0); look();
	field();
}

int Game::spawn(Foe type, double x, double z, bool rise)
{
	const FoeDef& D = foeDef(type);
	Actor f{};
	f.type = type; f.D = &D;
	f.cls = type == Foe::Minne ? static_cast<int>(save.hasGhost ? save.ghostCls : save.cls) : -1;
	const bool ranged = f.cls >= 0 && !classDef(static_cast<Cls>(f.cls)).melee;
	f.ai = f.move = ranged ? Move::Skudd : D.ai;
	f.sheet = &assets.sheets.at(f.cls >= 0 ? std::string("m_") + classDef(static_cast<Cls>(f.cls)).id : D.id);
	f.x = x; f.z = z; f.y = 0;
	f.hp = f.max = D.hp + run.loop * (type == Foe::Minne || type == Foe::Klokkeren ? 8 : 1);
	f.st = rise ? St::Rise : St::Idle; f.t = rise ? .7 : rand() * 2;
	f.dir = rand() * Tau; f.ph = rand() * 9; f.safe = std::max(0, at(rnd(x), rnd(z)));
	f.reach = ranged ? 6.5 : D.reach; f.shot = D.shot; f.sz = D.size; f.wl = 1; f.clear = true;
	if (type == Foe::Vokter && F.spec.goal == Goal::Boss) f.hp = f.max = 16;
	foes.push_back(f);
	return static_cast<int>(foes.size()) - 1;
}

void Game::field() { const Cell* c = cellAt(p.x, p.z); dist = flood(F.cells, c ? at(c->i, c->j) : p.safe); }

Actor* Game::boss()
{
	for (Actor& f : foes) if (F.spec.goal == Goal::Boss && f.type == F.spec.boss && f.alive()) return &f;
	return nullptr;
}

// ---------------------------------------------------------------- skade
void Game::burst(double x, double y, double z, u32 c, int n, double sp)
{
	n = rnd(n * 1.3);
	for (int i = 0; i < n; i++)
	{
		if (bits.size() >= 220) bits.erase(bits.begin());
		const double a = rand() * Tau, s = rand() * sp, vy = 1 + rand() * sp, l = .4 + rand() * .4;
		bits.push_back({x, y, z, std::cos(a) * s, vy, std::sin(a) * s, l, c, .6 + rand() * 1.1, false});
	}
}

bool Game::lit(const Actor& f) const
{
	return std::any_of(candles.begin(), candles.end(), [&](const Candle& l) { return l.on && hyp(l.x - f.x, l.z - f.z) < 3.4; });
}

void Game::hitFoe(Actor& f, int dmg, double dx, double dz, double knock)
{
	if (!f.alive() || f.st == St::Rise) return;
	const double l = std::max(hyp(dx, dz), 1e-6);
	if (lit(f)) dmg *= 2;
	if (f.st == St::Pile) { f.hp = 0; kill(f); return; }
	f.hp -= dmg; f.flash = .12;
	const double w = f.type == Foe::Klokkeren ? .08 : f.sz > 1.3 ? .35 : f.type == Foe::Druknet ? .6 : 1;
	f.kx = dx / l * knock * w; f.kz = dz / l * knock * w;
	burst(f.x, f.y + .8 * f.sz, f.z, f.type == Foe::Druknet ? hexColor("#8fe0b0") : f.type == Foe::Gjenferd ? hexColor("#c4ceff") : BoneCol, dmg > 1 ? 14 : 8);
	audio.play(dmg > 1 ? Sfx::Crush : Sfx::Hit);
	kick(dmg > 1 ? .22 : .1, dmg > 1 ? .08 : .045);
	if (f.type != Foe::Klokkeren) f.stun = dmg > 1 ? .28 : .14;
	run.dealt += dmg; tally("damage", dmg);
	if (f.st == St::Idle) f.st = St::Chase;
	if (f.st == St::Wind && dmg > 1 && f.type != Foe::Klokkeren && f.type != Foe::Vokter) { f.st = St::Rest; f.t = .5; }
	if (f.hp > 0) return;
	if (has(Rule::Gjenreis) && (f.type == Foe::Skjelett || f.type == Foe::Bueskytter))
	{
		f.st = St::Pile; f.t = 4.5; f.pileT = 0;
		audio.play(Sfx::Collapse);
		burst(f.x, f.y + .5, f.z, BoneCol, 16);
	}
	else kill(f);
}

void Game::kill(Actor& f)
{
	f.st = St::Dead;
	f.t = f.type == Foe::Klokkeren ? 1.5 : .5;
	if (f.type != Foe::Klokkeren) burst(f.x, f.y + .6, f.z, BoneCol, 22, 5);
	audio.play(Sfx::Collapse);
	dropped(f);
}

void Game::dropped(Actor& f)
{
	run.kills[f.D->id]++;
	const Cell& c = F.cells[static_cast<size_t>(f.safe)];
	const bool master = F.spec.goal == Goal::Boss && f.type == F.spec.boss;
	if (f.type == Foe::Vokter && !master) souls.push_back({static_cast<double>(c.i), static_cast<double>(c.j), 0, true, false});
	else if (f.type == Foe::Minne)
	{
		p.hp = p.max;
		save.hasGhost = false; saveDirty = true;
		say("The memory lets go", "You are fully healed.");
		audio.play(Sfx::Bell);
	}
	else if (master)
	{
		kick(.8, .25);
		audio.play(Sfx::Bell);
		for (Actor& e : foes) if (e.alive() && &e != &f) kill(e);
		burst(f.x, 1.4, f.z, hexColor("#ffb14d"), 70, 9);
		win = 1.9;
	}
	else { const double a = rand(), b = rand(); souls.push_back({c.i + (a - .5) * .3, c.j + (b - .5) * .3, 0, false, false}); }
}

bool Game::hurt(int n, const std::string& why)
{
	if (p.inv > 0 || p.dash > 0 || mode != Mode::Play || over > 0 || win > 0) return false;
	tally("hits taken"); p.hp -= n; p.inv = .9; p.blink = true; red = 1;
	audio.play(Sfx::Hurt);
	kick(.35, .09);
	burst(p.x, p.y + .8, p.z, hexColor("#ff5038"), 14);
	if (p.hp <= 0) { over = 1.1; cause = why; burst(p.x, p.y + .7, p.z, BoneCol, 50, 6); audio.play(Sfx::Death); }
	return true;
}

// ---------------------------------------------------------------- spilleren
double Game::aim()
{
	const ClassDef& C = classDef(p.cls);
	if (mouseUsed && !useBot) { double x, z; R.toWorld(mouseX * R.VW, mouseY * R.VH, p.y + .6, x, z); return std::atan2(x - p.x, z - p.z); }
	const double range = C.melee ? 3 : C.range;
	double best = 1e9, dir = p.dir;
	for (const Actor& f : foes)
	{
		const double d = hyp(f.x - p.x, f.z - p.z), a = std::atan2(f.x - p.x, f.z - p.z);
		if (!f.alive() || d > range) continue;
		const double s = d + std::fabs(wrapAngle(a - p.dir)) * 1.2;
		if (s < best) { best = s; dir = a; }
	}
	return dir;
}

/** Starter slaget. Det treffer først i release(), når våpenet er på vei fram. */
void Game::attack()
{
	const ClassDef& C = classDef(p.cls);
	if (p.cd > 0 || p.dash > 0 || over > 0) return;
	p.dir = aim();
	p.combo = t - p.last < .95 ? (p.combo + 1) % 3 : 0;
	p.last = t;
	p.heavy = C.melee && p.combo == 2;
	p.cd = C.cool * (p.heavy ? 1.45 : 1); p.dur = std::min(p.cd, p.heavy ? .48 : C.melee ? .34 : .4);
	p.hit = 1; p.side = p.combo % 2 ? -1 : 1; p.land = true; p.want = 0;
	tally(C.melee ? "swings" : p.cls == Cls::Wizard ? "bolts" : "arrows");
	if (C.melee) audio.play(p.heavy ? Sfx::Heavy : Sfx::Swing);
}

void Game::release()
{
	const ClassDef& C = classDef(p.cls);
	p.land = false;
	if (!C.melee && mouseUsed) p.dir = aim();
	const double dx = std::sin(p.dir), dz = std::cos(p.dir);
	if (C.melee)
	{
		p.lx = dx * (p.heavy ? 6 : 3.4); p.lz = dz * (p.heavy ? 6 : 3.4);
		fx.push_back({false, p.x, p.y + .95, p.z, p.dir, p.side, p.heavy, 0});
		for (Actor& f : foes)
		{
			const double x = f.x - p.x, z = f.z - p.z, d = hyp(x, z);
			if (d < C.reach + (f.sz - 1) * .5 + (p.heavy ? .3 : 0) && (d < .6 || std::fabs(wrapAngle(std::atan2(x, z) - p.dir)) < (p.heavy ? 1.7 : C.arc)))
				hitFoe(f, p.heavy ? C.heavy : C.dmg, x, z, p.heavy ? C.heavyKnock : C.knock);
		}
		if (p.heavy) burst(p.x + dx * 1.2, p.y + .1, p.z + dz * 1.2, hexColor("#8b7467"), 10, 2.5);
		return;
	}
	audio.play(p.cls == Cls::Wizard ? Sfx::Magic : Sfx::Shot);
	Shot s{};
	s.mine = true; s.dmg = C.dmg; s.pierce = C.pierce; s.splash = C.splash; s.knock = C.knock; s.life = C.range / C.shot; s.kind = p.cls == Cls::Wizard ? 1 : 2;
	shoot(p.x + dx * .55, p.z + dz * .55, p.dir, C.shot, s);
	p.lx = -dx * 1.8; p.lz = -dz * 1.8;
}

void Game::shoot(double x, double z, double dir, double sp, Shot s)
{
	s.x = x; s.z = z; s.y = groundH(x, z) + (s.kind == 1 ? 1.15 : .95);
	s.dir = dir; s.vx = std::sin(dir) * sp; s.vz = std::cos(dir) * sp;
	shots.push_back(std::move(s));
}

void Game::dash()
{
	if (over > 0 || mode != Mode::Play) return;
	if (p.dcd > 0 || p.dash > 0) { p.wantDash = .18; return; }
	p.wantDash = 0; p.hit = 0; p.land = false; p.lx = p.lz = 0;
	double mx, mz;
	moveDir(mx, mz);
	if (hyp(mx, mz) < .01) { mx = std::sin(p.dir); mz = std::cos(p.dir); }
	double best = 0;
	for (double s = .15; s <= DashLength; s += .15)
	{
		const double x = p.x + mx * s, z = p.z + mz * s;
		if (wallAt(x, z)) break;
		if (stand(x, z)) best = s;
	}
	p.dash = DashTime; p.dcd = DashCool; p.fx = p.x; p.fz = p.z; p.tx = p.x + mx * best; p.tz = p.z + mz * best; p.dir = std::atan2(mx, mz);
	audio.play(Sfx::Dash);
	tally("dashes");
	burst(p.x, p.y + .1, p.z, hexColor("#8b7467"), 9, 2.2);
	for (int i = 0; i < 9; i++) { const double k = rand(), a = rand() - .5, b = rand() - .5; bits.push_back({p.x + (p.tx - p.x) * k * .8 + a * .5, p.y + .3 + rand() * .9, p.z + (p.tz - p.z) * k * .8 + b * .5, mx * 2, 0, mz * 2, .12 + k * .2, classDef(p.cls).color, .8, true}); }
}

/** Skjermretning (høyre, opp) blir til retning i rutenettet. */
void Game::moveDir(double& x, double& z) const
{
	if (useBot) { x = botX; z = botZ; return; }
	const double l = hyp(in_.moveX, in_.moveY), k = .70710678 / std::max(1., l);
	x = l < .15 ? 0 : (in_.moveX - in_.moveY) * k;
	z = l < .15 ? 0 : (-in_.moveX - in_.moveY) * k;
}

void Game::player(double dt)
{
	const ClassDef& C = classDef(p.cls);
	p.cd -= dt; p.dcd -= dt; p.inv -= dt; p.want -= dt; p.wantDash -= dt; p.hit = std::max(0., p.hit - dt / p.dur);
	if (over > 0) return;
	double mx, mz;
	moveDir(mx, mz);
	const double mv = hyp(mx, mz), sp = C.speed * (p.wet ? .55 : 1) * (p.hit > .3 ? .45 : 1);
	if (p.dash > 0)
	{
		p.dash -= dt;
		const double k = clampd(1 - p.dash / DashTime, 0, 1);
		const double e = 1 - (1 - k) * (1 - k); // fort ut, mykt inn
		p.x = lerp(p.fx, p.tx, e); p.z = lerp(p.fz, p.tz, e);
		p.vx = p.vz = 0;
		if (p.dash <= 0) { burst(p.x, p.y + .1, p.z, hexColor("#8b7467"), 6, 1.6); audio.play(Sfx::Step, 1); }
	}
	else
	{
		// Kort fart opp og ned gir figuren tyngde
		const double g = 1 - std::exp(-dt * (mv > .01 ? 20 : 15));
		p.vx = lerp(p.vx, mx * sp, g); p.vz = lerp(p.vz, mz * sp, g);
		const double vx = p.vx + p.lx, vz = p.vz + p.lz, q = std::exp(-dt * 12), was = p.stride;
		p.stride = mv > .01 ? p.stride + hyp(p.vx, p.vz) * dt / 1.9 : 0;
		if (mv > .01 && fl(p.stride * 2) != fl(was * 2)) { tally("steps"); audio.play(Sfx::Step, p.wet ? .5 : 1); burst(p.x, p.y + .05, p.z, hexColor("#6e5a58"), 2, 1); }
		if (stand(p.x + vx * dt, p.z)) p.x += vx * dt;
		if (stand(p.x, p.z + vz * dt)) p.z += vz * dt;
		p.lx *= q; p.lz *= q;
		if (mv > 0.01 && p.hit <= .1) p.dir = std::atan2(mx, mz);
	}
	run.moved |= mv > .5; run.struck |= p.hit > 0; run.dashed |= p.dash > 0;
	if (in_.click) p.want = .22;
	if (in_.attack || in_.attackByMouse || p.want > 0) attack();
	if (p.land && p.hit < .78) release();
	if (p.wantDash > 0 && p.dcd <= 0 && p.dash <= 0) dash();
	const Cell* c = cellAt(p.x, p.z);
	if (c && c->isFree()) p.safe = at(c->i, c->j);
	look();
	p.y = lerp(p.y, groundH(p.x, p.z), 1 - std::exp(-dt * 14));
	p.wet = water > p.y + .02;
	p.mv = lerp(p.mv, p.dash > 0 ? 1 : mv, 1 - std::exp(-dt * 14));
}

// ---------------------------------------------------------------- fiender
void Game::foe(Actor& f, double dt)
{
	const FoeDef& D = *f.D;
	const double dx = p.x - f.x, dz = p.z - f.z, d = std::max(hyp(dx, dz), .01);
	f.flash -= dt; f.walking = false; f.atk = std::max(0., f.atk - dt * 4);
	if (f.st == St::Dead) { f.t -= dt; return; }
	if (f.st == St::Fall) { f.vy -= dt * 22; f.y += f.vy * dt; f.x += f.kx * dt; f.z += f.kz * dt; return; }
	// tilbakeslag, også utfor kanten
	if (hyp(f.kx, f.kz) > .4)
	{
		const double nx = f.x + f.kx * dt, nz = f.z + f.kz * dt, q = std::exp(-dt * 7);
		if (wallAt(nx, nz)) f.kx = f.kz = 0;
		else { f.x = nx; f.z = nz; }
		f.kx *= q; f.kz *= q;
	}
	const Cell* c = cellAt(f.x, f.z);
	const bool ok = c && c->isFree();
	if (!D.fly && !ok)
	{
		if (f.type == Foe::Klokkeren || (c && c->solid)) { f.x = F.cells[static_cast<size_t>(f.safe)].i; f.z = F.cells[static_cast<size_t>(f.safe)].j; }
		else { f.st = St::Fall; f.vy = 1; audio.play(Sfx::Fall, near(f.x, f.z)); run.pushed++; tally("pushed"); dropped(f); return; }
	}
	else if (ok) f.safe = at(c->i, c->j);
	f.y = lerp(f.y, groundH(f.x, f.z), 1 - std::exp(-dt * 10));
	f.t -= dt;
	if (f.st == St::Pile) { f.pileT += dt; if (f.t <= 0) { f.st = St::Rise; f.t = .7; f.hp = 2; audio.play(Sfx::Bone, near(f.x, f.z)); } return; }
	if (f.st == St::Rise) { if (f.t <= 0) f.st = St::Chase; return; }
	if (over > 0 || mode != Mode::Play) { f.st = St::Idle; return; }
	const int i = rnd(f.x), j = rnd(f.z), n = at(i, j), pd = n < 0 ? -1 : dist[static_cast<size_t>(n)];
	if (f.st == St::Idle)
	{
		if ((D.fly ? d < 8 : pd >= 0 && pd < 9) || (f.ai == Move::Boss && d < 9)) { f.st = St::Chase; f.t = .3 + rand() * .4; }
		else return;
	}
	if (f.stun > 0) { f.stun -= dt; if (f.st == St::Chase) return; }
	const double slow = lit(f) ? .55 : 1, face = std::atan2(dx, dz);
	if (f.st == St::Chase)
	{
		f.dir += wrapAngle(face - f.dir) * (1 - std::exp(-dt * 9));
		double gx = dx / d, gz = dz / d, go = 1;
		f.clear = true;
		if (!D.fly && d > 1.8)
		{
			for (double s = .5; s < d && f.clear; s += .5) f.clear = stand(f.x + dx / d * s, f.z + dz / d * s, .2);
			int b = pd, bi = -1, bj = -1;
			const int step4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
			for (const auto& q : step4) { const int m = at(i + q[0], j + q[1]); if (m >= 0 && dist[static_cast<size_t>(m)] >= 0 && dist[static_cast<size_t>(m)] < b) { b = dist[static_cast<size_t>(m)]; bi = i + q[0]; bj = j + q[1]; } }
			if (!f.clear && bi >= 0) { const double l = std::max(hyp(bi - f.x, bj - f.z), 1e-6); gx = (bi - f.x) / l; gz = (bj - f.z) / l; }
		}
		if (f.ai == Move::Skudd) { if (d < 3.2 && f.clear) go = -.8; else if (d < f.reach && f.clear) go = 0; }
		else if (d < f.reach * .72) go = 0;
		if (go != 0)
		{
			double sx = gx * go, sz = gz * go;
			for (const Actor& e : foes)
			{
				if (&e == &f || !e.alive() || e.st == St::Pile) continue;
				const double x = f.x - e.x, z = f.z - e.z, l = hyp(x, z);
				if (l < .85 && l > .01) { sx += x / l * .7; sz += z / l * .7; }
			}
			const double v = D.speed * slow * dt * (water > f.y && f.type == Foe::Druknet ? 1.6 : 1);
			if (D.fly || stand(f.x + sx * v, f.z, .2)) f.x += sx * v;
			if (D.fly || stand(f.x, f.z + sz * v, .2)) f.z += sz * v;
			f.walking = true;
		}
		if (f.t <= 0 && d < f.reach && f.clear)
		{
			if (f.ai == Move::Boss) bossPick(f); else f.move = f.ai;
			f.st = St::Wind;
			f.wl = (f.move == Move::Bolge ? 1.05 : f.move == Move::Vekk ? .8 : D.wind) / (f.max > 20 && f.hp < f.max / 2 ? 1.25 : 1);
			f.t = f.wl; f.dir = face;
		}
	}
	else if (f.st == St::Wind)
	{
		if (1 - f.t / f.wl < .6 && f.move != Move::Hugg) f.dir += wrapAngle(face - f.dir) * (1 - std::exp(-dt * 8));
		if (f.t <= 0) { f.atk = 1; strike(f, d, face); }
	}
	else if (f.st == St::Leap)
	{
		f.x += std::sin(f.dir) * 8.5 * dt; f.z += std::cos(f.dir) * 8.5 * dt;
		if (d < .75) hurt(1, D.name);
		if (f.t <= 0) { f.st = St::Rest; f.t = D.rest; }
	}
	else if (f.st == St::Rest && f.t <= 0) { f.st = St::Chase; f.t = .15; }
}

void Game::strike(Actor& f, double d, double face)
{
	const FoeDef& D = *f.D;
	const double dx = std::sin(f.dir), dz = std::cos(f.dir);
	f.st = St::Rest; f.t = D.rest;
	Shot s{};
	s.dmg = 1; s.why = D.name; s.life = 2; s.kind = f.cls == 1 ? 1 : f.cls == 2 ? 2 : 0;
	switch (f.move)
	{
	case Move::Hugg: audio.play(f.sz > 1.3 ? Sfx::Heavy : Sfx::Swing, near(f.x, f.z) * .8); if (d < f.reach + .3 && std::fabs(wrapAngle(face - f.dir)) < 1.15) hurt(1, D.name); break;
	case Move::Skudd: audio.play(f.cls == 1 ? Sfx::Magic : Sfx::Shot, near(f.x, f.z) * .8); shoot(f.x + dx * .5, f.z + dz * .5, f.dir, f.shot, s); break;
	case Move::Sprang: f.st = St::Leap; f.t = .42; audio.play(Sfx::Dash, near(f.x, f.z) * .8); break;
	case Move::Bolge:
		audio.play(Sfx::Bell);
		kick(.5, .05);
		burst(f.x + dx, .1, f.z + dz, hexColor("#e8a35a"), 26, 5);
		if (d < 2.2) hurt(1, D.name);
		for (int i = 0; i < (f.hp < f.max / 2 ? 2 : 1); i++) rings.push_back({f.x, f.z, .6 - i * 3.2, false});
		break;
	case Move::Vifte:
	{
		audio.play(Sfx::Shot);
		const int n = f.hp < f.max / 2 ? 9 : 7;
		s.life = 2.4;
		for (int i = 0; i < n; i++) shoot(f.x + dx, f.z + dz, f.dir + (i - (n - 1) / 2.) * .27, 5.4, s);
		break;
	}
	case Move::Vekk:
	{
		audio.play(Sfx::Bell);
		std::vector<int> l;
		for (size_t n = 0; n < F.cells.size(); n++) { const Cell& q = F.cells[n]; if (q.isFree() && hyp(q.i - f.x, q.j - f.z) < 4.5 && hyp(q.i - p.x, q.j - p.z) > 2) l.push_back(static_cast<int>(n)); }
		for (int i = 0; i < 2 && !l.empty(); i++) { const Cell& q = F.cells[static_cast<size_t>(rng.pick(l))]; spawn(rand() < .7 ? Foe::Skjelett : Foe::Bueskytter, q.i, q.j, true); }
		break;
	}
	case Move::Boss: break;
	}
}

void Game::bossPick(Actor& f)
{
	std::vector<Move> o = {Move::Bolge, Move::Vifte, Move::Bolge};
	if (std::count_if(foes.begin(), foes.end(), [](const Actor& e) { return e.alive(); }) < 4) { o.push_back(Move::Vekk); o.push_back(Move::Vekk); }
	if (hyp(f.x - p.x, f.z - p.z) < 2.2) o.push_back(Move::Hugg);
	Move m;
	do m = rng.pick(o); while (m == f.move && m != Move::Hugg);
	f.move = m;
}

// ---------------------------------------------------------------- verden
void Game::world(double dt)
{
	ft += dt;
	if (has(Rule::Tidevann))
	{
		const double ph = std::fmod(ft + 9, 16);
		water = (ph < 6 ? -.95 : ph < 8 ? lerp(-.95, -.04, (ph - 6) / 2) : ph < 14 ? -.04 : lerp(-.04, -.95, (ph - 14) / 2)) + std::sin(t * 1.4) * .015;
		const int n = fl((ft + 9) / 16);
		if (ph > 8 && n >= tideN)
		{
			tideN = n + 1;
			std::vector<int> l;
			for (size_t k = 0; k < F.cells.size(); k++) { const Cell& q = F.cells[k]; const double d = hyp(q.i - p.x, q.j - p.z); if (q.isFree() && q.h < 0 && d < 8 && d > 2.5) l.push_back(static_cast<int>(k)); }
			if (foes.size() < 28 && !l.empty()) { const Cell& q = F.cells[static_cast<size_t>(rng.pick(l))]; spawn(Foe::Druknet, q.i, q.j, true); }
		}
	}
	for (Candle& l : candles)
	{
		if (l.on) continue;
		const bool here = hyp(l.x - p.x, l.z - p.z) < 1.25 && over <= 0;
		l.v = clampd(l.v + (here ? dt / 1.1 : -dt * .5), 0, 1);
		if (l.v < 1) continue;
		l.on = true;
		R.addLight({l.x, l.h + 1.9, l.z, 1.05, 5.6, false});
		burst(l.x, 1.1, l.z, Fire1, 24, 4);
		audio.play(Sfx::Candle);
		tally("candles");
		got++;
	}
	for (Soul& s : souls)
	{
		s.t += dt;
		const double d = hyp(s.x - p.x, s.z - p.z);
		if (over > 0) continue;
		if (s.t > .35 && (d < 2.6 || !s.key)) { const double v = std::min(1., dt * (s.key ? 6 : 3 + s.t * 4) / std::max(d, .1)); s.x += (p.x - s.x) * v; s.z += (p.z - s.z) * v; }
		if (d >= .55) continue;
		s.gone = true;
		audio.play(Sfx::Soul);
		tally(s.key ? "keys" : "souls");
		if (s.key) { got++; continue; }
		if (F.spec.goal == Goal::Sjeler) got++;
		if (++p.soul >= 9 && p.hp < p.max) { p.soul = 0; p.hp++; }
	}
	for (Shot& s : shots)
	{
		s.life -= dt; s.x += s.vx * dt; s.z += s.vz * dt;
		bool end = s.life <= 0;
		if (!end && wallAt(s.x, s.z))
		{
			end = true;
			if (has(Rule::Speil) && !s.bounced)
			{
				// Skuddet snur langs den aksen som traff veggen
				const double ox = s.x - s.vx * dt, oz = s.z - s.vz * dt;
				const bool bx = wallAt(s.x, oz), bz = wallAt(ox, s.z);
				if (bx || !bz) s.vx = -s.vx;
				if (bz || !bx) s.vz = -s.vz;
				s.x = ox; s.z = oz; s.dir = std::atan2(s.vx, s.vz); s.life = std::max(s.life, .7); s.bounced = true; end = false;
				burst(s.x, s.y, s.z, F.theme().flame, 6, 2);
			}
		}
		if (s.kind == 1 && rand() < dt * 40) { const double a = rand() - .5, b = rand() - .5; bits.push_back({s.x, s.y, s.z, a, .6, b, .35, hexColor(s.mine ? "#6ae0ee" : "#8a9fcc"), 1, true}); }
		if (s.mine)
		{
			for (size_t i = 0; i < foes.size(); i++)
			{
				Actor& f = foes[i];
				const int id = static_cast<int>(i);
				if (!f.alive() || std::count(s.struck.begin(), s.struck.end(), id) || hyp(f.x - s.x, f.z - s.z) >= .5 * std::max(1., f.sz)) continue;
				s.struck.push_back(id);
				hitFoe(f, s.dmg, s.vx, s.vz, s.knock);
				if (s.pierce-- > 0) continue;
				end = true;
				break;
			}
			if (end && s.splash > 0)
			{
				burst(s.x, s.y, s.z, hexColor("#6ae0ee"), 20, 5);
				fx.push_back({true, s.x, s.y, s.z, 0, 1, false, 0});
				audio.play(Sfx::Boom);
				for (size_t i = 0; i < foes.size(); i++) if (!std::count(s.struck.begin(), s.struck.end(), static_cast<int>(i)) && hyp(foes[i].x - s.x, foes[i].z - s.z) < s.splash) hitFoe(foes[i], 1, foes[i].x - s.x, foes[i].z - s.z, s.knock);
			}
		}
		else if (hyp(p.x - s.x, p.z - s.z) < .42 && hurt(s.dmg, s.why)) end = true;
		if (end) { s.gone = true; if (s.splash <= 0) burst(s.x, s.y, s.z, hexColor("#e8d7ac"), 4, 2); }
	}
	for (Ring& r : rings)
	{
		r.r += dt * 4.8;
		if (r.r > .6 && std::fabs(hyp(p.x - r.x, p.z - r.z) - r.r) < .3) hurt(1, foeDef(Foe::Klokkeren).name);
		if (r.r > 14) r.gone = true;
	}
	auto gone = [](const auto& q) { return q.gone; };
	souls.erase(std::remove_if(souls.begin(), souls.end(), gone), souls.end());
	shots.erase(std::remove_if(shots.begin(), shots.end(), gone), shots.end());
	rings.erase(std::remove_if(rings.begin(), rings.end(), gone), rings.end());
	// Plassen i listen er fiendens nummer for skudd som har truffet den, så numrene flyttes når noen fjernes.
	for (size_t i = foes.size(); i-- > 0;)
	{
		if (!((foes[i].st == St::Dead && foes[i].t <= 0) || (foes[i].st == St::Fall && foes[i].y < -9))) continue;
		foes.erase(foes.begin() + static_cast<std::ptrdiff_t>(i));
		for (Shot& s : shots) for (int& id : s.struck) if (id == static_cast<int>(i)) id = -1; else if (id > static_cast<int>(i)) id--;
	}
	const Cell& g = F.gate_();
	if (F.spec.hub) { hub(); return; }
	if (!open && got >= F.need && !F.theme().boss)
	{
		open = true;
		R.addLight({g.i + .7, 1.1, g.j + .7, .95, 4.6, true});
		say("The gate is open", "");
		audio.play(Sfx::Gate);
	}
	if (open && hyp(p.x - g.i, p.z - g.j) < .62 && over <= 0) finish(false);
}

bool Game::target(double& x, double& z)
{
	double best = 1e9;
	auto see = [&](double a, double b) { const double d = hyp(a - p.x, b - p.z); if (d < best) { best = d; x = a; z = b; } };
	if (open) { x = F.gate_().i; z = F.gate_().j; return true; }
	const Goal g = F.spec.goal;
	if (g == Goal::Lys) { for (const Candle& l : candles) if (!l.on) see(l.x, l.z); return best < 1e9; }
	for (const Actor& f : foes) if (f.alive() && (g == Goal::Sjeler || f.type == (g == Goal::Boss ? F.spec.boss : Foe::Vokter))) see(f.x, f.z);
	if (best == 1e9) for (const Soul& s : souls) if (s.key) see(s.x, s.z);
	return best < 1e9;
}

void Game::step(double dt)
{
	uiT += dt;
	if (cardT > 0) cardT -= dt;
	if (mode == Mode::Pause || fromPause || fromHub) return;
	if (stop > 0) { stop -= dt; return; }
	t += dt;
	if (mode != Mode::Play) return;
	if (laterT > 0 && (laterT -= dt) <= 0) say(laterA, laterB);
	run.time += dt;
	if ((fieldT -= dt) < 0) { fieldT = .25; field(); }
	player(dt);
	for (size_t i = 0; i < foes.size(); i++) foe(foes[i], dt);
	world(dt);
	if (mode != Mode::Play) return;
	if (win > 0 && over <= 0 && (win -= dt) <= 0) { win = 0; finish(true); return; }
	if (over > 0 && (over -= dt) <= 0) { over = 0; die(); }
}

// ---------------------------------------------------------------- runden
void Game::setHero(Cls c)
{
	const double x = p.x, y = p.y, z = p.z;
	p = Player();
	p.x = x; p.y = y; p.z = z; p.cls = c; p.hp = p.max = classDef(c).hp;
}

void Game::begin(const Run& r)
{
	const Run copy = r; // r kan være run selv
	run = copy;
	setHero(run.cls);
	over = 0; mode = Mode::Play; buttons.clear();
	enter();
}

void Game::enter()
{
	const FloorSpec& s = run.plan[static_cast<size_t>(run.i)];
	loadFloor(s, !run.lab);
	say(F.name(), s.goal == Goal::Boss ? std::string("Defeat ") + (s.boss == Foe::Vokter ? "the " : "") + foeDef(s.boss).name : goalText(s.goal), s.rules.empty() ? "" : ruleDef(s.rules[0]).text);
	if (std::any_of(foes.begin(), foes.end(), [](const Actor& f) { return f.type == Foe::Minne; })) { laterT = 4.2; laterA = "You died here"; laterB = "Your skeleton still walks. Defeat it to be fully healed."; }
}

void Game::startRun(int door)
{
	const DoorDef& d = doorDefs()[static_cast<size_t>(door)];
	Run r;
	r.cls = save.cls; r.door = door; r.loop = d.loop; r.seed = static_cast<u32>(rand() * 1e9);
	r.plan = planDoor(d, r.seed);
	begin(r);
}

/** Den trygge etasjen. Her våkner helten etter hver runde. */
void Game::enterHub()
{
	run = Run(); run.lab = true;
	setHero(save.cls);
	over = 0; mode = Mode::Play; buttons.clear(); cardT = 0; laterT = 0; tip.clear();
	FloorSpec s; s.hub = true;
	loadFloor(s, false);
}

/** Det helten kan bruke akkurat nå: en dør, en annen helt eller steinen med rekorder. */
void Game::hub()
{
	tip.clear(); tipB.clear();
	auto dist_ = [&](int n) { const Cell& c = F.cells[static_cast<size_t>(n)]; return hyp(c.i - p.x, c.j - p.z); };
	for (size_t i = 0; i < F.doors.size(); i++)
	{
		if (dist_(F.doors[i]) > 1.9) continue;
		const DoorDef& d = doorDefs()[i];
		tip = d.name;
		if (unlocked(static_cast<int>(i))) { tipB = d.text; if (in_.use || dist_(F.doors[i]) < .55) { audio.play(Sfx::Gate); startRun(static_cast<int>(i)); return; } }
		else for (const DoorDef& e : doorDefs()) if (std::string(e.id) == d.needs) tipB = std::string("Sealed. Finish ") + e.name + " first.";
	}
	for (size_t i = 0; i < F.posts.size(); i++)
	{
		if (dist_(F.posts[i]) > 1.5) continue;
		const Cls c = static_cast<Cls>((static_cast<int>(p.cls) + 1 + static_cast<int>(i)) % 3);
		tip = classDef(c).name; tipB = std::string("E: play as this hero. ") + classDef(c).text;
		if (!in_.use) continue;
		save.cls = c; saveDirty = true;
		setHero(c);
		audio.play(Sfx::Magic);
		burst(p.x, p.y + .8, p.z, classDef(c).color, 26, 4);
		return;
	}
	if (dist_(F.stone) < 1.9) { tip = "The Stone of Deeds"; tipB = "E: read what you have done"; if (in_.use) { fromPause = false; fromHub = true; mode = Mode::Records; focus = 0; audio.play(Sfx::Click); } }
}

void Game::again()
{
	if (!run.lab) { startRun(run.door); return; }
	Run r;
	r.cls = run.cls; r.lab = true; r.plan = {run.plan[0]};
	r.plan[0].seed = static_cast<u32>(rand() * 1e9);
	begin(r);
}

void Game::finish(bool boss_)
{
	if (run.lab || boss_)
	{
		opened.clear();
		if (!run.lab)
		{
			record(true);
			const std::string id = doorDefs()[static_cast<size_t>(run.door)].id;
			if (!save.done(id)) { save.cleared.push_back(id); for (const DoorDef& d : doorDefs()) if (d.needs && id == d.needs) opened = d.name; }
		}
		endScreen(true);
		return;
	}
	run.i++;
	p.hp = std::min(p.max, p.hp + 2);
	enter();
}

void Game::die()
{
	if (!run.lab) { save.hasGhost = true; save.ghostDoor = run.door; save.ghostDepth = std::min(static_cast<int>(run.plan.size()) - 2, run.i); save.ghostCls = run.cls; record(false); }
	endScreen(false);
}

void Game::showMenu()
{
	mode = Mode::Menu; run = Run(); over = 0; cardT = 0;
	setHero(save.cls);
	FloorSpec s;
	s.goal = Goal::Sjeler; s.layout = static_cast<int>(Layout::Stjerne); s.seed = 4;
	loadFloor(s, false);
	fromPause = fromHub = false; focus = 0;
}

void Game::pause(bool on)
{
	if (on && mode == Mode::Play) { mode = Mode::Pause; focus = 0; saveDirty = true; }
	else if (!on && mode == Mode::Pause) { mode = Mode::Play; buttons.clear(); }
}

// ---------------------------------------------------------------- bildet
int Game::foeFrame(const Actor& f) const
{
	const Sheet& s = *f.sheet;
	const bool dies = s.a.count("die") > 0;
	const double q = t + f.ph;
	if (f.st == St::Pile) return R.frame(s, "die", f.dir, fl(f.pileT * 14));
	if (f.st == St::Rise && dies) return R.frame(s, "die", f.dir, fl(f.t / .7 * 6));
	if (f.st == St::Dead && dies) return R.frame(s, "die", f.dir, fl((1 - f.t / (f.type == Foe::Klokkeren ? 1.5 : .5)) * 7));
	if (f.st == St::Wind) return R.frame(s, "atk", f.dir, std::min(3, fl((1 - f.t / f.wl) * 4.6)));
	if (f.st == St::Leap) return R.frame(s, "atk", f.dir, 5);
	if (f.atk > 0) return R.frame(s, "atk", f.dir, 4 + fl((1 - f.atk) * 4));
	if (f.walking) return R.frame(s, "walk", f.dir, fl(q * (f.type == Foe::Druknet ? 5 : 7.5) * std::max(.7, f.D->speed / 2.2)) % 6);
	return R.frame(s, "idle", f.dir, fl(q * 3.2) % 4);
}

int Game::heroFrame() const
{
	const Sheet& s = assets.sheets.at(classDef(p.cls).id);
	if (p.dash > 0) return R.frame(s, "roll", p.dir, fl((1 - p.dash / DashTime) * 8));
	if (p.hit > 0) return R.frame(s, p.cls == Cls::Warrior && p.combo ? (p.combo == 1 ? "atk1" : "atk2") : "atk", p.dir, p.hit > .78 ? fl((1 - p.hit) / .22 * 3) : p.hit > .5 ? 3 + fl((.78 - p.hit) / .28 * 3) : 6 + fl((.5 - p.hit) / .5 * 4));
	if (p.mv > .25) return R.frame(s, "walk", p.dir, fl(p.stride * 8) % 8);
	return R.frame(s, "idle", p.dir, fl(t * 4.5) % 6);
}

/** Rødt forvarsel på gulvet, som fylles til slaget kommer. */
void Game::telegraph(const Actor& f)
{
	const double w = 1 - f.t / f.wl, h = F.cells[static_cast<size_t>(f.safe)].h, c = std::cos(f.dir), s = std::sin(f.dir);
	auto dots = [&](int X, int Y, double k) { return R.dither(X, Y) + .47 < k; };
	auto fill = [&](bool edge, bool full, int X, int Y, double k) { return Ink{R.Red, edge ? 2 : full || dots(X, Y, k) ? 1 : 0}; };
	if (f.move == Move::Hugg)
	{
		const double r = f.reach + .28;
		R.ground(f.x, f.z, h, r, [&](double a, double b, int X, int Y)
		{
			const double d = hyp(a, b), u = (a * s + b * c) / std::max(d, 1e-6);
			if (d > r || u < .41) return Ink{};
			return fill(d > r - .06 || u < .41 + .05 / std::max(.3, d), d < r * w, X, Y, .3);
		});
	}
	else if (f.move == Move::Skudd || f.move == Move::Sprang)
	{
		const bool shot = f.move == Move::Skudd;
		const double L = shot ? 7 : 3.9, W = shot ? .07 : .36;
		R.ground(f.x + s * L / 2, f.z + c * L / 2, h, L / 2 + .4, [&](double a, double b, int X, int Y)
		{
			a += s * L / 2; b += c * L / 2;
			const double u = a * s + b * c, v = std::fabs(a * c - b * s);
			if (u < .35 || u > L || v > W) return Ink{};
			if (shot) return fill(u < L * w, false, X, Y, .4);
			return fill(v > W - .05 || u > L - .07, u < L * w, X, Y, .3);
		});
	}
	else
	{
		const double r = f.move == Move::Bolge ? 2.3 : 1.4;
		R.ground(f.x, f.z, h, r, [&](double a, double b, int X, int Y) { const double d = hyp(a, b); return d > r ? Ink{} : fill(d > r - .07, d < r * w, X, Y, .3); });
	}
}

void Game::drawEffect(Effect& e, double dt)
{
	e.t += dt;
	const double q = e.t / (e.boom ? .28 : .2);
	if (q >= 1) return;
	if (e.boom)
	{
		const double r = .3 + q * 1.2;
		const std::vector<u32>& C = assets.ramp("arc");
		R.ground(e.x, e.z, 0, r, [&](double a, double b, int, int) { const double d = hyp(a, b); return d > r ? Ink{} : d > r - .12 * (1.4 - q) ? Ink{C[q < .5 ? 4 : 2], 2} : Ink{C[2], q < .35 ? 1 : 0}; });
		return;
	}
	const double Rm = e.heavy ? 2.0 : 1.6, head = lerp(-1.1, 1.55, std::min(1., q * 1.7)), tail = 1.9 * (1 - q * .6);
	R.ground(e.x, e.z, 0, Rm, [&](double a, double b, int, int)
	{
		const double r = hyp(a, b), k = (head - wrapAngle(std::atan2(a, b) - e.dir) * e.side) / tail;
		if (r > Rm || k < 0 || k > 1 || r < Rm - .72 * std::pow(1 - k, .7) * (1 - q * .6)) return Ink{};
		return Ink{r > Rm - .07 || k < .15 ? Fire0 : r > Rm - .16 ? Fire1 : e.heavy ? R.Red : Fire2, 2};
	}, e.y);
}

void Game::drawMotes(double dt)
{
	const u32 c = F.theme().mote, d = mix(c, R.Ink0);
	auto pm = [](int a, int b) { return ((a % b) + b) % b; };
	for (size_t i = 0; i < motes.size(); i++)
	{
		auto& m = motes[i];
		m[1] -= dt * m[2] * .035;
		if (m[1] < 0) { m[1] = 1; m[0] = rand(); }
		R.px(pm(fl(m[0] * R.VW + std::sin(t * .6 + static_cast<double>(i)) * 4 - lookX * 24 + lookZ * 24), R.VW), pm(fl(m[1] * R.VH - (lookX + lookZ) * 12), R.VH), i % 3 ? d : c);
	}
}

void Game::draw(double dt)
{
	const bool menu = mode == Mode::Menu || ((mode == Mode::Records || mode == Mode::Settings) && !fromPause && !fromHub);
	// kamera
	const double q = menu ? 1 : 1 - std::exp(-dt * 7);
	double tx = p.x, tz = p.z;
	if (!menu && mouseUsed) { const double a = mouseX * 2 - 1, b = 1 - mouseY * 2; tx += (a - b) * .7; tz += (-a - b) * .7; }
	if (F.spec.hub && !menu) { const double a = tx * .35 + 19.4 * .65, b = tz * .35 + 19.4 * .65; tx = a; tz = b; } // hele rommet og dørene er i bildet
	Actor* B = boss();
	if (B && hyp(B->x - p.x, B->z - p.z) < 10) { tx += (B->x - p.x) * .3 - .6; tz += (B->z - p.z) * .3 - .6; }
	lookX = lerp(lookX, tx, q); lookZ = lerp(lookZ, tz, q); lookY = lerp(lookY, p.y + .7, q);
	shake = std::max(0., shake - dt * 1.8);
	const double sx = rnd((rand() - .5) * shake * 22), sy = rnd((rand() - .5) * shake * 22);
	R.begin(lookX, lookY, lookZ, menu ? -R.VW * .21 : sx, menu ? -14 : sy);

	if (!menu)
	{
		for (const Actor& f : foes) if (f.alive() && f.st != St::Pile) R.shadow(f.x, f.z, groundH(f.x, f.z), .36 * f.sz);
		if (over <= 0) R.shadow(p.x, p.z, groundH(p.x, p.z), .36);
		for (const Candle& l : candles)
		{
			if (l.on) continue;
			const double r = 1.25 + .05 * std::sin(t * 4);
			R.ground(l.x, l.z, l.h, 1.35, [&](double a, double b, int X, int Y) { const double d = hyp(a, b); return d < r && d > r - .07 ? Ink{Fire1, 2} : Ink{Fire1, l.v > 0 && d < 1.25 * l.v && ((X + Y) & 1) ? 1 : 0}; });
		}
		if (over <= 0) for (const Actor& f : foes) if (f.st == St::Wind) telegraph(f);
		for (const Ring& r : rings)
			if (r.r > .3) R.ground(r.x, r.z, 0, r.r + .1, [&](double a, double b, int, int) { const double d = hyp(a, b) - r.r; return d > .1 || d < -.42 ? Ink{} : d > -.04 ? Ink{Fire0, 2} : d > -.18 ? Ink{Fire1, 2} : Ink{Fire2, 1}; });
	}
	if (F.spec.hub) for (size_t i = 0; i < F.doors.size(); i++) R.portal(F.cells[static_cast<size_t>(F.doors[i])], t, unlocked(static_cast<int>(i)));
	else if (!F.theme().boss) R.portal(F.gate_(), t, open || menu);
	if (!menu)
	{
		for (const Actor& f : foes)
		{
			const bool ghost = f.type == Foe::Gjenferd, dies = f.sheet->a.count("die") > 0;
			ActorStyle o;
			if (f.st == St::Dead) o.dissolve = !dies ? 1 - f.t / .5 : f.type == Foe::Klokkeren ? clampd(.6 - f.t, 0, 1) * 1.6 : f.t < .12 ? .6 : 0;
			else if (f.st == St::Rise && !dies) o.dissolve = f.t / .7;
			o.flash = f.flash > 0 ? R.White : 0;
			o.rim = f.st == St::Wind && 1 - f.t / f.wl > .45 && fl(t * 14) % 2 ? R.Red : 0;
			o.fade = ghost; o.ghost = f.type == Foe::Minne;
			R.actor(*f.sheet, foeFrame(f), f.x, f.y + (ghost ? .12 + std::sin(t * 3 + f.ph) * .05 : 0), f.z, o);
			if (f.type == Foe::Minne && f.alive() && rand() < dt * 9) { const double a = rand() - .5, b = rand() - .5; bits.push_back({f.x + a * .6, .3, f.z + b * .6, 0, .9, 0, .9, hexColor("#8df0cc"), 1, true}); }
		}
		for (size_t i = 0; i < F.posts.size(); i++)
		{
			// De to heltene som ikke er i bruk, venter ved bålet
			const Cell& c = F.cells[static_cast<size_t>(F.posts[i])];
			const Sheet& s = assets.sheets.at(classDef(static_cast<Cls>((static_cast<int>(p.cls) + 1 + static_cast<int>(i)) % 3)).id);
			R.shadow(c.i, c.j, c.h, .36);
			R.actor(s, R.frame(s, "idle", std::atan2(20. - c.i, 20. - c.j), fl(t * 4 + static_cast<double>(i) * 2) % 6), c.i, c.h, c.j, ActorStyle());
		}
		if (over <= 0 && mode != Mode::End)
		{
			const Sheet& s = assets.sheets.at(classDef(p.cls).id);
			const u32 cc = classDef(p.cls).color;
			const int fi = heroFrame();
			ActorStyle o;
			o.half = cc;
			if (p.dash > 0) for (const double k : {.6, .3}) R.actor(s, fi, lerp(p.x, p.fx, k), p.y, lerp(p.z, p.fz, k), o);
			const bool blink = p.blink && p.inv > 0 && p.inv < .9 && fl(t * 16) % 2;
			if (!blink || p.inv >= .78) { o.half = 0; o.xray = cc; o.flash = blink ? R.White : 0; }
			R.actor(s, fi, p.x, p.y + (p.dash > 0 ? .12 : 0), p.z, o);
		}
	}
	for (size_t i = 0; i < R.flames.size(); i++) { const Flame& f = R.flames[i]; R.flame(f.x, f.y, f.z, f.s, t, static_cast<double>(i)); }
	for (const Candle& l : candles) if (l.on || l.v > .15) R.flame(l.x, l.h + .86, l.z, l.on ? 1.6 : .4 + l.v, t, l.x);
	for (const Soul& s : souls)
	{
		const double y = groundH(s.x, s.z) + .5 + std::sin(t * 4 + s.x) * .1;
		if (!s.key) { R.glow(s.x, y + .12, s.z, 6, hexColor("#3cc4ae")); R.flame(s.x, y, s.z, .75, t + s.x, 2, "soul"); continue; }
		static const char* Key[] = {".###.....", "#...#....", "#...#####", "#...#.#.#", ".###..#.#"};
		int X, Y;
		R.glow(s.x, y + .25, s.z, 11, hexColor("#f8dc72"));
		R.project(s.x, y + .35, s.z, X, Y);
		for (int pass = 0; pass < 2; pass++) for (int b = 0; b < 5; b++) for (int a = 0; a < 9; a++) if (Key[b][a] == '#') R.px(X - 4 + a, Y - 1 - pass + b, hexColor(pass ? "#f8dc72" : "#7c4c26"));
	}
	for (const Shot& s : shots)
	{
		if (s.kind == 1) { R.glow(s.x, s.y, s.z, 11, s.mine ? assets.ramp("arc")[2] : assets.ramp("ghost")[4]); R.orb(s.x, s.y, s.z, s.mine ? 4 : 3, s.mine ? "arc" : "ghost"); continue; }
		const bool bone = s.kind == 0;
		const double a = s.dir + (bone ? t * 16 : 0), l = bone ? .2 : .36, z = Renderer::depth(s.x, s.y, s.z) - .3;
		int x0, y0, x1, y1;
		R.project(s.x - std::sin(a) * l, s.y, s.z - std::cos(a) * l, x0, y0);
		R.project(s.x + std::sin(a) * l, s.y, s.z + std::cos(a) * l, x1, y1);
		if (!s.mine) R.glow(s.x, s.y, s.z, 8, R.Red);
		R.line(x0, y0 + 1, x1, y1 + 1, z, [&](double) { return R.Ink0; });
		R.line(x0, y0, x1, y1, z, [&](double k) { return bone ? hexColor(k < .15 || k > .85 ? "#fbf3d6" : "#cdb388") : hexColor(k > .8 ? "#fbf7e6" : k < .28 ? "#db5033" : "#c2955f"); });
	}
	for (Effect& e : fx) drawEffect(e, dt);
	fx.erase(std::remove_if(fx.begin(), fx.end(), [](const Effect& e) { return e.t >= (e.boom ? .28 : .2); }), fx.end());
	for (Bit& b : bits)
	{
		b.l -= dt;
		if (b.l <= 0) continue;
		if (!b.fly) b.vy -= dt * 12;
		b.x += b.vx * dt; b.y += b.vy * dt; b.z += b.vz * dt;
		if (!b.fly && b.y < .03 && b.y > -.4 && cellAt(b.x, b.z)) { b.y = .03; b.vy *= -.35; b.vx *= .7; b.vz *= .7; }
		int X, Y;
		R.project(b.x, b.y, b.z, X, Y);
		const double z = Renderer::depth(b.x, b.y, b.z) - .1;
		R.pxz(X, Y, b.c, z);
		if (b.s > 1.1 && b.l > .15) { R.pxz(X + 1, Y, b.c, z); R.pxz(X, Y + 1, mix(b.c, R.Ink0), z); }
	}
	bits.erase(std::remove_if(bits.begin(), bits.end(), [](const Bit& b) { return b.l <= 0; }), bits.end());
	if (has(Rule::Tidevann)) R.water(water, t);
	if (has(Rule::Morke) && !menu) R.dark();
	R.eyes();
	drawMotes(dt);
	if (menu) { R.dim(3); R.portrait(static_cast<int>(save.cls), fl(t * 5) % 6, rnd(R.VW * .73), R.VH / 2 + 62, t); }
	red = std::max(0., red - dt * 2.5);
	ui(dt);
}
}
