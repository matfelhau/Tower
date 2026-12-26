// SPILLET: kamp, fiender, lover, runder og tegningen av hvert bilde. Menyer og HUD ligger i Ui.cpp.
#include "TowerCore.h"
#include "AbilityFx.h"
#include "Ui.h"
#include <ctime>

namespace tower
{
/** De store sjefene. De rokkes ikke av treff. */
static bool grand(const Actor& f) { return f.D->ai == Move::Boss; }
namespace
{
/** Så mye av slaget er igjen når pilen slippes. Før det spenner Hunter buen. */
constexpr double DrawBow = .46;
/** Så lenge en vanlig fiende er satt ut når sverdet bryter angrepet. */
constexpr double StaggerTime = .5;
/** Så lang tid det tar å trekke våpenet eller sette det bort. */
constexpr double DrawTime = .36;
const u32 Fire0 = hexColor("#fffbe0"), Fire1 = hexColor("#ffd36a"), Fire2 = hexColor("#e0702c"), BoneCol = hexColor("#f4e8cc");
/** De som stønner og faller tungt, i stedet for å rasle som bein. */
bool fleshy(Foe t) { return t == Foe::Gast || t == Foe::Druknet || t == Foe::Kaller; }
}

bool Game::init(const u8* data, size_t size, u32 seed)
{
	if (!assets.load(data, size)) return false;
	rng = Rng(seed);
	R.init(assets);
	U.A = &assets;
	for (int i = 0; i < 46; i++) { const double a = spark(), b = spark(); motes.push_back({a, b, .3 + spark()}); }
	resize(1280, 720);
	volumes();
	showMenu();
	return true;
}

/** Hele trinn, så hver piksel blir et rent kvadrat på skjermen. */
void Game::resize(int screenW, int screenH)
{
	pixelScale = std::max(1, rnd(std::min(screenW / 500., screenH / 280.) + .1));
	viewW = std::max(1., static_cast<double>(screenW) / pixelScale); viewH = std::max(1., static_cast<double>(screenH) / pixelScale);
	// Én ekstra kolonne og rad, for bildet vises forskjøvet med en brøkdel av en piksel
	const int w = std::max(320, cei(viewW)) + 1, h = std::max(200, cei(viewH)) + 1;
	if (w != R.VW || h != R.VH) R.size(w, h);
	textScale = std::max(1, rnd(std::min(screenW / 800., screenH / 480.)));
	roomForLarge = screenW / (textScale + 1) >= 640 && screenH / (textScale + 1) >= 360;
	if (save.large && roomForLarge) textScale++;
	const int uw = std::max(560, (screenW + textScale - 1) / textScale), uh = std::max(340, (screenH + textScale - 1) / textScale);
	if (uw != U.W || uh != U.H) U.size(uw, uh);
}

/** Kampen går i faste trinn, uansett bildetid. Bildet vises mellom de to siste trinnene, så bevegelsen er like myk som før. */
void Game::tick(double dt, const Input& in)
{
	// En treg PC skal ikke gi tregere kamp. Lengre hakk enn dette tas ikke igjen, for da kunne helten blitt truffet mens bildet sto stille.
	dt = std::min(dt, .1);
	in_ = in;
	if (in.mouseMoved || in.click || in.attackByMouse) mouseUsed = true;
	if (in.usesPad || (in.attack && !in.attackByMouse)) mouseUsed = false;
	if (in.usesPad) padUsed = true; else if (in.mouseMoved || in.click || in.attack || in.use || hyp(in.moveX, in.moveY) > 0) padUsed = false;
	mouseX = in.mouseX; mouseY = in.mouseY; hasMouse = in.hasMouse;
	pointerX = mouseX * viewW + R.subX; pointerY = mouseY * viewH + R.subY;
	if (in.pause && (mode == Mode::Play || mode == Mode::Pause))
	{
		// Andre knapper i samme bilde skal ikke trykke på menyen som nettopp kom fram
		pause(mode == Mode::Play); in_.back = in_.accept = in_.click = in_.attack = in_.attackByMouse = false;
	}
	else if (const int tab = mode == Mode::Play && !arriving() ? barOver() : -1; tab >= 0 && in.click) { openWindow(tabs()[static_cast<size_t>(tab)].mode); in_ = Input(); }
	else if (std::find(in.open.begin(), in.open.end(), true) != in.open.end() && ((mode == Mode::Play && !arriving()) || mode == Mode::Pause))
	{
		for (size_t i = 0; i < in.open.size(); i++) if (in.open[i]) { openWindow(tabs()[i].mode); break; }
		in_ = Input();
	}
	if (mode == Mode::Play) skipArrival();
	if (mode == Mode::Play && in_.dash) dash();
	if (mode == Mode::Play) for (int i = 0; i < SlotCount; i++) if (in_.cast[static_cast<size_t>(i)]) cast(p, i);
	score();
	// Et trykk gjelder i ett trinn, og venter hvis dette bildet er for kort til et trinn
	const Mode before = mode;
	pressed.click |= in_.click; pressed.use |= in_.use; pressed.attack |= in_.attack;
	const bool click = in_.click, use = in_.use, attack = in_.attack;
	for (slack += pace(dt); slack >= Beat - 1e-9; slack -= Beat)
	{
		in_.click = pressed.click; in_.use = pressed.use; in_.attack = attack || pressed.attack; pressed = Input();
		for (Player& h : party) { h.ox = h.x; h.oy = h.y; h.oz = h.z; }
		step(Beat);
	}
	in_.attack = attack; in_.click = click && mode == before; in_.use = use && mode == before; in_.accept &= mode == before;
	if (mode != Mode::Play) pressed = Input();
	save.pending = run.lab || run.paid ? 0 : run.souls;

	const std::array<Player, 5> real = party;
	const double k = slack / Beat;
	for (Player& h : party) if (hyp(h.x - h.ox, h.z - h.oz) < .5) { h.x = lerp(h.ox, h.x, k); h.y = lerp(h.oy, h.y, k); h.z = lerp(h.oz, h.z, k); }
	const std::array<Player, 5> shown = party;
	draw(held() && mode != Mode::Ask ? 0 : dt);
	// En meny kan ha byttet helt eller etasje mens bildet ble tegnet. Bare plassen settes tilbake, og bare hvis den er urørt.
	for (size_t i = 0; i < party.size(); i++) if (hyp(party[i].x - shown[i].x, party[i].z - shown[i].z) == 0) { party[i].x = real[i].x; party[i].y = real[i].y; party[i].z = real[i].z; }
}

/** Velger musikk etter hvor vi er, og hvor mange fiender som er våkne i nærheten. */
void Game::score()
{
	const bool outside = mode != Mode::Play && !held(), home = F.spec.hub || outside;
	double n = 0;
	if (mode == Mode::Play && !home) for (const Actor& f : foes) if (f.alive() && f.st != St::Idle && f.st != St::Pile && f.type != Foe::Dukke) n += near(f.x, f.z).volume;
	if (mode == Mode::Play) danger = n > 0;
	const bool dead = p.hp <= 0 && (over > 0 || mode == Mode::End);
	audio.setMusic(dead ? Audio::Silence : home ? Audio::Hearth : F.spec.goal == Goal::Boss && !open ? (arriveT < 0 || (arriving() && arriveT < 1) ? Audio::Silence : F.spec.boss == Foe::Kormester ? song.on ? Audio::Chapel : Audio::Silence : F.spec.boss == Foe::Dronning ? Audio::Drowned : Audio::Boss) : F.spec.theme == Theme::Celler ? Audio::Cells : Audio::Floors);
	audio.setTension(n / 2.5);
	audio.setWater((court.level - 1) / 2.);
	audio.setDoor(openDoor());
}

/** Hvor den nærmeste åpne døren høres fra. Stille når ingen er åpen. */
Spot Game::openDoor() const
{
	Spot best{0, 0};
	if (mode != Mode::Play && mode != Mode::Ask) return best;
	for (size_t i = 0; i < F.doors.size(); i++) if (const Spot s = near(F.doors[i].x(), F.doors[i].z()) * swing[i]; s.volume > best.volume) best = s;
	return best;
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
	foes.clear(); shots.clear(); souls.clear(); pots.clear(); rings.clear(); bits.clear(); fx.clear(); spells.clear(); candles.clear();
	laterT = 0; hits.clear(); floorNo++; drops.clear(); atDrop = -1; luck = Rng(spec.seed ^ 0x6ea2u); if (spec.hub) { gains.clear(); purse = Purse(); }
	clearEchoes();
	for (Player& h : party) h.rainT = h.shieldT = h.shield = 0; // evner blir igjen i etasjen de ble brukt
	while (heroes > 1 && party[static_cast<size_t>(heroes - 1)].guest) party[static_cast<size_t>(--heroes)] = Player(); // fangene går sin egen vei
	F = spec.hub ? buildHub(static_cast<int>(save.gear.items.size()), std::any_of(save.gear.items.begin(), save.gear.items.end(), [](const Item& q) { return q.rarity == Rarity::Legendary; })) : buildFloor(spec);
	Rng r(spec.seed);
	got = 0; open = false; ft = 0; tideN = 0; win = 0; laterT = 0;
	if (realRun) saveDirty = true; // sjelene fra etasjen før er trygge selv om spillet stopper
	water = has(Rule::Tidevann) ? -1 : -9;
	R.build(F);
	horde = Horde(); spree = Streak(); song = Song(); court = Court(); roster = Roster(); heist = Heist(); latches.assign(F.bars.size(), Latch()); speech.clear(); alarmed = false;
	pots = F.pots;
	for (const int n : F.lights) { const Cell& c = F.cells[static_cast<size_t>(n)]; candles.push_back({static_cast<double>(c.i), static_cast<double>(c.j), c.h, 0, false}); }
	swing.assign(F.doors.size(), 0); chains.assign(F.doors.size(), 1); way.clear(); leaving = -1; leaveT = 0; fade = 1; unlockT = 0; training = false; lastRoom = -9; roomT.fill(-99); close = hover = -1;
	for (Player& h : party) h.drawn = spec.hub ? 0 : 1;
	if (spec.hub)
	{
		for (Candle& l : candles) { l.on = true; l.v = 1; R.addLight({l.x, 2, l.z, 1.2, 8, false}); }
		const Cell& a = F.cells[static_cast<size_t>(F.altar)];
		R.addLight({static_cast<double>(a.i), 1.9, static_cast<double>(a.j), 1., 7, true});
		for (size_t i = 0; i < F.doors.size(); i++)
		{
			// En dør som nettopp ble vunnet, mister lenkene mens helten ser på
			const bool fresh = !opened.empty() && opened == doorDefs()[i].name;
			chains[i] = unlocked(static_cast<int>(i)) && !fresh ? 0 : 1;
			if (fresh) unlockT = 1.3;
			if (chains[i] <= 0) R.addLight({F.doors[i].x() + (F.doors[i].fx ? .8 : 0), 1.2, F.doors[i].z() + (F.doors[i].fx ? 0 : .8), .6, 3.2, true});
		}
		for (const std::array<int, 2>& q : {std::array<int, 2>{-1, 0}, {2, 1}}) spawn(Foe::Dukke, F.rooms[2].cx + q[0], F.rooms[2].cz + q[1]);
		for (const int q : F.posts) F.cells[static_cast<size_t>(q)].solid = F.cells[static_cast<size_t>(q)].bare = true;
	}
	const Cell& s = F.start_();
	for (Player& h : party) h.ctl = Control();
	for (Player& h : party) h.mired = h.numb = 0;
	p.x = s.i; p.z = s.j; p.y = s.h; p.safe = F.start; p.dash = 0; p.inv = 1.5; p.blink = p.wet = false;
	for (int i = 1; i < heroes; i++) { Player& h = party[static_cast<size_t>(i)]; h.safe = F.start; h.dash = 0; h.inv = 1.5; h.blink = h.wet = h.down = false; h.hp = std::max(1, h.hp); place(h); }
	for (const FoeSpawn& f : F.foes)
	{
		Actor& e = foes[static_cast<size_t>(spawn(f.type, F.cells[static_cast<size_t>(f.cell)].i, F.cells[static_cast<size_t>(f.cell)].j))];
		// Mestere: gullkant, mer liv, raskere, og tre sjeler
		if (f.type != Foe::Skalle && f.type != Foe::Vokter && f.type != Foe::Sanger && f.type != F.spec.boss && r.next() < (spec.grade ? .09 + .03 * spec.grade : spec.depth > 1 ? .06 : 0) + (spec.road == Road::Gear ? .08 : 0)) { e.elite = true; e.hp = e.max = e.max * 2 + 1; }
		if (run.endless && realRun) teach(e, r);
	}
	if (realRun) { christen(); burgle(); }
	if (save.hasGhost && realRun && save.ghostDoor == run.door && save.ghostDepth == spec.depth && !F.theme().boss)
	{
		std::vector<int> l;
		for (size_t n = 0; n < F.cells.size(); n++) { const Cell& c = F.cells[n]; if (c.isFree() && c.room >= 0 && c.room != s.room && !c.keep) l.push_back(static_cast<int>(n)); }
		if (!l.empty()) { const Cell& c = F.cells[static_cast<size_t>(r.pick(l))]; spawn(Foe::Minne, c.i, c.j); }
	}
	expectBoss();
	lookX = p.x; lookZ = p.z; lookY = 0;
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
	f.sheet = &assets.sheets.at(f.cls >= 0 ? std::string("m_") + classDef(static_cast<Cls>(f.cls)).id : type == Foe::Vokter && F.spec.theme == Theme::Celler ? "jailer" : type == Foe::Sanger ? "singergold" : D.id);
	if (type == Foe::Sanger)
	{
		static const char* const Dress[] = {"singergold", "singerred", "singergreen"};
		f.part = static_cast<int>(std::count_if(foes.begin(), foes.end(), [](const Actor& e) { return e.type == Foe::Sanger; })) % 3;
		f.sheet = &assets.sheets.at(Dress[f.part]);
	}
	f.x = x; f.z = z; f.y = type == Foe::Dronning ? CourtFloor - 4.6 : 0; f.under = type == Foe::Dronning;
	f.hp = f.max = D.hp + run.loop * (type == Foe::Minne || D.ai == Move::Boss ? 8 : 1) + stairLife(type);
	f.st = rise ? St::Rise : St::Idle; f.t = rise ? .7 : rand() * 2;
	f.dir = rand() * Tau; f.ph = rand() * 9; f.safe = std::max(0, at(rnd(x), rnd(z)));
	f.voice = 2 + rand() * 8; f.reach = ranged ? 6.5 : D.reach; f.shot = D.shot; f.sz = D.size; f.wl = 1; f.clear = true;
	if (type == Foe::Vokter && F.spec.goal == Goal::Boss) f.hp = f.max = 16 + stairLife(type);
	foes.push_back(f);
	return static_cast<int>(foes.size()) - 1;
}

void Game::field()
{
	for (int i = 0; i < heroes; i++)
	{
		const Player& h = party[static_cast<size_t>(i)];
		const Cell* c = cellAt(h.x, h.z);
		paths[static_cast<size_t>(i)] = flood(F.cells, c ? at(c->i, c->j) : h.safe);
	}
}

std::vector<Player*> Game::standing()
{
	std::vector<Player*> l;
	for (int i = 0; i < heroes; i++) if (!party[static_cast<size_t>(i)].down) l.push_back(&party[static_cast<size_t>(i)]);
	return l;
}

/** Den nærmeste helten som står. Er alle nede, er det den spilleren styrer. */
Player& Game::nearest(double x, double z)
{
	Player* best = &p;
	double d = 1e9;
	for (int i = 0; i < heroes; i++) { Player& h = party[static_cast<size_t>(i)]; const double e = hyp(h.x - x, h.z - z); if (!h.down && e < d) { d = e; best = &h; } }
	return *best;
}

/** Hvem fienden går etter. Den bytter bare når noen er klart nærmere, og aldri midt i et angrep. */
Player& Game::prey(Actor& f, double dt)
{
	Player& now = party[static_cast<size_t>(f.prey < heroes ? f.prey : 0)];
	f.mind -= dt;
	if (heroes > 1 && (now.down || (f.mind <= 0 && f.st != St::Wind && f.st != St::Leap)))
	{
		f.mind = .5;
		Player& near_ = nearest(f.x, f.z);
		if (now.down || hyp(near_.x - f.x, near_.z - f.z) < hyp(now.x - f.x, now.z - f.z) * .75) { f.prey = who(near_); return near_; }
	}
	f.prey = who(now);
	return now;
}

/** En helt til ved siden av den spilleren styrer. Styringen settes i ctl. */
Player& Game::join(Cls c)
{
	Player& h = party[static_cast<size_t>(std::min(heroes, static_cast<int>(party.size()) - 1))];
	heroes = std::min(heroes + 1, static_cast<int>(party.size()));
	h = Player(); h.cls = c; h.hp = h.max = classDef(c).hp + stat(h, Stat::Hearts);
	h.safe = p.safe; h.inv = 1.5;
	place(h);
	field();
	return h;
}

/** Setter en helt på en ledig plass ved den spilleren styrer. */
void Game::place(Player& h)
{
	h.x = p.x; h.z = p.z; h.y = p.y;
	const double a0 = who(h) * 2.4;
	for (int i = 0; i < 12; i++) { const double a = a0 + i * Tau / 12, x = p.x + std::cos(a) * .9, z = p.z + std::sin(a) * .9; if (stand(x, z)) { h.x = x; h.z = z; break; } }
}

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
		const double a = spark() * Tau, s = spark() * sp, vy = 1 + spark() * sp, l = .4 + spark() * .4;
		bits.push_back({x, y, z, std::cos(a) * s, vy, std::sin(a) * s, l, c, .6 + spark() * 1.1, false});
	}
}

bool Game::lit(const Actor& f) const
{
	return std::any_of(candles.begin(), candles.end(), [&](const Candle& l) { return l.on && hyp(l.x - f.x, l.z - f.z) < 3.4; });
}

void Game::hitFoe(Actor& f, Player& h, int dmg, double dx, double dz, double knock)
{
	if (!f.inReach() || f.st == St::Rise) return;
	const double l = std::max(hyp(dx, dz), 1e-6);
	const Sfx sound = dmg > 1 ? Sfx::Crush : h.cls == Cls::Warrior ? Sfx::Hit : Sfx::Stick;
	if (f.type == Foe::Dukke) { f.flash = .1; audio.play(Sfx::Stick); burst(f.x, 1, f.z, Fire1, 7, 2.5); kick(.06, .03); return; }
	if (f.type == Foe::Vakt && f.st == St::Chase && -(dx * std::sin(f.dir) + dz * std::cos(f.dir)) / l > .3)
	{
		// Skjoldet tar slag forfra. Tunge slag slår det til side.
		audio.play(Sfx::Block);
		burst(f.x + std::sin(f.dir) * .4, .9, f.z + std::cos(f.dir) * .4, Fire1, 8, 3);
		kick(.08, .03);
		f.kx = dx / l * knock * .3; f.kz = dz / l * knock * .3;
		// Tredje slag på rad slår skjoldet til side, så bue og stav også kommer gjennom
		if (dmg > 1 || ++f.blocks >= 3) { f.blocks = 0; f.st = St::Rest; f.t = 1.1; }
		return;
	}
	if (f.ward > 0 && f.st != St::Pile)
	{
		// Beinskjoldet tar hele slaget, så mange små treff bryter det fortere enn ett stort
		f.ward--; f.flash = .05; f.kx = dx / l * knock * .4; f.kz = dz / l * knock * .4;
		audio.play(f.ward ? Sfx::Block : Sfx::Bone, near(f.x, f.z)); burst(f.x, f.y + .9, f.z, BoneCol, 12, 4);
		if (f.st == St::Idle) { f.st = St::Chase; f.prey = who(h); pack(f); }
		meet(f);
		return;
	}
	if (lit(f)) dmg *= 2;
	if (!h.guest) dmg += run.grown / 2;
	if (!h.guest) dmg += spreeDmg();
	if (skill(h, Stat::Rage) && h.hp <= 2) dmg++;
	if (skill(h, Stat::Giant) && (f.elite || f.type == Foe::Vokter || grand(f))) dmg++;
	if (chance(stat(h, Stat::Crit) + (f.burn > 0 ? stat(h, Stat::Soulfire) : 0)))
	{
		dmg *= skill(h, Stat::CritDmg) ? 3 : 2;
		burst(f.x, f.y + 1.1 * f.sz, f.z, Fire1, 10, 4);
		if (skill(h, Stat::Leech) && !quiet && ++h.crits % 10 == 0) heal(h, 1);
	}
	if (f.st == St::Pile) { f.hp = 0; kill(f, &h); return; }
	if (skill(h, Stat::Knock)) knock *= 1.5;
	f.hp -= dmg; f.flash = .07; f.jolt = 1; f.joltX = (dx - dz) / l * (grand(f) ? 1.5 : dmg > 1 ? 12 : 8);
	const double w = grand(f) ? .08 : f.part >= 0 ? .3 : f.sz > 1.3 ? .35 : f.type == Foe::Druknet ? .6 : 1;
	f.kx = dx / l * knock * w; f.kz = dz / l * knock * w;
	burst(f.x, f.y + .8 * f.sz, f.z, f.type == Foe::Druknet ? hexColor("#8fe0b0") : f.type == Foe::Gjenferd ? hexColor("#c4ceff") : BoneCol, dmg > 1 ? 14 : 8);
	audio.play(sound);
	if (skill(h, Stat::Burn) && f.burn <= 0) { f.burn = 1.4; f.fire = stat(h, Stat::Burn); f.burnBy = who(h); }
	if (skill(h, Stat::Frost)) { freeze(f.x, f.z, 1.1, 1.6); f.cold = 2; f.chill = stat(h, Stat::Frost) > 1 ? .2 : .6; }
	if (skill(h, Stat::Execute) && f.hp == 1 && f.max > 2) f.hp = 0;
	// Liv av treff går langsomt med vilje. Dette er den eneste kilden til liv per treff, så taket er ett hjerte per femten
	if (skill(h, Stat::Lifesteal) && !quiet && ++h.strikes >= lifeEvery(h)) { h.strikes = 0; heal(h, 1); }
	if (!quiet) f.charred = false;
	echoHit(f, h);
	kick(quiet ? .04 : dmg > 1 ? .22 : .1, dmg > 1 ? .08 : .045);
	if (!grand(f)) f.stun = (dmg > 1 ? .28 : .14) * (skill(h, Stat::Knock) ? 1.8 : 1);
	wound(f, dmg);
	if (f.type == Foe::Tyv) spill(f);
	if (f.st == St::Idle) { f.st = St::Chase; f.prey = who(h); pack(f); }
	meet(f);
	if (f.st == St::Wind && dmg > 1 && !grand(f) && f.type != Foe::Vokter && f.move < Move::Kast) { f.st = St::Rest; f.t = .5; }
	if (f.hp > 0) return;
	if (has(Rule::Gjenreis) && !f.horde && f.named < 0 && !f.shade && (f.type == Foe::Skjelett || f.type == Foe::Bueskytter))
	{
		f.st = St::Pile; f.t = 4.5; f.pileT = 0;
		audio.play(Sfx::Bone);
		burst(f.x, f.y + .5, f.z, BoneCol, 16);
	}
	else kill(f, &h);
}

void Game::kill(Actor& f, Player* h)
{
	f.st = St::Dead;
	f.t = grand(f) ? 1.5 : .5;
	if (!grand(f)) burst(f.x, f.y + .6, f.z, BoneCol, 22, 5);
	audio.play(F.spec.goal == Goal::Boss && f.type == F.spec.boss ? Sfx::Roar : f.part >= 0 ? Sfx::Hush : f.D->fly ? Sfx::Fade : fleshy(f.type) ? Sfx::Slump : Sfx::Collapse, near(f.x, f.z));
	if (h)
	{
		if (skill(*h, Stat::Blood) && ++run.blood % 12 == 0) heal(*h, 1);
		if (skill(*h, Stat::KillDash)) h->dcd = 0;
	}
	if (f.trick == Trick::Burst && fuses.size() < 40) fuses.push_back({f.x, f.z, 0});
	dropped(f);
	if (f.part >= 0) hushed(f);
	Player& by = party[static_cast<size_t>(h ? who(*h) : f.burnBy)];
	echoKill(f, by);
	if (f.burn > 0 && skill(by, Stat::Contagion))
	{
		// Bålet kan tenne det neste. Hver fiende dør bare én gang, så det tar alltid slutt
		f.burn = 0;
		fx.push_back({true, f.x, f.y, f.z, 0, 1, false, 0});
		burst(f.x, f.y + .6, f.z, Fire1, 18, 5);
		audio.play(Sfx::Flame, near(f.x, f.z));
		const double x = f.x, z = f.z;
		for (size_t i = 0; i < foes.size(); i++) if (foes[i].alive() && hyp(foes[i].x - x, foes[i].z - z) < 1.9) hitFoe(foes[i], by, 1, foes[i].x - x, foes[i].z - z, 4);
	}
}

int Game::lifeEvery(const Player& h) const
{
	// Talentet er sterkt. Gear alene er en liten hjelp, og mindre for dem som slår på avstand, siden de treffer oftere
	const int own = save.tree(h.cls).stat(Stat::Lifesteal), worn = save.gear.stat(h.cls, Stat::Lifesteal);
	return own ? 15 - worn : (classDef(h.cls).melee ? 52 : 80) - 10 * worn;
}

void Game::heal(Player& h, int n)
{
	if (h.down || h.hp >= h.max || n < 1) return;
	h.hp = std::min(h.max, h.hp + n);
	burst(h.x, h.y + 1, h.z, hexColor("#ff5038"), 18, 3);
}

void Game::tallyFirst(const std::string& what)
{
	// Dager siden 1970, så tallet får plass i en teller
	if (counts() && !save.stats.count.count(what)) save.stats.count[what] = static_cast<int>(std::time(nullptr) / 86400);
}

void Game::tallyTop(const std::string& what, int n)
{
	if (counts()) { int& best = save.stats.count[what]; best = std::max(best, n); }
}

/** Første gang en fiende har sett helten, eller blir truffet. */
void Game::meet(Actor& f)
{
	if (f.met) return;
	f.met = true;
	if (f.named >= 0) { tallyFirst(std::string("first.named.") + namedDef(f.named).id); return; }
	tallyFirst(std::string("first.foe.") + f.D->id); tally(std::string("seen.") + f.D->id + "." + F.theme().id);
	if (F.spec.goal == Goal::Boss && f.type == F.spec.boss) { fight = run.time; tally(std::string("fights.boss.") + f.D->id); }
}

void Game::wound(Actor& f, int n)
{
	if (save.numbers && hits.size() < 60) hits.push_back({f.x, f.y + 1.6 * f.sz, f.z, .8, n});
	run.dealt += n; run.top = std::max(run.top, n); tally("damage", n); tally(std::string("dealt.foe.") + f.D->id, n);
}

void Game::dropped(Actor& f)
{
	if (F.spec.goal == Goal::Boss && f.type == F.spec.boss) fight = run.time - fight;
	run.kills[f.D->id]++;
	if (!F.spec.hub) streak();
	const Cell& c = F.cells[static_cast<size_t>(f.safe)];
	const bool master = F.spec.goal == Goal::Boss && f.type == F.spec.boss;
	if (f.type == Foe::Vokter && !master) souls.push_back({static_cast<double>(c.i), static_cast<double>(c.j), 0, true, false});
	else if (f.type == Foe::Minne)
	{
		for (int i = 0; i < heroes; i++) party[static_cast<size_t>(i)].hp = party[static_cast<size_t>(i)].max;
		save.hasGhost = false; saveDirty = true;
		say("The memory lets go", "You are fully healed.");
		audio.play(Sfx::Bell);
	}
	else if (master)
	{
		kick(.8, .25);
		audio.play(Sfx::Fallen);
		slowDown(); f.flash = .02; // ellers blir sjefen stående hvit mens alt går sakte
		for (Actor& e : foes) if (e.alive() && &e != &f) kill(e);
		burst(f.x, 1.4, f.z, hexColor("#ffb14d"), 70, 9);
		win = 1.9;
		run.souls += grand(f) ? 25 : 12;
	}
	else if (f.type == Foe::Tyv) { burstSack(f); return; }
	else if (laid(f)) return;
	else if (f.horde) thinned(f);
	if (master) { take(rollItem(luck, run.cls, tier(), Rarity::Rare)); earn(20 + 10 * std::min(tier(), 8), 2); } // etasjen er snart slutt, så helten får den med en gang
	else if (!f.horde && F.spec.goal != Goal::Boss && f.type != Foe::Minne && luck.next() < (f.elite || f.type == Foe::Vokter ? .15 : .05) * scarce()) drop(c.i, c.j);
	if (!master && !f.horde && f.type != Foe::Minne && f.type != Foe::Vokter) { const double a = rand(), b = rand(); for (int i = 0; i < (f.elite ? 3 : 1); i++) souls.push_back({c.i + (a - .5) * .3 + i * .25, c.j + (b - .5) * .3, -i * .12, false, false}); }
}

bool Game::hurt(Player& h, int n, const std::string& why)
{
	if (h.down || h.inv > 0 || h.dash > 0 || mode != Mode::Play || over > 0 || win > 0 || arriving()) return false;
	if (run.endless) n += fl(std::max(0, run.i - 14) / 30. + rand()); // høyere oppe slår de oftere og oftere hardere, uten et brått hopp
	if (h.shield > 0)
	{
		h.shield--; h.inv = .5;
		audio.play(Sfx::Block, near(h.x, h.z)); burst(h.x, h.y + .9, h.z, BoneCol, 16, 4);
		return true;
	}
	if (chance(std::min(60, stat(h, Stat::Armor) + (h.dance > 0 ? stat(h, Stat::Dance) : 0)))) { h.inv = .4; audio.play(Sfx::Block, near(h.x, h.z)); return true; }
	if (!h.guest) tally("hits taken");
	for (int i = 0; i <= static_cast<int>(Foe::Dukke); i++) if (!h.guest && why == foeDef(static_cast<Foe>(i)).name) tally(std::string("taken.foe.") + foeDef(static_cast<Foe>(i)).id, n);
	h.hp -= n; h.inv = skill(h, Stat::Steady) ? 1.7 : .9; h.blink = true; if (&h == &p) red = 1;
	audio.play(Sfx::Hurt);
	kick(.35, .09);
	burst(h.x, h.y + .8, h.z, hexColor("#ff5038"), 14);
	if (h.hp <= 0 && skill(h, Stat::LastBreath) && !run.saved && !run.lab) { run.saved = true; h.hp = 1; h.inv = 1.6; say("Last Breath", ""); blast(h, 3, 1); }
	if (h.hp <= 0) 
	{
		h.down = true; h.hit = h.dash = 0; h.land = false;
		burst(h.x, h.y + .7, h.z, BoneCol, 50, 6); audio.play(Sfx::Death, near(h.x, h.z));
		// Runden er tapt først når ingen står igjen
		if (std::none_of(party.begin(), party.begin() + heroes, [](const Player& q) { return !q.down && !q.guest; })) { over = 1.1; cause = why; }
	}
	return true;
}

// ---------------------------------------------------------------- spilleren
double Game::aim(const Player& h)
{
	const ClassDef& C = classDef(h.cls);
	if (h.ctl.aims) return h.ctl.dir;
	if (&h == &p && mouseUsed && !useBot) { double x, z; R.toWorld(pointerX, pointerY, h.y + .6, x, z); return std::atan2(x - h.x, z - h.z); }
	const double range = C.melee ? 3 : C.range;
	double best = 1e9, dir = h.dir;
	for (const Actor& f : foes)
	{
		const double d = hyp(f.x - h.x, f.z - h.z), a = std::atan2(f.x - h.x, f.z - h.z);
		if (!f.inReach() || d > range) continue;
		const double s = d + std::fabs(wrapAngle(a - h.dir)) * 1.2;
		if (s < best) { best = s; dir = a; }
	}
	return dir;
}

/** Starter slaget. Det treffer først i release(), når våpenet er på vei fram. */
void Game::attack(Player& h)
{
	const ClassDef& C = classDef(h.cls);
	if (h.cd > 0 || h.dash > 0 || over > 0 || h.down || peaceful()) return;
	h.dir = aim(h);
	h.combo = t - h.last < .95 ? (h.combo + 1) % 3 : 0;
	h.chain = h.combo > 0 || (h.hit > 0 || t - h.last < C.cool * 1.3);
	h.last = t;
	h.heavy = C.melee && h.combo == 2;
	h.cd = C.cool * (1 - stat(h, Stat::Haste) / 100.) / (1 + spreeSpeed(h) / 100.) * (h.heavy ? 1.45 : 1); h.dur = std::min(h.cd, h.heavy ? .48 : C.melee ? .34 : .4);
	if (h.cls == Cls::Hunter) h.dur = h.cd;
	h.hit = 1; h.side = h.combo % 2 ? -1 : 1; h.land = true; h.want = 0;
	if (!h.guest) tally(C.melee ? "swings" : h.cls == Cls::Wizard ? "bolts" : "arrows");
	if (C.melee) audio.play(h.heavy ? Sfx::Heavy : Sfx::Swing, near(h.x, h.z));
	else if (h.cls == Cls::Hunter) audio.play(Sfx::Draw, near(h.x, h.z));
}

/** De tunge fullfører angrepet selv om sverdet treffer. */
static bool sturdy(const Actor& f) { return f.elite || f.type == Foe::Vakt || f.type == Foe::Vokter || f.type == Foe::Minne || grand(f); }

void Game::release(Player& h)
{
	const ClassDef& C = classDef(h.cls);
	h.land = false; h.face = h.dir;
	const bool third = h.combo == 2;
	if (!C.melee && (h.ctl.aims || (&h == &p && mouseUsed))) h.dir = aim(h);
	const double dx = std::sin(h.dir), dz = std::cos(h.dir);
	if (!C.melee) smashAll(h.x, h.z, .6, h.dir, .8); // det som står helt inntil helten, er for nært til at skuddet treffer
	if (C.melee)
	{
		h.lx = dx * (h.heavy ? 6 : 3.4); h.lz = dz * (h.heavy ? 6 : 3.4);
		fx.push_back({false, h.x, h.y + .95, h.z, h.dir, h.side, h.heavy, 0});
		for (Actor& f : foes)
		{
			const double x = f.x - h.x, z = f.z - h.z, d = hyp(x, z);
			if (d < C.reach * reach(h) + (f.sz - 1) * .5 + (h.heavy ? .3 : 0) && (d < .6 || std::fabs(wrapAngle(std::atan2(x, z) - h.dir)) < (h.heavy ? 1.7 : C.arc)) && !barred(h.x, h.z, f.x, f.z))
			{
				hitFoe(f, h, (h.heavy ? C.heavy : C.dmg) + (third ? stat(h, Stat::Third) : 0), x, z, h.heavy ? C.heavyKnock : C.knock);
				// Den som står tett på, tar større sjanser. Derfor bryter sverdet angrepet til alle som ikke er tunge.
				if (f.st == St::Wind && !sturdy(f)) { f.st = St::Rest; f.t = StaggerTime; }
			}
		}
		smashAll(h.x, h.z, C.reach * reach(h) + .15, h.dir, h.heavy ? 1.7 : C.arc);
		if (h.heavy) burst(h.x + dx * 1.2, h.y + .1, h.z + dz * 1.2, hexColor("#8b7467"), 10, 2.5);
		extras(h, third); echoStrike(h);
		return;
	}
	audio.play(h.cls == Cls::Wizard ? Sfx::Magic : Sfx::Shot, near(h.x, h.z));
	Shot s{};
	s.mine = true; s.by = who(h); s.dmg = C.dmg + (third ? stat(h, Stat::Third) : 0); s.pierce = C.pierce; s.splash = C.splash * (skill(h, Stat::Bounce) ? 1.35 : 1); s.knock = C.knock; s.life = C.range / C.shot * reach(h); s.kind = h.cls == Cls::Wizard ? 1 : 2;
	const double out = hugged(h) ? 0 : .55;
	shoot(h.x + dx * out, h.z + dz * out, h.dir, C.shot, s);
	h.lx = -dx * 1.8; h.lz = -dz * 1.8;
	extras(h, third); echoStrike(h);
}

/** Ferdighetene som følger med hvert tredje angrep, uansett helt. */
void Game::extras(Player& h, bool third)
{
	if (!third) return;
	const double dx = std::sin(h.dir), dz = std::cos(h.dir);
	if (skill(h, Stat::Bolt))
	{
		Shot s{};
		s.mine = true; s.by = who(h); s.dmg = 1; s.splash = skill(h, Stat::Bounce) ? 1.6 : 1.2; s.knock = 4; s.life = 1; s.kind = 1;
		shoot(h.x + dx * .5, h.z + dz * .5, h.dir, 9, s);
		audio.play(Sfx::Magic, .7);
	}
	if (skill(h, Stat::Throw))
		for (int i = skill(h, Stat::Volley) ? -1 : 0; i <= (skill(h, Stat::Volley) ? 1 : 0); i++)
		{
			Shot s{};
			s.mine = true; s.by = who(h); s.dmg = 1; s.pierce = 1 + stat(h, Stat::Pierce); s.knock = 4; s.life = .6 * reach(h); s.kind = 3;
			shoot(h.x + dx * .5, h.z + dz * .5, h.dir + (skill(h, Stat::Volley) ? i * .3 : .12), 14, s);
		}
	if (skill(h, Stat::Whirl)) blast(h, 2.1, 1);
}

void Game::smash(Pot& q, double dx, double dz, bool mine)
{
	static const char* const Shard[5][2] = {{"#b0683c", "#7c4438"}, {"#9a6b40", "#5e3d28"}, {"#8a5a34", "#8a8f98"}, {"#8a5a34", "#e6b33e"}, {"#8a5a34", "#e6b33e"}};
	if (t < q.shut) return;
	q.gone = true;
	for (int i = 0; i < 16; i++)
	{
		if (bits.size() >= 220) bits.erase(bits.begin());
		const double a = spark() * Tau, s = spark() * 2.2, u = spark(), up = 1.2 + spark() * 2.6, l = .5 + spark() * .5;
		bits.push_back({q.x + std::cos(a) * .15, .15 + u * .6, q.z + std::sin(a) * .15, std::cos(a) * s + dx * 1.6, up, std::sin(a) * s + dz * 1.6, l, hexColor(Shard[q.kind][i % 3 == 0]), 1 + spark(), false});
	}
	audio.play(q.kind > 2 ? Sfx::Chest : q.kind ? Sfx::Crate : Sfx::Smash, near(q.x, q.z));
	kick(.05, 0);
	if (!mine) return;
	tally("broken");
	if (q.kind > 2) { Rng own(F.spec.seed + static_cast<u32>(rnd(q.x * 97) * 389 + rnd(q.z * 97))); const int g = 3 + 2 * std::min(tier(), 8) + own.range(0, 4); const bool rich = q.glow && q.road != Road::Souls; earn(rich ? g * 3 : g, rich || own.next() < .5 ? 1 : 0); } // egne tall, så det ikke endrer hva slags gear som faller
	if (q.road == Road::Gear) { run.vowed++; drop(q.x, q.z, Rarity::Rare); }
	else if (q.kind > 2 && q.road == Road::None && ((q.glow && !run.endless) || luck.next() < .7 * scarce())) drop(q.x, q.z, q.rich ? Rarity::Rare : Rarity::Common);
	// En kiste har alltid noe i seg
	if (!run.lab && (q.kind > 2 || rand() < .22)) for (int i = 0; i < q.loot; i++) souls.push_back({q.x + (i ? spark() - .5 : 0), q.z + (i ? spark() * .8 : 0), -i * .05, false, false, true});
}

void Game::smashAll(double x, double z, double r, double dir, double half)
{
	for (Pot& q : pots)
	{
		const double dx = q.x - x, dz = q.z - z, d = hyp(dx, dz);
		if (!q.gone && !caged(q.x, q.z) && d < r + .2 && (d < .6 || std::fabs(wrapAngle(std::atan2(dx, dz) - dir)) < half)) smash(q, dx / std::max(d, .01), dz / std::max(d, .01));
	}
}

/**
 * En fiende møter det som står på gulvet. Krukker og kasser tråkker den ned. En kiste er det bare helten som åpner,
 * så den glir langs kanten mot (tx, tz). Er det ikke plass til det, klatrer den over etter et sekund.
 */
void Game::pass(Actor& f, double tx, double tz, double v, double dt, double patience)
{
	const double x = f.x, z = f.z; const bool climbs = f.push > 1;
	Pot* q = aside(f.x, f.z, .45);
	f.push = q ? f.push + dt : 0;
	if (!q) return;
	if (q->kind < 3) { if (f.push > patience) { smash(*q, tx * .5, tz * .5, false); f.push = 0; } return; }
	if (climbs) { f.x = x; f.z = z; return; }
	double sx = -(f.z - q->z), sz = f.x - q->x; const double l = std::max(hyp(sx, sz), .01), way_ = (sx * tx + sz * tz < 0 ? -v : v) / l;
	sx *= way_; sz *= way_;
	if (stand(f.x + sx, f.z, .2)) f.x += sx;
	if (stand(f.x, f.z + sz, .2)) f.z += sz;
}

Pot* Game::aside(double& x, double& z, double r)
{
	Pot* hit = nullptr;
	for (Pot& q : pots)
	{
		const double dx = x - q.x, dz = z - q.z, d = hyp(dx, dz);
		if (q.gone || d >= r) continue;
		const double nx = q.x + (d > .01 ? dx / d : 1) * r, nz = q.z + (d > .01 ? dz / d : 0) * r;
		hit = &q;
		if (stand(nx, nz)) { x = nx; z = nz; }
	}
	return hit;
}

/** Et støt rundt helten. */
void Game::blast(Player& h, double r, int dmg)
{
	fx.push_back({true, h.x, h.y, h.z, 0, 1, false, 0});
	burst(h.x, h.y + .4, h.z, classDef(h.cls).color, 22, 5);
	audio.play(Sfx::Boom, .7);
	smashAll(h.x, h.z, r);
	for (size_t i = 0; i < foes.size(); i++) if (hyp(foes[i].x - h.x, foes[i].z - h.z) < r) { hitFoe(foes[i], h, dmg, foes[i].x - h.x, foes[i].z - h.z, 6); if (level(Echo::Wildfire)) ignite(foes[i], h); }
}

std::vector<size_t> Game::around(const Player& h, double r, double half) const
{
	std::vector<size_t> l;
	for (size_t i = 0; i < foes.size(); i++)
	{
		const double x = foes[i].x - h.x, z = foes[i].z - h.z, d = hyp(x, z);
		if (foes[i].inReach() && d < r + (foes[i].sz - 1) * .5 && (d < .6 || std::fabs(wrapAngle(std::atan2(x, z) - h.dir)) < half) && !barred(h.x, h.z, foes[i].x, foes[i].z)) l.push_back(i);
	}
	return l;
}

bool Game::cast(Player& h, int slot)
{
	const int id = slot < 0 || slot >= SlotCount ? -1 : save.tree(h.cls).slots[static_cast<size_t>(slot)];
	if (id < 0 || mode != Mode::Play || over > 0 || leaving >= 0 || h.down || h.dash > 0 || peaceful()) return false;
	const Ability a = static_cast<Ability>(id);
	double& wait = h.cool[static_cast<size_t>(id)];
	if (wait > 0) return false;
	wait = chance(stat(h, Stat::Echo)) ? .4 : coolOf(h, a);
	h.dir = h.face = aim(h);
	h.hit = 1; h.land = false; h.heavy = true; h.dur = .4; h.last = t; h.cd = std::max(h.cd, .25);
	h.pose = a == Ability::FrostNova || a == Ability::Rain ? 0 : -1;
	tally("abilities");
	const int more = stat(h, Stat::AbilityDmg);
	const double dx = std::sin(h.dir), dz = std::cos(h.dir);
	const double out = hugged(h) ? 0 : a == Ability::Fan ? .7 : .5;
	const Spot here = near(h.x, h.z);
	const double fromX = h.x, fromZ = h.z;
	auto hit = [&](const std::vector<size_t>& l, int dmg, double knock) { for (const size_t i : l) hitFoe(foes[i], h, dmg, foes[i].x - h.x, foes[i].z - h.z, knock); };
	switch (a)
	{
	case Ability::Shield:
		audio.play(Sfx::Shield, here); h.shield = 2; h.shieldT = 8;
		break;
	case Ability::Harvest:
	{
		audio.play(Sfx::Harvest, here);
		const std::vector<size_t> l = around(h, 2.5);
		int n = 0; for (const size_t i : l) n += foes[i].type != Foe::Dukke && foes[i].st != St::Rise;
		hit(l, 1 + more, 2); smashAll(h.x, h.z, 2.5); heal(h, n / 3);
		break;
	}
	case Ability::Reap:
		audio.play(Sfx::Reap, here); kick(.2, .04);
		hit(around(h, 3.1, 1.9), 3 + more, 8); smashAll(h.x, h.z, 3.1, h.dir, 1.9);
		break;
	case Ability::Slam:
	{
		audio.play(Sfx::Slam, here); kick(.45, .06);
		const std::vector<size_t> l = around(h, 2.5);
		hit(l, 2 + more, 5); smashAll(h.x, h.z, 2.5);
		for (const size_t i : l) if (Actor& f = foes[i]; !grand(f)) { f.stun = std::max(f.stun, 1.3); if (f.st == St::Wind || f.st == St::Rest) { f.st = St::Rest; f.t = std::max(f.t, 1.3); } }
		break;
	}
	case Ability::Lance:
	{
		audio.play(Sfx::Lance, here);
		Shot s{}; s.mine = true; s.by = who(h); s.dmg = 3 + more; s.pierce = 99; s.knock = 5; s.life = .19; s.kind = 4; // tegnes av AbilityFx, åtte ruter langt
		shoot(h.x + dx * out, h.z + dz * out, h.dir, 40, s); h.lx = -dx * 2.5; h.lz = -dz * 2.5;
		break;
	}
	case Ability::FrostNova:
	{
		audio.play(Sfx::Freeze, here);
		const std::vector<size_t> l = around(h, 2.7);
		freeze(h.x, h.z, 3.2, 6);
		if (more) hit(l, more, 0);
		for (const size_t i : l) if (Actor& f = foes[i]; f.alive()) { f.cold = 4; f.chill = .2; meet(f); if (!grand(f)) { f.stun = 1.8; if (f.st == St::Wind || f.st == St::Rest) { f.st = St::Rest; f.t = 1.8; } } }
		break;
	}
	case Ability::Step:
	{
		audio.play(Sfx::Vanish, here); 
		double best = 0;
		for (double s = .15; s <= 4.2; s += .15) { if (wallAt(h.x + dx * s, h.z + dz * s)) break; if (stand(h.x + dx * s, h.z + dz * s)) best = s; }
		h.x += dx * best; h.z += dz * best; h.ox = h.x; h.oz = h.z; h.vx = h.vz = 0; h.inv = std::max(h.inv, .4);
		hit(around(h, 1.8), 2 + more, 6); smashAll(h.x, h.z, 1.8);
		break;
	}
	case Ability::Fan:
		audio.play(Sfx::Fan, here);
		for (int i = -4; i <= 4; i++)
		{
			Shot s{}; s.mine = true; s.by = who(h); s.dmg = 1 + more; s.pierce = stat(h, Stat::Pierce); s.knock = 4; s.life = .5; s.kind = 4;
			shoot(h.x + dx * out, h.z + dz * out, h.dir + i * .2, 11, s);
		}
		break;
	case Ability::Rain:
	{
		audio.play(Sfx::Shot, here);
		// Der musen peker, eller ved den nærmeste fienden foran helten. Aldri lenger unna enn sju ruter
		double x = h.x + dx * 4, z = h.z + dz * 4, best = 7;
		if (&h == &p && mouseUsed && !useBot && !h.ctl.aims) { R.toWorld(pointerX, pointerY, h.y, x, z); if (const double d = hyp(x - h.x, z - h.z); d > 7) { x = h.x + (x - h.x) / d * 7; z = h.z + (z - h.z) / d * 7; } }
		else for (const size_t i : around(h, 7, .5)) if (const double d = hyp(foes[i].x - h.x, foes[i].z - h.z); foes[i].st != St::Pile && d < best) { best = d; x = foes[i].x; z = foes[i].z; }
		h.rainT = 2; h.rainX = x; h.rainZ = z;
		break;
	}
	}
	{
		const bool step_ = a == Ability::Step, rain_ = a == Ability::Rain;
		if (spells.size() > 23) spells.erase(spells.begin());
		spells.push_back({a, who(h), fromX, fromZ, h.dir, step_ ? h.x : rain_ ? h.rainX : fromX, step_ ? h.z : rain_ ? h.rainZ : fromZ, 0});
	}
	if (skill(h, Stat::Storm))
		for (int i = 0; i < 6; i++)
		{
			Shot s{}; s.mine = true; s.by = who(h); s.dmg = 1; s.splash = 1; s.knock = 4; s.life = .8; s.kind = 1;
			shoot(h.x, h.z, h.dir + i * Tau / 6, 9, s);
		}
	return true;
}

/** Pilregnet: fire byger på to sekunder. */
void Game::rain(Player& h, double dt)
{
	if (h.rainT <= 0) return;
	const double was = h.rainT, R_ = 1.9;
	h.rainT -= dt;
	if (cei(was * 2) == cei(std::max(0., h.rainT) * 2)) return;
	audio.play(Sfx::Stick, near(h.rainX, h.rainZ) * .7);
	smashAll(h.rainX, h.rainZ, R_);
	for (size_t i = 0; i < foes.size(); i++) if (Actor& f = foes[i]; f.alive() && hyp(f.x - h.rainX, f.z - h.rainZ) < R_) hitFoe(f, h, 1 + stat(h, Stat::AbilityDmg), f.x - h.rainX, f.z - h.rainZ, 1);
}

void Game::shoot(double x, double z, double dir, double sp, Shot s)
{
	s.x = x; s.z = z; s.y = groundH(x, z) + (s.kind == 1 ? 1.15 : s.kind == 2 && s.mine ? 1.3 : .95);
	s.dir = dir; s.vx = std::sin(dir) * sp; s.vz = std::cos(dir) * sp;
	shots.push_back(std::move(s));
}

void Game::dash(Player& h)
{
	if (over > 0 || mode != Mode::Play || leaving >= 0 || h.down) return;
	const bool spare = h.dcd > 0 && h.dash <= 0 && h.second <= 0 && skill(h, Stat::Dash2);
	if ((h.dcd > 0 && !spare) || h.dash > 0) { h.wantDash = .18; return; }
	if (spare) h.second = dashCool(h) * 1.6;
	h.wantDash = 0; h.hit = 0; h.land = false; h.lx = h.lz = 0;
	double mx, mz;
	moveDir(h, mx, mz);
	if (hyp(mx, mz) < .01) { mx = std::sin(h.dir); mz = std::cos(h.dir); }
	double best = 0;
	const double far = DashLength * (skill(h, Stat::DashFar) ? 1.33 : 1);
	for (double s = .15; s <= far; s += .15)
	{
		const double x = h.x + mx * s, z = h.z + mz * s;
		if (wallAt(x, z)) break;
		if (stand(x, z)) best = s;
	}
	h.dash = DashTime; h.dcd = dashCool(h); h.fx = h.x; h.fz = h.z; h.tx = h.x + mx * best; h.tz = h.z + mz * best; h.dir = h.face = std::atan2(mx, mz);
	audio.play(Sfx::Dash, near(h.x, h.z));
	if (!h.guest) tally("dashes");
	h.dance = DashTime + 1;
	echoDash(h);
	if (skill(h, Stat::Wake)) for (const size_t i : around(h, 2.2)) { foes[i].cold = 2; foes[i].chill = std::min(foes[i].chill, .6); }
	burst(h.x, h.y + .1, h.z, hexColor("#8b7467"), 9, 2.2);
	for (int i = 0; i < 9; i++) { const double k = spark(), a = spark() - .5, b = spark() - .5; bits.push_back({h.x + (h.tx - h.x) * k * .8 + a * .5, h.y + .3 + spark() * .9, h.z + (h.tz - h.z) * k * .8 + b * .5, mx * 2, 0, mz * 2, .12 + k * .2, classDef(h.cls).color, .8, true}); }
}

/** Skjermretning (høyre, opp) blir til retning i rutenettet. */
void Game::moveDir(const Player& h, double& x, double& z) const
{
	if (&h != &p) { x = h.ctl.x; z = h.ctl.z; return; }
	if (useBot) { x = botX; z = botZ; return; }
	const double l = hyp(in_.moveX, in_.moveY), k = .70710678 / std::max(1., l);
	x = l < .15 ? 0 : (in_.moveX - in_.moveY) * k;
	z = l < .15 ? 0 : (-in_.moveX - in_.moveY) * k;
}

void Game::player(Player& h, double dt)
{
	const ClassDef& C = classDef(h.cls);
	h.cd -= dt; h.dcd -= dt; h.inv -= dt; h.want -= dt; h.wantDash -= dt; h.second -= dt; h.dance -= dt;
	for (double& c : h.cool) c = std::max(0., c - dt);
	if ((h.shieldT -= dt) <= 0) h.shield = 0;
	rain(h, dt);
	 h.hit = std::max(0., h.hit - dt / h.dur);
	if (h.pose >= 0 && ((h.pose += dt) > (h.cls == Cls::Wizard ? .35 : .43) || h.dash > 0 || h.land)) h.pose = -1;
	if (over > 0 || h.down) return;
	double mx, mz;
	moveDir(h, mx, mz);
	const double mv = hyp(mx, mz), sp = C.speed * (1 + (stat(h, Stat::Speed) + spreeSpeed(h)) / 100.) * (h.wet ? wading(h) : 1) * dragged(h) * (h.hit > .3 ? .45 : 1);
	if (h.dash > 0)
	{
		h.dash -= dt;
		const double k = clampd(1 - h.dash / DashTime, 0, 1);
		const double e = 1 - (1 - k) * (1 - k); // fort ut, mykt inn
		h.x = lerp(h.fx, h.tx, e); h.z = lerp(h.fz, h.tz, e);
		h.vx = h.vz = 0;
		if (h.dash <= 0) { burst(h.x, h.y + .1, h.z, hexColor("#8b7467"), 6, 1.6); if (skill(h, Stat::Nova)) blast(h, 1.9, 1); }
	}
	else
	{
		// Kort fart opp og ned gir figuren tyngde
		const double g = 1 - std::exp(-dt * (slippery(h.x, h.z) ? 2.6 : mv > .01 ? 20 : 15));
		h.vx = lerp(h.vx, mx * sp, g); h.vz = lerp(h.vz, mz * sp, g);
		const double vx = h.vx + h.lx, vz = h.vz + h.lz, q = std::exp(-dt * 12), was = h.stride;
		h.stride = mv > .01 ? h.stride + hyp(h.vx, h.vz) * dt / 1.75 : 0;
		if (mv > .01 && fl(h.stride * 2) != fl(was * 2)) { if (!h.guest) tally("steps"); burst(h.x, h.y + .05, h.z, hexColor("#6e5a58"), 2, 1); }
		if (stand(h.x + vx * dt, h.z)) h.x += vx * dt;
		if (stand(h.x, h.z + vz * dt)) h.z += vz * dt;
		h.lx *= q; h.lz *= q;
		if (mv > 0.01 && h.hit <= .1) h.dir = std::atan2(mx, mz);
		// Figuren snur seg raskt, men ikke i ett hopp
		h.face = h.hit > .1 ? h.dir : h.face + wrapAngle(h.dir - h.face) * (1 - std::exp(-dt * 22));
	}
	const bool mine = &h == &p;
	if (mine) { run.moved |= mv > .5; run.struck |= h.hit > 0; run.dashed |= h.dash > 0; if (in_.click) h.want = .22; }
	if (h.ctl.dash) { h.ctl.dash = false; dash(h); }
	if (h.ctl.cast >= 0) { cast(h, h.ctl.cast); h.ctl.cast = -1; }
	h.keep = h.ctl.attack || (mine && (in_.attack || in_.attackByMouse)) || h.want > 0;
	if (h.keep) attack(h);
	h.drawn = clampd(h.drawn + (peaceful() ? -dt : dt) / DrawTime, 0, 1);
	if (h.hit > 0) h.drawn = 1;
	if (h.land && h.hit < (h.cls == Cls::Hunter ? DrawBow : .78)) release(h);
	if (h.wantDash > 0 && h.dcd <= 0 && h.dash <= 0) dash(h);
	if (h.dash > 0) smashAll(h.x, h.z, .6); else
	{
		// Går helten rett mot noe, velter det til slutt, så ingen blir stående fast
		Pot* q = aside(h.x, h.z, .5);
		h.push = q ? h.push + dt : 0;
		if (h.push > .35) { smash(*q, std::sin(h.dir) * .5, std::cos(h.dir) * .5); h.push = 0; }
	}
	const Cell* c = cellAt(h.x, h.z);
	if (c && c->isFree()) h.safe = at(c->i, c->j);
	if (mine) look();
	h.y = lerp(h.y, groundH(h.x, h.z), 1 - std::exp(-dt * 14));
	h.wet = water > h.y + .02;
	h.mv = lerp(h.mv, h.dash > 0 ? 1 : mv, 1 - std::exp(-dt * 14));
}

// ---------------------------------------------------------------- fiender
void Game::foe(Actor& f, double dt)
{
	const FoeDef& D = *f.D;
	Player& h = prey(f, dt);
	const std::vector<int>& dist_ = paths[static_cast<size_t>(f.prey)];
	const double dx = h.x - f.x, dz = h.z - f.z, d = std::max(hyp(dx, dz), .01);
	f.flash -= dt; f.show -= dt; f.jolt = std::max(0., f.jolt - dt * 5); f.walking = false; f.atk = std::max(0., f.atk - dt * 4);
	if (f.st == St::Dead) { f.t -= dt; return; }
	if (f.type == Foe::Dukke) return;
	if (f.burn > 0)
	{
		if (spark() < dt * 22) { const double a = spark() - .5, b = spark() - .5; bits.push_back({f.x + a * .5, f.y + .4 + spark() * .8, f.z + b * .5, 0, 1.4, 0, .4, Fire2, 1.2, true}); }
		if ((f.burn -= dt) <= 0 && f.alive() && f.st != St::Pile && f.st != St::Rise)
		{
			f.burn = 0; f.flash = .1; wound(f, f.fire);
			if (f.embers > 0 && f.hp > f.fire) { f.embers--; f.burn = 1.4; }
			burst(f.x, f.y + .8, f.z, Fire1, 9, 3);
			if ((f.hp -= f.fire) <= 0) { f.burn = .01; kill(f); return; }
		}
	}
	f.cold -= dt;
	if (!song.on && (f.voice -= dt) < 0 && f.alive() && f.st != St::Pile)
	{
		// De døde lager lyd når du er i nærheten, oftere når de jakter
		f.voice = (f.st == St::Idle ? 9 : 5) + spark() * 9;
		audio.play(f.D->fly ? Sfx::Whisper : fleshy(f.type) ? Sfx::Groan : Sfx::Rattle, near(f.x, f.z) * .8);
	}
	// Tilbakeslag. Kanten av gulvet stopper dem, så ingen faller ut.
	if (hyp(f.kx, f.kz) > .4)
	{
		const double nx = f.x + f.kx * dt, nz = f.z + f.kz * dt, q = std::exp(-dt * 7);
		if (D.fly ? cellAt(nx, f.z) && !wallAt(nx, f.z) : stand(nx, f.z, .2)) f.x = nx; else f.kx = 0;
		if (D.fly ? cellAt(f.x, nz) && !wallAt(f.x, nz) : stand(f.x, nz, .2)) f.z = nz; else f.kz = 0;
		if (hyp(f.kx, f.kz) > 2.5) smashAll(f.x, f.z, .5);
		f.kx *= q; f.kz *= q;
	}
	const Cell* c = cellAt(f.x, f.z);
	const bool ok = c && c->isFree();
	if (!D.fly && !ok) { f.x = F.cells[static_cast<size_t>(f.safe)].i; f.z = F.cells[static_cast<size_t>(f.safe)].j; }
	else if (ok) f.safe = at(c->i, c->j);
	f.y = lerp(f.y, groundH(f.x, f.z), 1 - std::exp(-dt * 10));
	f.t -= dt;
	if (f.st == St::Pile) { f.pileT += dt; if (f.t <= 0) { f.st = St::Rise; f.t = .7; f.hp = 2; audio.play(Sfx::Bone, near(f.x, f.z)); } return; }
	if (f.st == St::Rise) { if (f.t <= 0) f.st = St::Chase; return; }
	if (over > 0 || mode != Mode::Play) { f.st = St::Idle; return; }
	if (f.type == Foe::Kormester || f.part >= 0) { chorus(f, h, dt); return; }
	if (f.type == Foe::Dronning) { queen(f, h, dt); return; }
	if (f.type == Foe::Tyv) { sneak(f, h, dt); return; }
	const int i = rnd(f.x), j = rnd(f.z), n = at(i, j), pd = n < 0 ? -1 : dist_[static_cast<size_t>(n)];
	if (f.st == St::Idle)
	{
		if ((D.fly ? d < 8 : pd >= 0 && pd < 9) || (f.ai == Move::Boss && d < 9)) { f.st = St::Chase; f.t = .3 + rand() * .4; pack(f); }
		else return;
	}
	meet(f);
	if (f.stun > 0) { f.stun -= dt; if (f.st == St::Chase) return; }
	const double hurry = 1 + .15 * run.cursed(Curse::Swift);
	const double slow = (lit(f) ? .55 : 1) * (f.cold > 0 ? f.chill : 1) * (f.elite ? 1.15 : 1) * (f.trick == Trick::Pack ? 1.2 : 1) * (gifted(f, Might::Horn) ? 1.25 : 1) * hurry, face = std::atan2(dx, dz);
	if (f.st == St::Chase)
	{
		f.dir += wrapAngle(face - f.dir) * (1 - std::exp(-dt * 9));
		double gx = dx / d, gz = dz / d, go = 1;
		f.clear = true;
		// De som flyr, kan komme gjennom vegger, men angriper først når det er fri bane
		if (D.fly) for (double s = 0; s < d && f.clear; s += .4) f.clear = stand(f.x + dx / d * s, f.z + dz / d * s, .2);
		if (!D.fly && d > 1.8)
		{
			for (double s = .5; s < d && f.clear; s += .5) f.clear = stand(f.x + dx / d * s, f.z + dz / d * s, .2);
			int b = pd, bi = -1, bj = -1;
			const int step4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
			for (const auto& q : step4) { const int m = at(i + q[0], j + q[1]); if (m >= 0 && dist_[static_cast<size_t>(m)] >= 0 && dist_[static_cast<size_t>(m)] < b) { b = dist_[static_cast<size_t>(m)]; bi = i + q[0]; bj = j + q[1]; } }
			if (!f.clear && bi >= 0) { const double l = std::max(hyp(bi - f.x, bj - f.z), 1e-6); gx = (bi - f.x) / l; gz = (bj - f.z) / l; }
		}
		if (f.ai == Move::Skudd || f.ai == Move::Krans) { if (d < 3.2 && f.clear) go = -.8; else if (d < f.reach && f.clear) go = 0; }
		else if (d < f.reach * .72 && f.clear) go = 0;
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
			f.walking = true; f.stride += v;
			if (!D.fly)
			{
				pass(f, gx * go, gz * go, v, dt);
			}
		}
		if (f.named >= 0 && f.t <= 0 && invoke(f, d, face)) return;
		if (f.t <= 0 && d < f.reach && f.clear && !queued(f))
		{
			if (f.ai == Move::Boss) bossPick(f, h); else f.move = f.ai;
			f.st = St::Wind;
			f.wl = (f.move == Move::Bolge ? 1.05 : f.move == Move::Vekk ? .8 : D.wind) / (f.max > 20 && f.hp < f.max / 2 && f.ai == Move::Boss ? 1.25 : 1);
			f.wl = std::max(std::min(f.wl, .25), f.wl / hurry); // Swift Dead tar aldri hele forvarselet
			f.t = f.wl; f.dir = face;
		}
	}
	else if (f.st == St::Wind)
	{
		if (1 - f.t / f.wl < .6 && f.move != Move::Hugg) f.dir += wrapAngle(face - f.dir) * (1 - std::exp(-dt * 8));
		if (f.t <= 0) { f.atk = 1; strike(f, h, d, face); }
	}
	else if (f.st == St::Leap)
	{
		const double lx = f.x + std::sin(f.dir) * 8.5 * dt, lz = f.z + std::cos(f.dir) * 8.5 * dt;
		if (stand(lx, f.z, .2)) f.x = lx;
		if (stand(f.x, lz, .2)) f.z = lz;
		if (d < .75 && hurt(h, 1, D.name)) sting(h, venom(f));
		if (f.t <= 0) { f.st = St::Rest; f.t = D.rest; }
	}
	else if (f.st == St::Rest && f.t <= 0) { f.st = St::Chase; f.t = .15; }
}

void Game::strike(Actor& f, Player& h, double d, double face)
{
	const FoeDef& D = *f.D;
	const double dx = std::sin(f.dir), dz = std::cos(f.dir);
	f.st = St::Rest; f.t = D.rest * (f.named < 0 ? 1 : .7);
	if (f.move >= Move::Kast) { unleash(f); return; }
	const std::string name = called(f); const int bite = venom(f);
	Shot s{}; s.venom = bite;
	s.dmg = 1; s.why = name; s.life = 2; s.kind = f.cls == 1 || f.type == Foe::Kaller ? 1 : f.cls == 2 ? 2 : 0;
	switch (f.move)
	{
	case Move::Hugg: audio.play(f.sz > 1.3 ? Sfx::Heavy : Sfx::Lunge, near(f.x, f.z) * .8); if (d < f.reach + .3 && std::fabs(wrapAngle(face - f.dir)) < 1.15 && hurt(h, 1, name)) { sting(h, bite); if (skill(h, Stat::Thorns)) hitFoe(f, h, 1, dx, dz, 3); } break;
	case Move::Skudd: audio.play(f.cls == 1 ? Sfx::Hex : Sfx::Shot, near(f.x, f.z) * .8); shoot(f.x + dx * .5, f.z + dz * .5, f.dir, f.shot, s); break;
	case Move::Sprang: f.st = St::Leap; f.t = .42; audio.play(Sfx::Dash, near(f.x, f.z) * .8); break;
	case Move::Bolge:
		audio.play(Sfx::Bell);
		kick(.5, .05);
		burst(f.x + dx, .1, f.z + dz, hexColor("#e8a35a"), 26, 5);
		for (Player* q : standing()) if (hyp(q->x - f.x, q->z - f.z) < 2.2) hurt(*q, 1, D.name);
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
	case Move::Krans: audio.play(Sfx::Hex, near(f.x, f.z) * .8); s.life = 2.6; for (int i = -1; i <= 1; i++) shoot(f.x + dx * .5, f.z + dz * .5, f.dir + i * .32, f.shot, s); break;
	case Move::Vekk:
	{
		audio.play(Sfx::Bell);
		std::vector<int> l;
		for (size_t n = 0; n < F.cells.size(); n++) { const Cell& q = F.cells[n]; if (q.isFree() && hyp(q.i - f.x, q.j - f.z) < 4.5 && hyp(q.i - h.x, q.j - h.z) > 2) l.push_back(static_cast<int>(n)); }
		for (int i = 0; i < 2 && !l.empty(); i++) { const Cell& q = F.cells[static_cast<size_t>(rng.pick(l))]; spawn(rand() < .5 ? Foe::Skjelett : rand() < .5 ? Foe::Gast : Foe::Bueskytter, q.i, q.j, true); }
		break;
	}
	default: break;
	}
}

void Game::bossPick(Actor& f, const Player& h)
{
	std::vector<Move> o = {Move::Bolge, Move::Vifte, Move::Bolge};
	if (std::count_if(foes.begin(), foes.end(), [](const Actor& e) { return e.alive(); }) < 4) { o.push_back(Move::Vekk); o.push_back(Move::Vekk); }
	if (hyp(f.x - h.x, f.z - h.z) < 2.2) o.push_back(Move::Hugg);
	Move m;
	do m = rng.pick(o); while (m == f.move && m != Move::Hugg);
	f.move = m;
}

// ---------------------------------------------------------------- verden
/** Hvor nær streken fra (x0, z0) til (x1, z1) går punktet. Raske skudd kommer langt på ett trinn. */
static double past(double x, double z, double x0, double z0, double x1, double z1)
{
	const double dx = x1 - x0, dz = z1 - z0, k = clampd(((x - x0) * dx + (z - z0) * dz) / std::max(dx * dx + dz * dz, 1e-9), 0, 1);
	return hyp(x - x0 - dx * k, z - z0 - dz * k);
}

void Game::world(double dt)
{
	ft += dt;
	if (F.spec.theme == Theme::Hoffet) tide(dt);
	else if (has(Rule::Tidevann))
	{
		const double ph = std::fmod(ft + 9, 16);
		water = (ph < 6 ? -.95 : ph < 8 ? lerp(-.95, -.04, (ph - 6) / 2) : ph < 14 ? -.04 : lerp(-.04, -.95, (ph - 14) / 2)) + std::sin(ft * 1.4) * .015;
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
		bool here = false;
		for (const Player* h : standing()) here |= hyp(l.x - h->x, l.z - h->z) < 1.25;
		here &= over <= 0;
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
		if (over > 0) continue;
		Player& h = nearest(s.x, s.z);
		const double d = hyp(s.x - h.x, s.z - h.z);
		if (s.t > .35 && (d < 2.6 || !s.key)) { const double v = std::min(1., dt * (s.key ? 6 : 3 + s.t * 4) / std::max(d, .1)); s.x += (h.x - s.x) * v; s.z += (h.z - s.z) * v; }
		if (d >= .55) continue;
		s.gone = true;
		audio.play(Sfx::Soul);
		tally(s.key ? "keys" : "souls");
		if (s.key) { got++; continue; }
		Player& to = h.guest ? p : h; // sjelene vennen plukker opp, er dine
		echoSoul(to, s.x, s.z);
		const int many = 1 + chance(stat(to, Stat::Greed)) + chance(spreeSouls());
		if (many > 1) tally("souls", many - 1);
		if (!run.lab) run.souls += many;
		if (F.spec.goal == Goal::Sjeler && !s.loose) got++;
		if (++to.soul >= (skill(to, Stat::Feast) ? 6 : 9) && to.hp < to.max) { to.soul = 0; to.hp++; }
	}
	for (size_t k = 0, all = shots.size(); k < all; k++) // de nye venter til neste trinn
	{
		Shot& s = shots[k];
		if (s.kind == 5)
		{
			// Sjelen svinger mot den nærmeste fienden
			const Actor* to = nullptr; double least = 9;
			for (const Actor& f : foes) if (const double d = hyp(f.x - s.x, f.z - s.z); f.inReach() && f.st != St::Rise && f.type != Foe::Dukke && d < least) { least = d; to = &f; }
			if (to) { const double want = std::atan2(to->x - s.x, to->z - s.z); s.dir += clampd(wrapAngle(want - s.dir), -dt * 14, dt * 14); s.vx = std::sin(s.dir) * 9; s.vz = std::cos(s.dir) * 9; }
		}
		const double fromX = s.x, fromZ = s.z;
		s.life -= dt; s.x += s.vx * dt; s.z += s.vz * dt;
		bool end = s.life <= 0;
		if (!end && wallAt(s.x, s.z))
		{
			end = true;
			if ((has(Rule::Speil) || (s.mine && skill(party[static_cast<size_t>(s.by)], Stat::Bounce))) && !s.bounced)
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
		if (s.kind == 1 && spark() < dt * 40) { const double a = spark() - .5, b = spark() - .5; bits.push_back({s.x, s.y, s.z, a, .6, b, .35, hexColor(s.mine ? "#6ae0ee" : "#8a9fcc"), 1, true}); }
		for (Pot& q : pots)
			if (!q.gone && !end && hyp(q.x - s.x, q.z - s.z) < .42) { if (s.mine || q.kind < 3) smash(q, s.vx * .1, s.vz * .1); end = s.splash > 0 || !s.mine; }
		if (s.mine)
		{
			for (size_t i = 0; i < foes.size(); i++)
			{
				Actor& f = foes[i];
				const int id = static_cast<int>(i);
				if (!f.inReach() || std::count(s.struck.begin(), s.struck.end(), id) || past(f.x, f.z, fromX, fromZ, s.x, s.z) >= .5 * std::max(1., f.sz)) continue;
				s.struck.push_back(id);
				quiet += s.echo; hitFoe(f, party[static_cast<size_t>(s.by)], s.dmg, s.vx, s.vz, s.knock); quiet -= s.echo;
				if (s.pierce-- > 0) continue;
				end = true;
				break;
			}
			if (end && s.splash > 0)
			{
				burst(s.x, s.y, s.z, hexColor("#6ae0ee"), 20, 5);
				fx.push_back({true, s.x, s.y, s.z, 0, 1, false, 0});
				audio.play(Sfx::Boom);
				smashAll(s.x, s.z, s.splash);
				for (size_t i = 0; i < foes.size(); i++) if (!std::count(s.struck.begin(), s.struck.end(), static_cast<int>(i)) && hyp(foes[i].x - s.x, foes[i].z - s.z) < s.splash) { hitFoe(foes[i], party[static_cast<size_t>(s.by)], 1, foes[i].x - s.x, foes[i].z - s.z, s.knock); if (level(Echo::Wildfire)) ignite(foes[i], party[static_cast<size_t>(s.by)]); }
			}
		}
		else for (Player* h : standing()) if (!end && hyp(h->x - s.x, h->z - s.z) < .42 && hurt(*h, s.dmg, s.why)) { sting(*h, s.venom); end = true; }
		if (end) { s.gone = true; if (s.splash <= 0) burst(s.x, s.y, s.z, hexColor("#e8d7ac"), 4, 2); }
	}
	for (Ring& r : rings)
	{
		r.r += dt * r.speed;
		if (r.r > .6) for (Player* h : standing()) if (std::fabs(hyp(h->x - r.x, h->z - r.z) - r.r) < .3) hurt(*h, 1, foeDef(r.part < 0 ? Foe::Klokkeren : r.part < Choir::Master ? Foe::Sanger : Foe::Kormester).name);
		if (r.r > 14) r.gone = true;
	}
	echoes(dt);
	burnFuses(dt);
	named(dt);
	if (heist.open >= 0) heist.open += dt;
	if (heist.gone >= 0) heist.gone += dt;
	auto gone = [](const auto& q) { return q.gone; };
	pots.erase(std::remove_if(pots.begin(), pots.end(), gone), pots.end());
	souls.erase(std::remove_if(souls.begin(), souls.end(), gone), souls.end());
	shots.erase(std::remove_if(shots.begin(), shots.end(), gone), shots.end());
	rings.erase(std::remove_if(rings.begin(), rings.end(), gone), rings.end());
	// Plassen i listen er fiendens nummer for skudd som har truffet den, så numrene flyttes når noen fjernes.
	for (size_t i = foes.size(); i-- > 0;)
	{
		if (!(foes[i].st == St::Dead && foes[i].t <= 0)) continue;
		foes.erase(foes.begin() + static_cast<std::ptrdiff_t>(i));
		for (Shot& s : shots) for (int& id : s.struck) if (id == static_cast<int>(i)) id = -1; else if (id > static_cast<int>(i)) id--;
	}
	doorways(dt);
	if (F.spec.hub) { if (leaving < 0) hub(); return; }
	if (!F.bars.empty()) cells(dt);
	if (F.horde >= 0) hordes(dt);
	loot(dt);
	if (F.theme().boss && F.spec.boss == Foe::Kormester) sing(dt);
	spreeing(dt);
	if (!open && got >= F.need && !F.theme().boss)
	{
		open = true;
		for (const Doorway& d : F.doors)
		{
			R.addLight({d.x() + (d.fx ? .8 : 0), 1.2, d.z() + (d.fx ? 0 : .8), 1., 5, d.road != Road::Gear});
			// Lysene på gulvet går til den nærmeste døren
			const std::vector<int> l = flood(unbarred(F, false), d.front);
			if (way.empty()) way = l; else for (size_t n = 0; n < l.size(); n++) if (l[n] >= 0 && (way[n] < 0 || l[n] < way[n])) way[n] = l[n];
		}
		if (F.doors.size() > 1) say("Choose your way", "The signs above the doors show what waits."); else say("The way up is open", "Follow the lights to the door.");
		audio.play(Sfx::Unlock);
	}
	if (open && leaving < 0 && over <= 0) for (size_t i = 0; i < F.doors.size(); i++) if (atDoor(F.doors[i])) { leave(static_cast<int>(i)); break; }
	// Små lys flyr foran helten langs veien til døren
	if (open && leaving < 0 && (wayT -= dt) <= 0)
	{
		wayT = .07;
		int n = p.safe;
		const int far = 1 + fl(std::fmod(t * 7, 9));
		for (int k = 0; k < far && way[static_cast<size_t>(n)] > 0; k++)
			for (const int m : {n + GridN, n - GridN, n + 1, n - 1}) if (m >= 0 && m < GridN * GridN && way[static_cast<size_t>(m)] >= 0 && way[static_cast<size_t>(m)] < way[static_cast<size_t>(n)]) { n = m; break; }
		if (n != p.safe) { const Cell& q = F.cells[static_cast<size_t>(n)]; const double a = spark() - .5, b = spark() - .5; bits.push_back({q.i + a * .4, q.h + .25, q.j + b * .4, 0, .5, 0, .7, hexColor("#6af0d0"), 1.6, true}); }
	}
}

bool Game::goal(double& x, double& z)
{
	double best = 1e9;
	auto see = [&](double a, double b) { const double d = hyp(a - p.x, b - p.z); if (d < best) { best = d; x = a; z = b; } };
	if (horde.shut) { for (const Actor& f : foes) if (f.horde && f.alive()) see(f.x, f.z); if (best < 1e9) return true; x = p.x; z = p.z; return true; }
	if (open) { for (const Doorway& d : F.doors) { const Cell& q = F.cells[static_cast<size_t>(d.front)]; see(q.i, q.j); } return true; }
	const Goal g = F.spec.goal;
	if (g == Goal::Lys) { for (const Candle& l : candles) if (!l.on) see(l.x, l.z); return best < 1e9; }
	for (const Actor& f : foes) if (f.alive() && (g == Goal::Sjeler || f.type == (g == Goal::Boss ? F.spec.boss : Foe::Vokter))) see(f.x, f.z);
	if (best == 1e9) for (const Soul& s : souls) if (s.key) see(s.x, s.z);
	return best < 1e9;
}

/** Der spilleren bør gå nå. Er veien stengt av en port, er det spaken til den nærmeste porten som kan åpnes. */
bool Game::target(double& x, double& z)
{
	if (!goal(x, z)) return false;
	const auto away = [&](int i, int j) { const int n = at(i, j); return n < 0 ? -1 : paths[0][static_cast<size_t>(n)]; };
	if (F.bars.empty() || away(rnd(x), rnd(z)) >= 0) return true;
	int best = 1 << 30;
	for (size_t k = 0; k < F.bars.size(); k++)
	{
		if (F.bars[k].kind != Bars::Port || latches[k].open) continue;
		const int i = F.bars[k].lever / GridN, j = F.bars[k].lever % GridN;
		for (const int d : {away(i + 1, j), away(i - 1, j), away(i, j + 1), away(i, j - 1)}) if (d >= 0 && d < best) { best = d; x = i; z = j; }
	}
	return true;
}

/** Faller den spilleren styrer mens andre står, går styringen til neste. */
void Game::passOn()
{
	if (!p.down || over > 0) return;
	for (int i = 1; i < heroes; i++)
	{
		if (party[static_cast<size_t>(i)].down || party[static_cast<size_t>(i)].guest) continue;
		std::swap(p, party[static_cast<size_t>(i)]);
		p.ctl = Control();
		auto moved = [&](int& n) { n = n == 0 ? i : n == i ? 0 : n; };
		for (Actor& f : foes) moved(f.prey);
		for (Shot& q : shots) moved(q.by);
		std::swap(paths[0], paths[static_cast<size_t>(i)]);
		return;
	}
}

void Game::step(double dt)
{
	uiT += dt;
	if (cardT > 0) cardT -= dt;
	fade = std::max(0., fade - dt * 2.6);
	if (held()) return;
	if (stop > 0) { stop -= dt; if (song.on) song.time += dt; return; } // musikken stanser ikke med slaget
	t += dt;
	for (Number& n : hits) n.t -= dt;
	hits.erase(std::remove_if(hits.begin(), hits.end(), [](const Number& n) { return n.t <= 0; }), hits.end());
	if (mode != Mode::Play || arrive(dt)) return;
	if (laterT > 0 && (laterT -= dt) <= 0) say(laterA, laterB);
	run.time += dt;
	if ((fieldT -= dt) < 0) { fieldT = .25; field(); }
	if (leaving < 0) for (int i = 0; i < heroes; i++) { Player& h = party[static_cast<size_t>(i)]; if (h.guest) ally(h); player(h, dt); } else for (Player& h : party) h.hit = 0;
	if (arriveT >= 0) for (size_t i = 0; i < foes.size(); i++) foe(foes[i], dt); // sjefen venter til entréen
	world(dt);
	if (mode != Mode::Play) return;
	passOn();
	if (win > 0 && over <= 0 && (win -= dt) <= 0) { win = 0; finish(true); return; }
	if (over > 0 && (over -= dt) <= 0) { over = 0; die(); }
}

// ---------------------------------------------------------------- runden
void Game::setHero(Cls c)
{
	const double x = p.x, y = p.y, z = p.z;
	p = Player();
	p.x = x; p.y = y; p.z = z; p.cls = c; p.hp = p.max = classDef(c).hp + stat(p, Stat::Hearts);
}

void Game::begin(const Run& r)
{
	const Run copy = r; // r kan være run selv
	run = copy; run.wore = save.gear.worn;
	setHero(run.cls);
	over = 0; mode = Mode::Play; buttons.clear();
	enter();
}

void Game::enter()
{
	while (run.endless && static_cast<int>(run.plan.size()) <= run.i) run.plan.push_back(stairFloor(run.seed, static_cast<int>(run.plan.size())));
	FloorSpec s = run.plan[static_cast<size_t>(run.i)];
	s.unlit = run.cursed(Curse::Dark) > 0;
	rng = Rng(s.seed + 99u); // samme frø og samme styring gir samme kamp
	loadFloor(s, !run.lab);
	if (run.door >= 0)
	{
		const std::string door = std::string("door.") + doorDefs()[static_cast<size_t>(run.door)].id, floor = std::string("floor.") + F.theme().id;
		const int high = run.loop * 5 + run.i + 1;
		if (run.i == 0) { tally("visits." + door); tallyFirst("first." + door); }
		tally("visits." + floor); tallyFirst("first." + floor);
		tallyTop("top." + door, run.i + 1); if (!run.endless) tallyTop("top." + floor, high); if (!run.endless) tallyTop(std::string("top.hero.") + classDef(run.cls).id, high); // tårnet uten topp har egen rekord
	}
	say(F.name(), s.goal == Goal::Boss ? std::string("Defeat ") + (s.boss == Foe::Vokter ? "the " : "") + foeDef(s.boss).name : goalText(s.goal), s.rules.empty() ? "" : ruleDef(s.rules[0]).text);
	if (std::any_of(foes.begin(), foes.end(), [](const Actor& f) { return f.type == Foe::Minne; })) { laterT = 4.2; laterA = "You died here"; laterB = "Your skeleton still walks. Defeat it to be fully healed."; }
}

void Game::startRun(int door)
{
	save.gear.sold.clear(); basket.clear();
	begin(runFor(door, static_cast<u32>(rand() * 1e9)));
}

Run Game::runFor(int door, u32 seed) const
{
	const DoorDef& d = doorDefs()[static_cast<size_t>(door)];
	Run r;
	r.cls = save.cls; r.door = door; r.loop = d.loop; r.seed = seed;
	r.plan = planDoor(d, seed);
	r.endless = r.echoes = d.endless;
	if (d.endless) if (const auto q = save.stats.count.find("top.door.stair"); q != save.stats.count.end()) r.best = q->second;
	return r;
}

/** Den trygge etasjen. Her våkner helten etter hver runde. */
void Game::enterHub()
{
	run = Run(); run.lab = true;
	setHero(save.cls);
	over = 0; mode = Mode::Play; buttons.clear(); cardT = 0; laterT = 0;
	FloorSpec s; s.hub = true;
	loadFloor(s, false);
}

bool Game::atDoor(const Doorway& d) const
{
	const double out = d.fx ? p.x - d.x() : p.z - d.z(), side = d.fx ? p.z - d.z() : p.x - d.x();
	return out > -.3 && out < .64 && std::fabs(side) < .55; // bak døren er det vegg, men langt bak den kan det ligge andre rom
}

void Game::leave(int door)
{
	leaving = door; leaveT = 0;
	p.lx = p.lz = p.vx = p.vz = 0; p.dash = 0; p.inv = 9;
	souls.erase(std::remove_if(souls.begin(), souls.end(), [&](const Soul& s) { if (!s.key && !run.lab) { run.souls++; tally("souls"); } return true; }), souls.end());
}

/** Lenkene, fløyene og helten som går inn. */
void Game::doorways(double dt)
{
	for (size_t i = 0; i < F.doors.size(); i++)
	{
		const Doorway& d = F.doors[i];
		const bool may = F.spec.hub ? unlocked(static_cast<int>(i)) && unlockT <= 0 : open;
		if (may && chains[i] > 0)
		{
			if (chains[i] >= 1) { if (F.spec.hub) audio.play(Sfx::Unlock); burst(d.x() + (d.fx ? .2 : 0), 1, d.z() + (d.fx ? 0 : .2), hexColor("#f8dc72"), 24, 4); }
			chains[i] = std::max(0., chains[i] - dt * 1.4);
			if (chains[i] > 0) continue;
			if (F.spec.hub) { R.addLight({d.x() + (d.fx ? .8 : 0), 1.2, d.z() + (d.fx ? 0 : .8), .6, 3.2, true}); opened.clear(); }
		}
		const bool wide = may && chains[i] <= 0 && (!F.spec.hub || hyp(p.x - d.x(), p.z - d.z()) < 3 || leaving == static_cast<int>(i));
		if (wide && !d.stair && swing[i] <= 0 && hyp(p.x - d.x(), p.z - d.z()) < 12) audio.play(Sfx::Gate, F.spec.hub ? .55 : 1);
		swing[i] = clampd(swing[i] + (wide ? dt * 1.3 : -dt * 1.6), 0, 1);
		if (swing[i] > .4 && spark() < dt * 11)
		{
			// Små lys driver rolig ut av åpningen
			const double u = (spark() - .5) * .8, out = .35 + spark() * .5, side = (spark() - .5) * .25, y = .15 + spark() * 1.1, l = 1 + spark() * .8;
			if (bits.size() < 200) bits.push_back({d.x() + (d.fx ? .1 : u), y, d.z() + (d.fx ? u : .1), d.fx ? out : side, .12, d.fx ? side : out, l, hexColor(d.road == Road::Gear ? spark() < .5 ? "#ff8a3c" : "#ffcf6a" : spark() < .5 ? "#3cc4ae" : "#6af0d0"), .8 + spark() * .5, true});
		}
	}
	if (unlockT > 0) unlockT -= dt;
	if (leaving < 0) return;
	const Doorway& d = F.doors[static_cast<size_t>(leaving)];
	leaveT += dt;
	// Først inn foran åpningen, så rett inn i gangen
	const double aim = d.fx ? d.z() : d.x();
	double& side = d.fx ? p.z : p.x;
	double& in = d.fx ? p.x : p.z;
	side = lerp(side, aim, 1 - std::exp(-dt * 12));
	if (swing[static_cast<size_t>(leaving)] > .5) { in -= dt * 2.6; p.stride += dt * 2.6 / 1.75; p.mv = 1; } else p.mv = 0;
	p.dir = d.fx ? -Tau / 4 : Tau / 2; p.face += wrapAngle(p.dir - p.face) * (1 - std::exp(-dt * 16));
	const double deep = (d.fx ? d.x() : d.z()) - in;
	if (deep > .2) fade = std::max(fade, clampd((deep - .2) / 1., 0, 1));
	if (deep < 1.3) return;
	const int door = leaving;
	leaving = -1; p.inv = 0;
	if (F.spec.hub) startRun(door); else { takeRoad(F.doors[static_cast<size_t>(door)].road); finish(false); }
}

/** Kjøper talent nummer i til helten som er valgt. Er det en evne som alt er kjøpt, flyttes den til neste tast. */
void Game::learn(int i)
{
	Talents& T = save.tree(save.cls);
	if (T.has(i))
	{
		const TalentDef& d = talentDefs(save.cls)[static_cast<size_t>(i)];
		if (d.stat != Stat::Ability) return;
		const auto from = std::find(T.slots.begin(), T.slots.end(), d.amount);
		if (from == T.slots.end()) return;
		const auto to = from + 1 == T.slots.end() ? T.slots.begin() : from + 1;
		std::swap(*from, *to);
		saveDirty = true; audio.play(Sfx::Click);
		return;
	}
	if (!save.learn(save.cls, i)) { audio.play(Sfx::Locked, .7); return; }
	saveDirty = true;
	setHero(save.cls);
	audio.play(Sfx::Learn);
}

void Game::again()
{
	if (!run.lab) { startRun(run.door); return; }
	Run r;
	r.cls = run.cls; r.lab = true; r.plan = {run.plan[0]};
	r.plan[0].seed = static_cast<u32>(rand() * 1e9);
	begin(r);
}

/** Sjefen falt: hvor fort, og hvor mange ganger. */
void Game::beaten()
{
	if (!counts()) return;
	const std::string id_ = std::string("boss.") + foeDef(F.spec.boss).id;
	int& fast = save.stats.count["fastest." + id_];
	const int took = std::max(1, rnd(fight * 10)); // tideler av et sekund
	fast = fast ? std::min(fast, took) : took;
	tally("beaten." + id_);
	if (!run.endless) tally(std::string("wins.hero.") + classDef(run.cls).id);
}

void Game::finish(bool boss_)
{
	tally(std::string("cleared.floor.") + F.theme().id);
	if (run.endless && !run.lab) { if (boss_) beaten(); reward(); return; }
	if (run.lab || boss_)
	{
		opened.clear();
		if (!run.lab)
		{
			record(true);
			beaten();
			const std::string id = doorDefs()[static_cast<size_t>(run.door)].id;
			if (!save.done(id)) { save.cleared.push_back(id); for (const DoorDef& d : doorDefs()) if (d.needs && id == d.needs) opened = d.name; }
		}
		endScreen(true);
		return;
	}
	if (run.echoes) { offer(); return; }
	climb();
}

/** Opp til neste etasje. */
void Game::climb()
{
	run.i++;
	for (int i = 0; i < heroes; i++) { Player& h = party[static_cast<size_t>(i)]; h.hp = std::min(h.max, h.hp + 2 + stat(h, Stat::FloorHeal)); }
	enter();
}

void Game::die()
{
	if (!run.lab) { save.hasGhost = true; save.ghostDoor = run.door; save.ghostDepth = run.endless ? run.i : std::min(static_cast<int>(run.plan.size()) - 2, run.i); save.ghostCls = run.cls; record(false); }
	endScreen(false);
}

void Game::showMenu()
{
	mode = Mode::Menu; run = Run(); over = 0; cardT = 0;
	setHero(save.cls);
	FloorSpec s;
	s.goal = Goal::Sjeler; s.layout = static_cast<int>(Layout::Stjerne); s.seed = 4;
	loadFloor(s, false);
	focus = 0;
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
	if (arriving() && f.type == F.spec.boss) return arrivalFrame(f);
	if (court.on && f.alive() && f.type == Foe::Dronning) return queenFrame(f);
	if (song.on && f.alive() && (f.part >= 0 || f.type == Foe::Kormester)) return songFrame(f);
	if (f.named >= 0) return namedFrame(f);
	if (f.type == Foe::Tyv) return robberFrame(f);
	const bool dies = s.a.count("die") > 0;
	const double q = t + f.ph;
	if (f.st == St::Pile) return R.frame(s, "die", f.dir, fl(f.pileT * 14));
	if (f.st == St::Rise && dies) return R.frame(s, "die", f.dir, fl(f.t / .7 * 6));
	if (f.st == St::Dead && dies) return R.frame(s, "die", f.dir, fl((1 - f.t / (grand(f) ? 1.5 : .5)) * 7));
	if (f.st == St::Wind) return R.frame(s, "atk", f.dir, std::min(3, fl((1 - f.t / f.wl) * 4.6)));
	if (f.st == St::Leap) return R.frame(s, "atk", f.dir, 5);
	if (f.atk > 0) return R.frame(s, "atk", f.dir, 4 + fl((1 - f.atk) * 4));
	if (f.show > 0) return R.frame(s, "show", f.dir, fl((1 - f.show / ShowTime) * 6));
	if (f.walking) return R.frame(s, "walk", f.dir, fl(f.stride / (f.sz > 1.3 ? 1.9 : 1.3) * 8 + f.ph) % 8);
	return R.frame(s, "idle", f.dir, fl(q * 3.2) % 4);
}

/** Hvordan fienden ser ut akkurat nå. Et treff lyser den opp og kaster hodet bort fra slaget. */
ActorStyle Game::foeStyle(const Actor& f) const
{
	const bool dies = f.sheet->a.count("die") > 0;
	ActorStyle o;
	if (f.st == St::Dead) o.dissolve = !dies ? 1 - f.t / .5 : grand(f) ? clampd(.6 - f.t, 0, 1) * 1.6 : f.t < .12 ? .6 : 0;
	else if (f.st == St::Rise && !dies) o.dissolve = f.t / .7;
	o.flash = f.flash > 0 && save.flash ? R.White : 0;
	o.lean = f.joltX * f.jolt * f.jolt;
	o.rim = f.cold > 0 ? hexColor("#6ab8e8") : f.named >= 0 ? mightDef(namedDef(f.named).first).color : f.elite ? hexColor("#e6b33e") : f.trick == Trick::Burst ? hexColor(std::sin(t * 7 + f.ph) > 0 ? "#ff8a34" : "#a33a1c") : f.trick == Trick::Pack ? hexColor("#b86cc4") : 0;
	o.fade = f.type == Foe::Gjenferd || f.part >= 0; o.ghost = f.type == Foe::Minne;
	return o;
}

/** Arket helten tegnes fra. En fange som er satt fri, har fillete klær og et sverd eller en bue. */
const Sheet& Game::figure(const Player& h) const { return h.guest ? assets.sheets.at(classDef(h.cls).melee ? "prisoner" : "prisonerbow") : dressed(h.cls); }

int Game::heroFrame(const Player& h) const
{
	const Sheet& s = figure(h);
	if (h.guest)
	{
		// Fangene har færre bilder enn heltene: fire med sats og fire etter at slaget eller pilen er sluppet
		const double at_ = h.cls == Cls::Hunter ? DrawBow : .78;
		if (h.dash > 0) return R.frame(s, "walk", h.dir, 2);
		if (h.hit > 0) return R.frame(s, "atk", h.dir, h.hit > at_ ? std::min(3, fl((1 - h.hit) / (1 - at_) * 4)) : std::min(7, 4 + fl((at_ - h.hit) / at_ * 4)));
		return h.mv > .25 ? R.frame(s, "walk", h.face, fl(h.stride * 8) % 8) : R.frame(s, "idle", h.face, fl(t * 3) % 4);
	}
	if (h.dash > 0) return R.frame(s, "roll", h.dir, fl((1 - h.dash / DashTime) * 8));
	if (h.pose >= 0)
	{
		// Evnen virker med en gang, så stillingen starter der staven treffer gulvet eller pilen er spent
		const bool grave = h.cls == Cls::Wizard; const int first = grave ? 3 : 4, n = grave ? 8 : 10;
		return R.frame(s, grave ? "nova" : "regn", h.dir, std::min(n - 1, h.pose < .03 ? first : first + 1 + fl((h.pose - .03) / .08)));
	}
	if (h.hit > 0 && h.cls == Cls::Hunter)
	{
		// Bildene: 0 løft, 1 og 2 hent pil, 3 til 6 trekk, 7 slipp, 8 følg etter, 9 til 11 senk. Skyter han videre, hentes neste pil i stedet for at buen senkes.
		static const int Next[] = {7, 8, 1, 1, 2};
		if (h.hit > DrawBow) { const double k = (1 - h.hit) / (1 - DrawBow); return R.frame(s, "atk", h.dir, h.chain ? 3 + fl(k * 4) : fl(k * 7)); }
		const int k = clampi(fl((DrawBow - h.hit) / DrawBow * 5), 0, 4);
		return R.frame(s, "atk", h.dir, h.keep ? Next[k] : 7 + k);
	}
	if (h.hit > 0) return R.frame(s, h.cls == Cls::Warrior && h.combo ? (h.combo == 1 ? "atk1" : "atk2") : "atk", h.dir, h.hit > .78 ? fl((1 - h.hit) / .22 * 3) : h.hit > .5 ? 3 + fl((.78 - h.hit) / .28 * 3) : 6 + fl((.5 - h.hit) / .5 * 4));
	const bool go = h.mv > .25;
	if (h.drawn > 0 && h.drawn < 1) return R.frame(s, go ? "drawgo" : "draw", h.face, fl(h.drawn * 6));
	if (h.drawn <= 0) return go ? R.frame(s, "stroll", h.face, fl(h.stride * 12) % 12) : R.frame(s, "rest", h.face, fl(t * 3.6) % 6);
	return go ? R.frame(s, "walk", h.face, fl(h.stride * 12) % 12) : R.frame(s, "idle", h.face, fl(t * 4.5) % 6);
}

void Game::drawEffect(Effect& e, double dt)
{
	e.t += dt;
	if (!e.boom && !e.side) return; // lyssøylen i drawSong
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
		if (m[1] < 0) { m[1] = 1; m[0] = spark(); }
		int X, Y;
		R.project(0, 0, 0, X, Y);
		R.px(pm(fl(m[0] * R.VW + std::sin(t * .6 + static_cast<double>(i)) * 4) + X, R.VW), pm(fl(m[1] * R.VH) + Y, R.VH), i % 3 ? d : c);
	}
}

void Game::draw(double dt)
{
	auto cast_ = [&](const Spell& q) { return AbilityFx::Cast{q.a, q.x, q.z, q.dir, q.tx, q.tz, party[static_cast<size_t>(q.by)].shield}; };
	const bool menu = atMenu();
	// kamera
	const double q = menu ? 1 : windowed() ? 0 : 1 - std::exp(-dt * 7); // bak vinduet står bildet stille
	double tx = p.x, tz = p.z;
	if (!menu && mouseUsed) { const double a = mouseX * 2 - 1, b = 1 - mouseY * 2; tx += (a - b) * .7; tz += (-a - b) * .7; }
	if (const Cell* c = F.spec.hub && !menu ? cellAt(p.x, p.z) : nullptr; c && c->room == 0) { tx = tx * .4 + (F.rooms[0].cx - 1.6) * .6; tz = tz * .4 + (F.rooms[0].cz - 1.6) * .6; } // alle dørene er i bildet
	Actor* B = boss();
	if (B && arriving()) { tx = B->x + .9; tz = B->z + .9; }
	else if (B && hyp(B->x - p.x, B->z - p.z) < 10) { tx += (B->x - p.x) * .3 - .6; tz += (B->z - p.z) * .3 - .6; }
	lookX = lerp(lookX, tx, q); lookZ = lerp(lookZ, tz, q); lookY = lerp(lookY, p.y + .7, q);
	shake = std::max(0., shake - dt * 1.8);
	const double sx = rnd((spark() - .5) * shake * 22), sy = rnd((spark() - .5) * shake * 22);
	R.begin(lookX, lookY, lookZ, menu ? -R.VW * .21 : sx, menu ? -14 : sy);

	if (!menu)
	{
		for (const Actor& f : foes) if (f.inReach() && f.st != St::Pile) R.shadow(f.x, f.z, groundH(f.x, f.z), .36 * f.sz);
		for (const Pot& o : pots) R.shadow(o.x, o.z, groundH(o.x, o.z), .30);
		if (over <= 0) for (const Player* h : standing()) R.shadow(h->x, h->z, groundH(h->x, h->z), .36);
		// Skjoldet følger helten og slukner med siste bein
		for (Spell& sp : spells) { sp.t += dt; if (sp.a == Ability::Shield) { const Player& h = party[static_cast<size_t>(sp.by)]; sp.x = h.x; sp.z = h.z; if (h.shield <= 0) sp.t = 99; } }
		spells.erase(std::remove_if(spells.begin(), spells.end(), [](const Spell& sp) { return sp.t >= AbilityFx::length(sp.a); }), spells.end());
		AbilityFx floor_(R);
		for (const Spell& sp : spells) floor_.under(cast_(sp), sp.t);
		drawNamedFloor(); drawEchoFloor();
		drawFuses();
		for (const Candle& l : candles)
		{
			if (l.on) continue;
			// Hel ring først når helten står i den, så den ikke ligner forvarselet på et slag
			const double r = 1.25 + .05 * std::sin(t * 4);
			R.ground(l.x, l.z, l.h, 1.35, [&](double a, double b, int X, int Y) { const double d = hyp(a, b); return d < r && d > r - .07 && (l.v > 0 || std::sin(std::atan2(a, b) * 8) > .35) ? Ink{l.v > 0 ? Fire1 : Fire2, 2} : Ink{Fire1, l.v > 0 && d < 1.25 * l.v && ((X + Y) & 1) ? 1 : 0}; });
		}
		for (const Ring& r : rings)
			if (r.r > .3 && r.part < 0) R.ground(r.x, r.z, 0, r.r + .1, [&](double a, double b, int, int) { const double d = hyp(a, b) - r.r; return d > .1 || d < -.42 ? Ink{} : d > -.04 ? Ink{Fire0, 2} : d > -.18 ? Ink{Fire1, 2} : Ink{Fire2, 1}; });
	}
	if (!menu) drawDropFloor();
	if (!menu) drawGlow();
	if (arriving()) drawShock();
	if (!menu) for (size_t i = 0; i < F.doors.size(); i++)
	{
		// En tynn tåke siver ut over gulvet foran en åpen dør
		const Doorway& d = F.doors[i];
		const double k = clampd(swing[i] * 1.6 - .5, 0, 1);
		if (k > 0) R.ground(d.x() + (d.fx ? .9 : 0), d.z() + (d.fx ? 0 : .9), 0, 1.3, [&](double a, double b, int X, int Y)
		{
			const double out = (d.fx ? a : b) + .9, side = std::fabs(d.fx ? b : a), v = (1 - out / 2.1) * (1 - side / (.45 + .3 * out));
			if (out < 0 || v <= 0) return Ink{};
			const double wave = .6 + .4 * std::sin(out * 6 - t * 2 + std::sin(side * 5 + t * .8) * 1.3);
			return Ink{hexColor(d.road == Road::Gear ? "#a8501e" : "#2a8f86"), v * wave * k > .22 + R.dither(X, Y) * .55 ? 1 : 0};
		});
	}
	for (size_t i = 0; i < F.doors.size(); i++) if (F.doors[i].stair) R.stair(F.doors[i], t); else R.door(F.doors[i], t, swing[i], menu ? 0 : chains[i]);
	for (size_t i = 0; i < F.doors.size(); i++) if (F.doors[i].road != Road::None) R.medal(F.doors[i], t, !menu && nearWay() == static_cast<int>(i));
	if (!menu && !F.bars.empty()) drawBars();
	if (!menu && F.horde >= 0) drawHorde();
	if (!menu) drawSpree();
	if (!menu && (F.spec.hub || !F.bars.empty())) outlines();
	aimed = false;
	if (!menu && !F.cages.empty()) drawInmates();
	if (!menu)
	{
		const Actor* under = nullptr;
		if (mode == Mode::Play && hasMouse && mouseUsed && !peaceful()) for (const Actor& f : foes) if (f.inReach() && f.st != St::Pile && R.touches(*f.sheet, foeFrame(f), f.x, f.y, f.z, pointerX, pointerY)) under = &f;
		aimed = under;
		for (const Actor& f : foes)
		{
			const bool floats = f.D->fly;
			// Forvarselet er i kroppen: fienden tar sats bakover, skjelver litt, og kaster seg fram når slaget kommer
			const double w = f.st == St::Wind ? 1 - f.t / f.wl : 0, sats = f.st == St::Wind ? -.20 * std::min(1., w * 1.8) * f.sz + (w > .6 ? std::sin(t * 60) * .025 : 0) : arriving() && f.type == F.spec.boss ? -arrivalBack(f) : f.atk * .24;
			const double bx = std::sin(f.dir) * sats, bz = std::cos(f.dir) * sats;
			if (&f == under) R.outline(*f.sheet, foeFrame(f), f.x + bx, f.y + (floats ? .12 + std::sin(t * 3 + f.ph) * .05 : 0), f.z + bz, hexColor("#ff5038"));
			R.actor(*f.sheet, foeFrame(f), f.x + bx, f.y + (floats ? .12 + std::sin(t * 3 + f.ph) * .05 : 0), f.z + bz, foeStyle(f));
			if (f.ward > 0 && f.alive()) drawWard(f);
			if (f.type == Foe::Minne && f.alive() && spark() < dt * 9) { const double a = spark() - .5, b = spark() - .5; bits.push_back({f.x + a * .6, .3, f.z + b * .6, 0, .9, 0, .9, hexColor("#8df0cc"), 1, true}); }
		}
		static const char* const PotName[] = {"krukke", "kasse", "tonne", "kisteZ", "kisteX"};
		const Sheet& things = assets.sheets.at("props");
		for (const Pot& o : pots) R.actor(things, things.names.at(PotName[o.kind]), o.x, groundH(o.x, o.z), o.z, ActorStyle());
		for (size_t i = 0; i < F.posts.size(); i++)
		{
			// De to heltene som ikke er i bruk, venter ved bålet
			const Cell& c = F.cells[static_cast<size_t>(F.posts[i])];
			const Sheet& s = dressed(static_cast<Cls>((static_cast<int>(p.cls) + 1 + static_cast<int>(i)) % 3));
			R.shadow(c.i, c.j, c.h, .36);
			R.actor(s, R.frame(s, "rest", std::atan2(F.cells[static_cast<size_t>(F.lights[0])].i - c.i, F.cells[static_cast<size_t>(F.lights[0])].j - c.j), fl(t * 4 + static_cast<double>(i) * 2) % 6), c.i, c.h, c.j, ActorStyle());
		}
		// Den spilleren styrer, tegnes sist og i sitt eget lag, for kameraet følger den
		if (over <= 0 && mode != Mode::End) for (int n = heroes; n-- > 0;)
		{
			const Player& h = party[static_cast<size_t>(n)];
			if (h.down) continue;
			const Sheet& s = figure(h);
			const u32 cc = classDef(h.cls).color;
			const int fi = heroFrame(h);
			ActorStyle o;
			o.half = cc; if (!h.guest) o.size = 1 + std::min(.35, run.grown * .04);
			if (h.dash > 0) for (const double k : {.6, .3}) R.actor(s, fi, lerp(h.x, h.fx, k), h.y, lerp(h.z, h.fz, k), o);
			const bool blink = h.blink && h.inv > 0 && h.inv < .9 && fl(t * 16) % 2;
			if (!blink || h.inv >= .78) { o.half = 0; o.xray = leaving >= 0 ? 0 : cc; o.flash = blink && save.flash ? R.White : 0; }
			if (!n) R.heroBegin();
			R.actor(s, fi, h.x, h.y + (h.dash > 0 ? .12 : 0), h.z, o);
			if (!n) R.heroEnd(h.x, h.y + (h.dash > 0 ? .12 : 0), h.z);
		}
	}
	if (!menu) { lightUp(); R.shine(); } // før flammer og skudd, for de lyser selv
	for (size_t i = 0; i < R.flames.size(); i++) { const Flame& f = R.flames[i]; R.flame(f.x, f.y, f.z, f.s, t, static_cast<double>(i)); }
	for (const Candle& l : candles) if (l.on || l.v > .15) R.flame(l.x, l.h + .86, l.z, l.on ? 1.6 : .4 + l.v, t, l.x);
	if (F.spec.hub && !menu) { const Cell& a = F.cells[static_cast<size_t>(F.altar)]; R.flame(a.i, 1.02, a.j, 2.4, t, 3, "soul"); if (spark() < dt * 7) { const double u = spark() - .5, v = spark() - .5; bits.push_back({a.i + u * .7, 1.1, a.j + v * .7, 0, 1.1, 0, 1.3, hexColor("#6af0d0"), 1.2, true}); } }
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
		if (s.kind == 4 || s.kind == 6) continue;
		if (s.kind == 5) { R.glow(s.x, s.y, s.z, 8, hexColor("#3cc4ae")); R.flame(s.x, s.y - .1, s.z, .9, t + s.x, 2, "soul"); continue; }
		if (s.kind == 1) { R.glow(s.x, s.y, s.z, 11, s.mine ? assets.ramp("arc")[2] : assets.ramp("ghost")[4]); R.orb(s.x, s.y, s.z, s.mine ? 4 : 3, s.mine ? "arc" : "ghost"); continue; }
		const bool bone = s.kind == 0;
		const double a = s.dir + (bone || s.kind == 3 ? t * 22 : 0), l = bone ? .2 : .36, z = Renderer::depth(s.x, s.y, s.z) - .3;
		int x0, y0, x1, y1;
		R.project(s.x - std::sin(a) * l, s.y, s.z - std::cos(a) * l, x0, y0);
		R.project(s.x + std::sin(a) * l, s.y, s.z + std::cos(a) * l, x1, y1);
		if (!s.mine) R.glow(s.x, s.y, s.z, 8, R.Red);
		if (s.kind == 2)
		{
			// Et lyst drag etter pilen gir den fart
			int x2, y2;
			R.project(s.x - std::sin(a) * 1.3, s.y, s.z - std::cos(a) * 1.3, x2, y2);
			R.line(x2, y2, x0, y0, z, [&](double k) { return k > .55 || fl(k * 40) % 2 ? hexColor(k > .5 ? "#d8c8a8" : "#8b7467") : R.Ink0; });
		}
		R.line(x0, y0 + 1, x1, y1 + 1, z, [&](double) { return R.Ink0; });
		R.line(x0, y0, x1, y1, z, [&](double k) { return bone ? hexColor(k < .15 || k > .85 ? "#fbf3d6" : "#cdb388") : s.kind == 3 ? hexColor(k > .35 ? "#dfe6ea" : "#8a5a34") : hexColor(k > .8 ? "#fbf7e6" : k < .28 ? "#db5033" : "#c2955f"); });
	}
	if (!menu) drawDrops();
	if (!menu) { drawEchoes(); drawNamed(); drawPortal(); }
	AbilityFx magic(R);
	for (const Spell& sp : spells) magic.over(cast_(sp), sp.t);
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
	if (F.spec.theme == Theme::Hoffet && !menu) drawCourt();
	if ((has(Rule::Morke) || F.spec.unlit) && !menu) R.dark();
	if (song.on && !menu) drawSong();
	R.eyes();
	drawMotes(dt);
	if (menu) { R.dim(windowed() ? 2 : 3); if (mode == Mode::Menu) R.portrait(static_cast<int>(save.cls), fl(t * 5) % 6, rnd(R.VW * .73), R.VH / 2 + 62, t); }
	red = std::max(0., red - dt * 2.5);
	ui(dt);
	if (fade > 0 && !menu) { const int k = clampi(cei((1 - fade) * 8), 0, 8); if (k < 8) R.dim(k); }
	R.lift();
}
}
