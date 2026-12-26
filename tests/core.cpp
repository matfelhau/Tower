// Tester spillkjernen uten Unreal. Bygg og kjør: se README.md i unreal/.
//   core gen            bygger tusenvis av etasjer og sjekker at alt kan nås
//   core shot <mappe>   lagrer bilder (PPM) av meny, alle temaer og kamp
//   core bot <klasse>   spiller åtte runder automatisk
//   core film <mappe>   lagrer en kort kamp med hver klasse, bilde for bilde
//   core audio          måler miksen: forvrengning, retning, overganger og styrke
//   core listen <klasse> <dør> <fil.wav>  lagrer lyden av halvannet minutt med boten
//   core input          går gjennom menyer, pause og død med tastetrykk
#include "TowerCore.h"
#include <set>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
using namespace tower;

static std::vector<u8> bytes(const char* p) { std::ifstream f(p, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }
/** Setter sammen spillbildet og grensesnittet slik Unreal-laget gjør det. */
static void ppm(const Game& g, const std::string& p)
{
	const int s = g.scale(), u = g.uiScale(), W = std::min((g.R.VW - 1) * s, g.U.W * u), H = std::min((g.R.VH - 1) * s, g.U.H * u);
	const Renderer::Layer& h = g.R.hero;
	const int ox = rnd(g.R.subX * s), oy = rnd(g.R.subY * s), hx = rnd((h.x + h.dx - g.R.subX) * s), hy = rnd((h.y + h.dy - g.R.subY) * s);
	std::ofstream o(p, std::ios::binary);
	o << "P6 " << W << " " << H << " 255\n";
	for (int y = 0; y < H; y++)
		for (int x = 0; x < W; x++)
		{
			const u32 a = g.U.px[static_cast<size_t>(y / u * g.U.W + x / u)];
			u32 c = a ? a : g.R.FB[static_cast<size_t>(std::min(g.R.VH - 1, (y + oy) / s) * g.R.VW + std::min(g.R.VW - 1, (x + ox) / s))];
			if (!a && x >= hx && y >= hy && x < hx + h.w * s && y < hy + h.h * s) if (const u32 q = h.px[static_cast<size_t>((y - hy) / s * h.w + (x - hx) / s)]) c = q;
			const char q[3] = {static_cast<char>(c), static_cast<char>(c >> 8), static_cast<char>(c >> 16)};
			o.write(q, 3);
		}
}
static void raw(const Renderer& r, const std::string& p)
{
	std::ofstream o(p, std::ios::binary);
	for (const u32 c : r.FB) { const char q[3] = {static_cast<char>(c), static_cast<char>(c >> 8), static_cast<char>(c >> 16)}; o.write(q, 3); }
}
/** Bygger tusenvis av etasjer og sjekker at alt kan nås, og at utgangen er en dør i en vegg. */
/** Reglene for The Endless Cells: alt kan nås med spakene man kommer til, spaken er nærmere enn porten, og et vaktrom ligger ved en celleblokk. */
static bool prison(const Floor& f)
{
	std::vector<Cell> now = f.cells; std::vector<char> pulled(f.bars.size(), 0);
	bool ports = false, exit = flood(now, f.start)[static_cast<size_t>(f.gate)] < 0, fine = true;
	const std::vector<int> all = flood(unbarred(f, false), f.start);
	auto beside = [](const std::vector<int>& d, int n) { int o = 1 << 30; for (const int m : {n + GridN, n - GridN, n + 1, n - 1}) if (d[static_cast<size_t>(m)] >= 0) o = std::min(o, d[static_cast<size_t>(m)]); return o; };
	for (size_t k = 0; k < f.bars.size(); k++)
	{
		const Bars& b = f.bars[k];
		fine &= b.lever >= 0 && !f.cells[static_cast<size_t>(b.lever)].isFree();
		for (const int n : b.tiles) fine &= !f.cells[static_cast<size_t>(n)].isFree();
		if (b.kind == Bars::Port) { ports = true; fine &= beside(all, b.lever) < all[static_cast<size_t>(b.tiles[1])]; }
		else { const Cage& c = f.cages[static_cast<size_t>(b.cage)]; fine &= c.cells.size() >= 4 && std::count(c.cells.begin(), c.cells.end(), c.spot) == 1 && hyp(b.lever / GridN - b.x, b.lever % GridN - b.z) < 3; }
	}
	for (size_t round = 0; round <= f.bars.size(); round++)
	{
		const std::vector<int> d = flood(now, f.start);
		for (size_t k = 0; k < f.bars.size(); k++) if (!pulled[k] && beside(d, f.bars[k].lever) < 1 << 30) { pulled[k] = 1; for (const int n : f.bars[k].tiles) now[static_cast<size_t>(n)].solid = false; }
	}
	const std::vector<int> d = flood(now, f.start);
	for (size_t k = 0; k < now.size(); k++) fine &= !now[k].isFree() || d[k] >= 0;
	int guards = 0, friends = 0, enemies = 0, treasure = 0;
	for (const Room& m : f.rooms)
	{
		const RoomDef& q = roomDefs()[static_cast<size_t>(m.def)];
		if (q.kin != KinGuard) continue;
		guards++;
		fine &= std::any_of(m.links.begin(), m.links.end(), [&](int o) { return roomDefs()[static_cast<size_t>(f.rooms[static_cast<size_t>(o)].def)].kin == KinBlock; });
	}
	for (const Cage& c : f.cages) { friends += c.who == Inmate::Friend; enemies += c.who == Inmate::Enemy; treasure += c.who == Inmate::Treasure; }
	for (const FoeSpawn& q : f.foes) fine &= f.cells[static_cast<size_t>(q.cell)].cage < 0;
	return fine && ports && exit && guards && friends && friends < 3 && enemies && treasure;
}

static int gen()
{
	int bad = 0, n = 0, elsewhere = 0, alike = 0, blocked = 0, poor = 0, loud = 0, moved = 0;
	const std::vector<RoomDef>& defs = roomDefs();
	std::vector<std::set<int>> sets(defs.size()), turns(defs.size());
	for (const RoomDef& d : defs)
	{
		// Kartene: odde mål, gulv i enden av midtradene, og minst tre møbleringer (sjefen har én)
		const size_t H = d.map.size(), W = std::string(d.map[0]).size();
		bool ok = H % 2 && W % 2 && H <= (d.theme == Theme::Klokke ? 23 : 15) && W <= (d.theme == Theme::Klokke ? 23 : 15) && (d.theme == Theme::Klokke || d.sets.size() >= 3);
		for (const char* row : d.map) ok &= std::string(row).size() == W && std::string(row).find_first_not_of(d.theme == Theme::Celler ? " .Fabcdefgho#=DJL" : " .Fabcdefgh") == std::string::npos;
		ok = ok && d.map[0][W / 2] != ' ' && d.map[H - 1][W / 2] != ' ' && d.map[H / 2][0] != ' ' && d.map[H / 2][W - 1] != ' ';
		if (!ok) { std::printf("      kartet til %s er feil\n", d.name); bad++; }
	}
	auto check = [&](const FloorSpec& sp)
	{
		Floor f = buildFloor(sp);
		const std::vector<Cell> wide = unbarred(f, true);
		const std::vector<int> d = flood(wide, f.start);
		bool ok = true;
		for (size_t k = 0; k < f.cells.size(); k++) ok &= !wide[k].isFree() || d[k] >= 0;
		if (f.spec.theme == Theme::Celler) ok &= prison(f);
		if (!f.theme().boss) { ok &= f.doors.size() == 1 && d[static_cast<size_t>(f.gate)] > 6; elsewhere += f.gate_().room == f.start_().room; }
		for (const FoeSpawn& q : f.foes) ok &= f.cells[static_cast<size_t>(q.cell)].isFree();
		for (const int q : f.lights) ok &= d[static_cast<size_t>(q)] >= 0;
		for (const Pot& q : f.pots) { const int k = at(rnd(q.x), rnd(q.z)); ok &= k >= 0 && f.cells[static_cast<size_t>(k)].used; }
		blocked += f.blocked;
		const Floor again = buildFloor(sp);
		moved += again.start != f.start || again.gate != f.gate || again.foes.size() != f.foes.size() || again.fixtures.size() != f.fixtures.size() || again.pots.size() != f.pots.size();
		int jobs = 0;
		for (const Room& m : f.rooms)
		{
			sets[static_cast<size_t>(m.def)].insert(m.set); turns[static_cast<size_t>(m.def)].insert(m.turn); jobs |= m.job;
			for (const int q : m.links) alike += f.rooms[static_cast<size_t>(q)].def == m.def;
			int foes = 0, chests = 0;
			for (const FoeSpawn& q : f.foes) foes += f.cells[static_cast<size_t>(q.cell)].room == m.id;
			for (const Pot& q : f.pots) { const int k = at(rnd(q.x), rnd(q.z)); chests += q.kind > 2 && k >= 0 && f.cells[static_cast<size_t>(k)].room == m.id; }
			if (m.job == JobTreasure) poor += chests < 1;
			if (m.job == JobRest) loud += foes > 0;
		}
		if (!f.theme().boss && f.rooms.size() >= 5) ok &= jobs == (JobStart | JobFight | JobTreasure | JobRest | JobGoal);
		bad += !ok; n++;
	};
	for (u32 s = 1; s <= 250; s++) for (const DoorDef& d : doorDefs()) for (const FloorSpec& sp : planDoor(d, s * 31)) check(sp);
	for (size_t k = 0; k < defs.size(); k++)
		if (sets[k].size() != defs[k].sets.size() || turns[k].size() != (defs[k].turn == TurnAny ? 8u : 2u)) { std::printf("      %s: %zu av %zu møbleringer og %zu retninger brukt\n", defs[k].name, sets[k].size(), defs[k].sets.size(), turns[k].size()); bad++; }
	std::printf("%d etasjer, %d feil, %d med utgangen i startrommet\n", n, bad, elsewhere);
	std::printf("      %d like rom ved siden av hverandre, %d avstengte møbleringer, %d skattrom uten kiste, %d rolige rom med fiender, %d ulike av samme frø\n", alike, blocked, poor, loud, moved);
	return bad + alike + blocked + poor + loud + moved;
}

static Run labRun(Cls c, Theme t, Goal g, int rule, u32 seed)
{
	Run r; FloorSpec s;
	s.theme = t; s.goal = g; s.seed = seed; s.depth = 1;
	if (rule >= 0) s.rules = {static_cast<Rule>(rule)};
	r.cls = c; r.lab = true; r.plan = {s};
	return r;
}

static void shots(Game& g, const std::string& dir)
{
	Input still; still.hasMouse = true; still.mouseX = .62; still.mouseY = .4;
	auto play = [&](int n) { for (int i = 0; i < n; i++) g.tick(.0166, still); };
	g.resize(1920, 1080);
	for (int c = 0; c < 3; c++) { g.save.cls = static_cast<Cls>(c); g.showMenu(); play(3); ppm(g, dir + "/meny" + std::to_string(c) + ".ppm"); }
	g.save.cls = Cls::Warrior; g.startRun(1); play(20); ppm(g, dir + "/kort.ppm");
	g.begin(labRun(Cls::Hunter, Theme::Klokke, Goal::Boss, -1, 5)); play(20); ppm(g, dir + "/kortboss.ppm");
	// Kart og pause: gå gjennom noen rom, så kartet har noe å vise
	Run r;
	for (u32 k = 1; r.plan.empty() || r.plan[1].theme != Theme::Krypt || r.plan[1].goal != Goal::Sjeler; k++) r.plan = planRun(k, 0);
	r.i = 1; g.begin(r); g.p.inv = 1e9; g.run.time = 192; g.run.kills["skjelett"] = 23;
	const Player home = g.p;
	for (size_t k = 0; k < g.F.rooms.size(); k += 2) { const Room& m = g.F.rooms[k]; for (int q = -5; q < 6; q++) if (const Cell* c = g.cellAt(m.cx + q, m.cz + 1)) if (c->isFree()) { g.p.x = c->i; g.p.z = c->j; play(2); } }
	g.p.x = home.x; g.p.z = home.z; play(240); g.p.hp = 4; g.p.dcd = .3; play(1); ppm(g, dir + "/spill.ppm");
	g.pause(true); play(1); ppm(g, dir + "/pause.ppm"); g.pause(false);
	g.p.inv = 0; g.p.hp = 0; g.over = .05; g.cause = "Skeleton"; play(60); ppm(g, dir + "/slutt.ppm");
	const Goal goals[] = {Goal::Sjeler, Goal::Lys, Goal::Lys, Goal::Nokkel, Goal::Boss};
	for (int t = 0; t < 5; t++)
	{
		g.begin(labRun(static_cast<Cls>(t % 3), static_cast<Theme>(t), goals[t], t < 4 ? t : -1, 77));
		if (t < 4) { const Room& m = g.F.rooms[static_cast<size_t>(g.F.rooms[static_cast<size_t>(g.F.start_().room)].links[0])]; for (int q = 0; q < 8; q++) if (Cell* c = g.cellAt(m.cx + q - 4, m.cz + 1)) if (c->isFree()) { g.p.x = c->i; g.p.z = c->j; break; } }
		else { g.p.x -= 4; g.p.z -= 5; }
		g.p.inv = 99;
		play(250);
		g.p.hit = 0; g.p.cd = 0; g.attack();
		play(5);
		ppm(g, dir + "/tema" + std::to_string(t) + ".ppm");
	}
	// Utgangen: veien er åpen og helten står et stykke fra døren
	g.begin(labRun(Cls::Hunter, Theme::Druknet, Goal::Sjeler, -1, 31)); g.foes.clear(); g.p.inv = 99; g.F.need = 0; g.p.x = g.F.gate_().i + 1; g.p.z = g.F.gate_().j + 1;
	play(20); ppm(g, dir + "/utgang0.ppm"); play(70); ppm(g, dir + "/utgang1.ppm");
	// Sammenlignes piksel for piksel med nettleserversjonen: bare den bakte etasjen
	for (int t = 0; t < 5; t++)
	{
		FloorSpec s; s.theme = static_cast<Theme>(t); s.goal = t < 4 ? Goal::Sjeler : Goal::Boss; s.seed = 21;
		if (t == 2) s.rules = {Rule::Morke};
		Floor f = buildFloor(s);
		const auto a = std::chrono::steady_clock::now();
		g.R.size(480, 270); g.R.build(f);
		std::printf("bygg %d: %d ms\n", t, static_cast<int>(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count()));
		g.R.begin(f.start_().i, .7, f.start_().j);
		raw(g.R, dir + "/bakt" + std::to_string(t) + ".rgb");
	}
	g.showMenu();
}

/** Kort kampsekvens, ett bilde per 1/30 sekund: mot skjeletter, med slag og dash. */
static void film(Game& g, const std::string& dir)
{
	g.resize(1280, 720);
	for (int c = 0; c < 3; c++)
	{
		g.begin(labRun(static_cast<Cls>(c), Theme::Krypt, Goal::Sjeler, 0, 12));
		g.foes.clear(); g.p.hp = g.p.max = 6;
		for (int i = 0; i < 4; i++) g.spawn(Foe::Skjelett, g.p.x + 4 - i, g.p.z + 1 + i, false);
		g.p.x -= 1.5; g.p.z -= 1.5; g.p.inv = 9;
		for (int n = 0; n < 150; n++)
		{
			Input in; in.hasMouse = in.mouseMoved = true;
			const Actor* f = nullptr; double d = 1e9;
			for (const Actor& e : g.foes) if (e.alive() && hyp(e.x - g.p.x, e.z - g.p.z) < d) { d = hyp(e.x - g.p.x, e.z - g.p.z); f = &e; }
			int X = 213, Y = 120;
			if (f) g.R.project(f->x, .8, f->z, X, Y);
			in.mouseX = static_cast<double>(X) / g.R.VW; in.mouseY = static_cast<double>(Y) / g.R.VH;
			in.attackByMouse = n > 25 && d < (c ? 8 : 1.9);
			if (f && d > (c ? 5 : 1.7) && n > 12) { const double x = f->x - g.p.x, z = f->z - g.p.z; in.moveX = (x - z) / d; in.moveY = -(x + z) / d; }
			in.dash = n % 70 == 68;
			g.tick(1 / 60., in); Input rest = in; rest.dash = false; g.tick(1 / 60., rest);
			char name[32]; std::snprintf(name, sizeof(name), "/f%d_%03d.ppm", c, n); ppm(g, dir + name);
		}
	}
}

static std::vector<float>* tape = nullptr; // lyden av runden, når den skal lagres
static void bot(Game& g, Cls cls, int door)
{
	Rng q(5);
	int worst = 0;
	for (int n = 0; n < 8; n++)
	{
		g.save.cls = cls; g.save.hasGhost = n % 2; g.save.ghostDepth = n % 4; g.save.ghostDoor = 1; g.save.ghostCls = cls;
		// De fire siste rundene har alle ferdighetene, så hver av dem blir brukt
		g.save.tree(cls) = Talents(); if (n >= 4) for (int i = 0; i < TalentCount; i++) g.save.tree(cls).add(cls, i);
		g.startRun(door >= 0 ? door : n == 6 ? 2 : 1);
		g.useBot = true;
		int t = 0;
		while (g.mode == Mode::Play && t++ < 900 * 30)
		{
			Player& p = g.p;
			const bool melee = cls == Cls::Warrior;
			auto sees = [&](const Actor& f) { const double d = hyp(f.x - p.x, f.z - p.z); for (double s = .3; s < d; s += .3) if (g.wallAt(p.x + (f.x - p.x) / d * s, p.z + (f.z - p.z) / d * s)) return false; return true; };
			const Actor* near_ = nullptr; double nd = 1e9;
			for (const Actor& f : g.foes) { const double d = hyp(f.x - p.x, f.z - p.z); if (f.alive() && f.st != St::Idle && d < nd && sees(f)) { nd = d; near_ = &f; } }
			auto go = [&](double x, double z)
			{
				const Cell* c = g.cellAt(x, z);
				const std::vector<int> d = flood(g.F.cells, c ? at(c->i, c->j) : p.safe);
				const int i = rnd(p.x), j = rnd(p.z);
				double mx = x, mz = z; int b = at(i, j) < 0 || d[static_cast<size_t>(at(i, j))] < 0 ? 1 << 30 : d[static_cast<size_t>(at(i, j))];
				const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
				if (hyp(x - p.x, z - p.z) > .9) for (const auto& e : D) { const int k = at(i + e[0], j + e[1]); if (k >= 0 && d[static_cast<size_t>(k)] >= 0 && d[static_cast<size_t>(k)] < b) { b = d[static_cast<size_t>(k)]; mx = i + e[0]; mz = j + e[1]; } }
				const double l = std::max(hyp(mx - p.x, mz - p.z), 1e-6);
				g.botX = (mx - p.x) / l; g.botZ = (mz - p.z) / l;
			};
			double x = 0, z = 0;
			const bool aim = g.target(x, z);
			if (aim && !g.open)
			{
				// Nærmest å gå til, ikke i luftlinje. Ellers kan boten snu fram og tilbake mellom to mål
				const Cell* c = g.cellAt(p.x, p.z);
				const std::vector<int> d = flood(g.F.cells, c ? at(c->i, c->j) : p.safe);
				int least = 1 << 30;
				auto see = [&](double a, double b) { const Cell* e = g.cellAt(a, b); const int k = e ? d[static_cast<size_t>(at(e->i, e->j))] : -1; if (k >= 0 && k < least) { least = k; x = a; z = b; } };
				if (g.F.spec.goal == Goal::Lys) for (const Candle& l : g.candles) { if (!l.on) see(l.x, l.z); }
				if (g.F.spec.goal == Goal::Sjeler) for (const Actor& f : g.foes) { if (f.alive()) see(f.x, f.z); }
			}
			g.botX = g.botZ = 0;
			if (aim) go(x, z);
			const bool lighting = g.F.spec.goal == Goal::Lys && aim && !g.open && hyp(x - p.x, z - p.z) < .8;
			if (lighting) g.botX = g.botZ = 0;
			if (near_ && nd < (melee ? 1.7 : 6))
			{
				if (melee && nd > 1.3) go(near_->x, near_->z);
				else if (!melee && nd < 2.4 && !lighting) { g.botX = -(near_->x - p.x) / nd; g.botZ = -(near_->z - p.z) / nd; }
				else if (!g.open && !lighting) g.botX = g.botZ = 0;
				p.dir = std::atan2(near_->x - p.x, near_->z - p.z);
				g.attack();
			}
			bool threat = false;
			for (const Actor& f : g.foes) threat |= f.st == St::Wind && f.t < .12 && hyp(f.x - p.x, f.z - p.z) < f.reach + .4;
			for (const Shot& s : g.shots) threat |= !s.mine && hyp(s.x - p.x, s.z - p.z) < 1.1;
			for (const Ring& r : g.rings) threat |= std::fabs(hyp(p.x - r.x, p.z - r.z) - r.r) < .6;
			if (threat && q.next() < .35) g.dash();
			// Rydder krukker som står i veien, slik en spiller ville gjort
			if (!near_) for (const Pot& o : g.pots) if (hyp(o.x - p.x, o.z - p.z) < .62) { p.dir = std::atan2(o.x - p.x, o.z - p.z); g.attack(); break; }
			g.step(1 / 30.);
			if (tape) { const size_t k = tape->size(); if (k >= 48000 * 2 * 100) return; tape->resize(k + 3200); g.audio.render(&(*tape)[k], 1600, 2, 48000); }
			if (t % 40 == 0) { const auto a = std::chrono::steady_clock::now(); g.draw(1 / 30.); worst = std::max(worst, static_cast<int>(std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - a).count())); }
		}
		if (g.mode != Mode::End)
		{
			std::printf("  fast: tema %d mål %d åpen %d helt %.1f,%.1f\n", static_cast<int>(g.F.spec.theme), static_cast<int>(g.F.spec.goal), g.open, g.p.x, g.p.z);
			for (const Pot& o : g.pots) if (hyp(o.x - g.p.x, o.z - g.p.z) < 2) std::printf("  krukke %.2f,%.2f\n", o.x, o.z);
			for (const Actor& f : g.foes) std::printf("  %s %.1f,%.1f st %d hp %d\n", f.D->name, f.x, f.z, static_cast<int>(f.st), f.hp);
		}
		int kills = 0;
		for (const auto& k : g.run.kills) kills += k.second;
		std::printf("%s runde %d etasje %d tid %d felt %d sjeler %d: %s %s\n", classDef(cls).id, g.run.loop + 1, g.run.i + 1, static_cast<int>(g.run.time), kills, g.run.souls, g.mode != Mode::End ? "SITTER FAST" : g.won ? "seier" : "død av", g.won ? "" : g.cause.c_str());
	}
	std::printf("tregeste bilde: %d mikrosekunder\n", worst);
}

static int failed = 0;
static void expect(bool ok, const char* what) { std::printf("%s %s\n", ok ? "ok  " : "FEIL", what); failed += !ok; }

static void input(Game& g, const std::string& dir)
{
	auto one = [&](Input in) { g.tick(1 / 60., in); g.tick(1 / 60., Input()); };
	auto key = [&](bool Input::* k) { Input in; in.*k = true; one(in); };
	g.save = Save(); g.showMenu(); one(Input());
	key(&Input::down); key(&Input::accept); ppm(g, dir + "/rekorder.ppm");
	expect(g.mode == Mode::Records, "ned fra start åpner rekordene");
	key(&Input::back); expect(g.mode == Mode::Menu, "tilbake til menyen");
	key(&Input::down); key(&Input::down); key(&Input::accept); expect(g.mode == Mode::News && std::string(releases()[0].version) == GameVersion, "What's New viser denne utgaven"); ppm(g, dir + "/nytt.ppm"); key(&Input::back);
	key(&Input::right); expect(g.save.cls == Cls::Wizard, "velger klasse med pil");
	key(&Input::accept); expect(g.mode == Mode::Play && g.F.spec.hub, "våkner i den trygge etasjen"); for (int i = 0; i < 60; i++) one(Input()); ppm(g, dir + "/hub.ppm");
	auto to = [&](int n) { const Cell& e = g.F.cells[static_cast<size_t>(n)]; g.p.x = e.i; g.p.z = e.j + 1; for (int i = 0; i < 40; i++) one(Input()); };
	auto through = [&] { for (int i = 0; i < 300 && g.F.spec.hub; i++) one(Input()); };
	to(g.F.doors[1].front); key(&Input::use); expect(g.F.spec.hub && !g.unlocked(1), "den andre døren er låst"); ppm(g, dir + "/laast.ppm");
	to(g.F.posts[1]); key(&Input::use); expect(g.p.cls == Cls::Warrior, "bytter helt ved bålet"); ppm(g, dir + "/bytte.ppm");
	to(g.F.posts[0]); key(&Input::use); expect(g.p.cls == Cls::Wizard, "bytter tilbake");
	to(g.F.stone); key(&Input::use); ppm(g, dir + "/stein.ppm"); expect(g.mode == Mode::Records, "leser steinen"); key(&Input::back); expect(g.mode == Mode::Play && g.F.spec.hub, "tilbake til bålet");
	to(g.F.altar); g.save.souls = 30; key(&Input::use); expect(g.mode == Mode::Skills, "åpner alteret"); ppm(g, dir + "/skill0.ppm");
	auto own = [&](const char* id) { return g.save.tree(Cls::Wizard).has(talentIndex(Cls::Wizard, id)); };
	key(&Input::accept); expect(own("heart") && g.save.souls == 30 - talentDefs(Cls::Wizard)[0].cost && g.p.max == 6, "kjøper et talent");
	key(&Input::right); key(&Input::accept); expect(own("focus1") || own("keen") || own("foot"), "kjøper i en annen gren");
	g.save.souls = 1; key(&Input::right); key(&Input::accept); expect(g.save.souls == 1 && !own("lance"), "kjøper ikke uten nok sjeler"); ppm(g, dir + "/skill.ppm");
	key(&Input::back); expect(g.mode == Mode::Play && g.F.spec.hub, "tilbake fra alteret");
	{
		// Ved alteret står kameraet stille, uansett hvor musen er
		to(g.F.altar); Input in; in.hasMouse = in.mouseMoved = true; in.mouseX = in.mouseY = .5; for (int i = 0; i < 60; i++) one(in);
		in.use = true; one(in); in.use = false;
		int X0, Y0, X1, Y1; g.R.project(40, 0, 40, X0, Y0);
		in.mouseX = .02; in.mouseY = .95; for (int i = 0; i < 60; i++) one(in);
		g.R.project(40, 0, 40, X1, Y1); expect(X0 == X1 && Y0 == Y1, "kameraet er låst ved alteret"); key(&Input::back);
		// Steinen står inntil veggen
		const Cell& c = g.F.cells[static_cast<size_t>(g.F.stone)]; bool flush = false;
		for (const Wall& w : g.F.walls) flush |= w.fz && w.i == c.i && w.j == c.j - 1;
		for (const Fixture& f : g.F.fixtures) if (f.cell == g.F.stone) flush &= f.z < -.1 && std::string(f.prop) != "krypt_s2";
		expect(flush, "steinen står inntil veggen");
	}
	{ const Room& m = g.F.rooms[2]; to(at(m.cx + 1, m.cz + 2)); ppm(g, dir + "/oving.ppm"); }
	{ const Room& m = g.F.rooms[1]; to(at(m.cx + 1, m.cz + 1)); ppm(g, dir + "/alter.ppm"); }
	to(g.F.doors[0].front); ppm(g, dir + "/hubdor.ppm"); key(&Input::use); ppm(g, dir + "/spor.ppm"); key(&Input::use); for (int i = 0; i < 12; i++) one(Input()); ppm(g, dir + "/inn.ppm"); through(); expect(g.mode == Mode::Play && g.run.door == 0 && g.run.plan.size() == 4, "går inn den første døren");
	const double x = g.p.x, z = g.p.z;
	for (int i = 0; i < 20; i++) { Input in; in.moveX = 1; g.tick(1 / 60., in); }
	expect(g.p.x > x + .3 && g.p.z < z - .3, "går mot høyre på skjermen");
	{ Input in; in.mouseMoved = in.attackByMouse = true; in.mouseX = .9; in.mouseY = .5; g.tick(1 / 60., in); }
	expect(std::fabs(wrapAngle(g.p.dir - Tau * 3 / 8)) < .5 || std::fabs(wrapAngle(g.p.dir - Tau * 3 / 8)) < .8, "sikter mot musepekeren");
	key(&Input::dash); expect(g.p.dash > 0, "ruller");
	key(&Input::pause); expect(g.mode == Mode::Pause, "pause");
	key(&Input::down); key(&Input::accept); expect(g.mode == Mode::Settings, "innstillinger fra pause"); ppm(g, dir + "/innstillinger.ppm");
	key(&Input::left); expect(std::fabs(g.save.volume - .7) < .001, "volum ned med pil");
	{ Input in; in.hasMouse = in.mouseMoved = in.click = in.attackByMouse = true; in.mouseX = (g.U.W / 14 + 130 + 80.) / g.U.W; in.mouseY = (g.U.H / 2 - 70.) / g.U.H; g.tick(1 / 60., in); expect(std::fabs(g.save.volume - .5) < .03, "drar volumet med musen"); }
	key(&Input::back); expect(g.mode == Mode::Pause, "tilbake til pause");
	key(&Input::pause); expect(g.mode == Mode::Play, "fortsetter");
	g.p.hp = 0; g.over = .05; g.cause = "Skeleton";
	for (int i = 0; i < 60; i++) g.tick(1 / 60., Input());
	expect(g.mode == Mode::End && g.save.hasGhost, "død lagrer skjelettet");
	g.save.music = .4; Save s; s.read(g.save.write());
	expect(s.hasGhost && s.stats.runs == 1 && s.stats.deaths["Skeleton"] == 1 && s.cls == g.save.cls && s.stats.log.size() == 1 && s.stats.count["steps"] > 0 && s.stats.count == g.save.stats.count && s.write() == g.save.write() && s.souls == g.save.souls && std::fabs(s.volume - g.save.volume) < .006 && std::fabs(s.music - .4) < .001, "lagring tur og retur");
	key(&Input::accept); expect(g.mode == Mode::Play, "prøv igjen");
	expect(std::any_of(g.foes.begin(), g.foes.end(), [](const Actor& f) { return f.type == Foe::Minne; }), "møter sitt eget skjelett");
	g.startRun(0); for (int i = 0; i < 200; i++) one(Input()); ppm(g, dir + "/steg.ppm");
	g.run.i = 3; g.loadFloor(g.run.plan[3], false); for (int i = 0; i < 30; i++) one(Input()); ppm(g, dir + "/vokter.ppm");
	for (int i = 0; i < 1200 && g.mode == Mode::Play; i++)
	{
		g.p.hp = g.p.max;
		for (Actor& f : g.foes) if (f.type == Foe::Vokter && f.hp > 1) { f.hp = 1; g.p.x = f.x; g.p.z = f.z + 1; }
		Input in; in.click = i % 30 == 0; one(in);
	}
	for (int i = 0; i < 90; i++) one(Input());
	 ppm(g, dir + "/klart.ppm");
	expect(g.mode == Mode::End && g.unlocked(1) && !g.unlocked(2), "sjefen åpner neste dør");
	Save won; won.read(g.save.write()); expect(won.done("steps") && !won.done("bell"), "åpne dører lagres");
	key(&Input::accept); expect(g.mode == Mode::Play && g.F.spec.hub, "tilbake til den trygge etasjen"); for (int i = 0; i < 48; i++) one(Input()); ppm(g, dir + "/laaser.ppm"); for (int i = 0; i < 60; i++) one(Input()); ppm(g, dir + "/ulaast.ppm");
	key(&Input::pause); key(&Input::up); key(&Input::accept); expect(g.mode == Mode::Menu, "til start");
	{ Input in; in.mouseMoved = in.click = true; in.mouseX = .1; in.mouseY = .5; g.tick(1 / 60., in); }
	expect(g.mode == Mode::Play, "klikk på start");
	for (const std::array<int, 2>& q : {std::array<int, 2>{800, 600}, {1280, 720}, {1366, 768}, {2560, 1440}, {3440, 1440}, {3840, 2160}, {200, 100}}) { g.resize(q[0], q[1]); g.showMenu(); g.tick(1 / 60., Input()); std::printf("     %dx%d: spill %dx%d x%d, tekst %dx%d x%d\n", q[0], q[1], g.R.VW, g.R.VH, g.scale(), g.U.W, g.U.H, g.uiScale()); if (q[0] == 1280) ppm(g, dir + "/liten.ppm"); }
	{
		// Krukker knuses av slag og piler, og gir aldri framgang i målet
		for (const double away : {.5, 1.1}) for (const Cls c : {Cls::Warrior, Cls::Hunter, Cls::Wizard})
		{
			g.begin(labRun(c, Theme::Krypt, Goal::Sjeler, -1, 12)); g.foes.clear(); g.pots.clear(); g.souls.clear(); g.p.inv = 1e9; g.p.dir = 0;
			g.pots.push_back({g.p.x, g.p.z + away, 0}); const int got = g.got;
			Input in; in.hasMouse = in.mouseMoved = true; int X, Y; g.R.project(g.pots[0].x, 0, g.pots[0].z, X, Y); in.mouseX = X / double(g.R.VW); in.mouseY = Y / double(g.R.VH); in.attack = true;
			for (int i = 0; i < 90; i++) g.tick(1 / 60., in);
			expect(g.pots.empty() && g.got == got, "krukken knuses");
		}
		int n = 0, bad = 0;
		for (u32 seed = 1; seed <= 300; seed++) { Floor f = buildFloor(planRun(seed, 0)[seed % 4]); for (const Pot& q : f.pots) { n++; const Cell* c = f.cell(at(rnd(q.x), rnd(q.z))); bad += !c || !c->isFree() || (c->keep && c->cage < 0); } }
		int chests = 0; for (u32 seed = 1; seed <= 60; seed++) { FloorSpec e; e.theme = Theme::Druknet; e.seed = seed; for (const Pot& q : buildFloor(e).pots) chests += q.kind > 2; }
		expect(chests > 30, "The Drowned Hall har kister som kan knuses");
		expect(n > 1500 && !bad, "krukker står på gulvet og ikke i veien");
	}
	{
		// En lagring fra v4 skal leses uten tap
		Save old; old.read("class=2\nvolume=60\neffects=90\nambience=40\nsouls=87\nskill=1 heart\nskill=1 edge\ncleared=1 steps\nghostdoor=1\nghost=2 1\nruns=9\nwins=2\nbest=5\ntime=1234\nkill=77 skjelett\nslain=3 Skeleton\nplayed=9 hunter\ncount=55 arrows\nlog=hunter door 0 seed 1\n");
		Save again; again.read(old.write());
		for (const Save* q : {&old, &again}) expect(q->cls == Cls::Hunter && q->souls == 87 + 8 + 8 && q->tree(Cls::Hunter).spent() == 0 && q->done("steps") && !q->done("bell") && q->hasGhost && q->stats.runs == 9 && q->stats.wins == 2 && q->stats.kills.at("skjelett") == 77 && q->stats.count.at("arrows") == 55 && q->stats.log.size() == 1, "v4-lagring leses uten tap");
		again.pending = 4; { Save q; q.read(again.write()); expect(q.souls == 107 && q.pending == 0, "sjeler fra en avbrutt runde telles én gang"); } again.pending = 0;
		expect(again.write().find("version=6") == 0, "lagringen har versjonsnummer");
	}
	{
		// Ingen røde streker på gulvet når en fiende er på vei til å slå
		g.begin(labRun(Cls::Warrior, Theme::Krypt, Goal::Sjeler, -1, 12)); g.foes.clear();
		int red = 0, wound = 0;
		for (const Foe k : {Foe::Skjelett, Foe::Bueskytter, Foe::Gast, Foe::Vakt, Foe::Kaller})
		{
			g.foes.clear(); g.p.inv = 1e9; g.spawn(k, g.p.x + 1.2, g.p.z + .4, false);
			for (int i = 0; i < 240; i++) { g.tick(1 / 60., Input()); if (g.foes[0].st != St::Wind) continue; wound++; for (const u32 c : g.R.FB) red += c == g.R.Red; }
		}
		expect(wound > 60 && red == 0, "angrep vises med kroppen, ikke med streker");
	}
	{
		// Kameraet skal flytte seg like langt hvert bilde når helten går på skrå, målt i skjermpiksler
		g.save.cls = Cls::Warrior; g.resize(1920, 1080); g.begin(labRun(Cls::Warrior, Theme::Krypt, Goal::Sjeler, -1, 12)); g.foes.clear();
		const Room& m = g.F.rooms[0]; g.p.x = m.cx - 2; g.p.z = m.cz;
		double last[2] = {}, lo = 1e9, hi = 0;
		for (int i = 0; i < 150; i++)
		{
			Input in; in.moveX = .7; in.moveY = -.7;
			g.tick(1 / 120., in);
			int X, Y; g.R.project(m.cx, 0, m.cz, X, Y);
			const double sx = std::round((X - g.R.subX) * g.scale()), sy = std::round((Y - g.R.subY) * g.scale()), d = hyp(sx - last[0], sy - last[1]);
			if (i > 110) { lo = std::min(lo, d); hi = std::max(hi, d); }
			last[0] = sx; last[1] = sy;
		}
		std::printf("     kamera på skrå: %.1f til %.1f skjermpiksler per bilde\n", lo, hi);
		expect(hi > 0 && hi - lo <= 1.6, "kameraet hakker ikke på skrå");
	}
}

// ---------------------------------------------------------------- lyd
using Sound = std::vector<float>;
static Sound play(Audio& a, double sec) { Sound o(static_cast<size_t>(sec * 48000) * 2); for (size_t i = 0; i < o.size(); i += 1024) a.render(&o[i], static_cast<int>(std::min<size_t>(1024, o.size() - i) / 2), 2, 48000); return o; }
static double rms(const Sound& a, int ch = -1, size_t from = 0) { double s = 0, n = 0; for (size_t i = from; i < a.size(); i++) if (ch < 0 || static_cast<int>(i % 2) == ch) { s += a[i] * a[i]; n++; } return std::sqrt(s / std::max(1., n)); }
static double top(const Sound& a) { double m = 0; for (const float v : a) m = std::max(m, static_cast<double>(std::fabs(v))); return m; }
static double jump(const Sound& a) { double m = 0; for (size_t i = 2; i < a.size(); i++) m = std::max(m, static_cast<double>(std::fabs(a[i] - a[i - 2]))); return m; }
/** En lydfil med ett klipp, så blandingen kan måles mot noe kjent. */
static std::vector<u8> bank(const char* name, int ch, int frames, double hz, double amp)
{
	std::vector<u8> o = {'T', 'W', 'S', '1', 1, 0, static_cast<u8>(std::strlen(name))};
	o.insert(o.end(), name, name + std::strlen(name)); o.push_back(static_cast<u8>(ch));
	for (int i = 0; i < 4; i++) o.push_back(static_cast<u8>(frames >> (8 * i)));
	for (int i = 0; i < frames * ch; i++) { const int v = rnd(std::sin(Tau * hz * (i / ch) / Audio::Rate) * amp * 32767); o.push_back(static_cast<u8>(v)); o.push_back(static_cast<u8>(v >> 8)); }
	return o;
}
/** Som bank(), men pakket slik tools/sound/build.py gjør det. Gjettingen er «som forrige prøve», så bommene blir små. */
static std::vector<u8> packed(const std::vector<int>& x, unsigned k)
{
	std::vector<u8> o = {'T', 'W', 'S', '2', 1, 0, 3, 'h', 'i', 't', 1}, z;
	auto u4 = [](std::vector<u8>& to, u32 v) { for (int i = 0; i < 4; i++) to.push_back(static_cast<u8>(v >> (8 * i))); };
	const size_t n = x.size(), full = (n + 4095) / 4096 * 4096;
	for (size_t b = 0; b < full / 4096; b++) { z.push_back(static_cast<u8>(k)); u4(z, 1 << 14); for (int i = 1; i < 16; i++) u4(z, 0); }
	int prev = 0, fill = 0;
	auto bit = [&](unsigned v) { if (!(fill++ % 8)) z.push_back(0); z.back() = static_cast<u8>(z.back() | v << (7 - (fill - 1) % 8)); };
	for (size_t i = 0; i < full; i++)
	{
		const int v = i < n ? x[i] : 0, e = v - prev; const unsigned u = static_cast<unsigned>(e < 0 ? -2 * e - 1 : 2 * e); prev = v;
		for (unsigned q = u >> k; q > 0; q--) bit(0);
		bit(1); for (unsigned q = k; q-- > 0;) bit(u >> q & 1);
	}
	u4(o, static_cast<u32>(n)); u4(o, static_cast<u32>(z.size())); o.insert(o.end(), z.begin(), z.end());
	return o;
}
/** Andelen av lyden som ikke er tonen selv: det som er lagt til av forvrengning. */
static double dirt(const Sound& a, double hz)
{
	double s = 0, c = 0, e = 0; const size_t from = a.size() / 2, n = (a.size() - from) / 2;
	for (size_t i = 0; i < n; i++) { const double t = Tau * hz * static_cast<double>(i) / 48000, v = a[from + i * 2]; s += v * std::sin(t); c += v * std::cos(t); e += v * v; }
	return std::sqrt(std::max(0., 1 - (s * s + c * c) * 2 / static_cast<double>(n) / std::max(e, 1e-12)));
}
static void wav(const Sound& a, const std::string& p)
{
	std::ofstream o(p, std::ios::binary); const u32 n = static_cast<u32>(a.size() * 2), h[] = {n + 36, 16, 48000, 192000, n}; const u16 f[] = {1, 2, 4, 16};
	auto put = [&](const void* q, size_t k) { o.write(static_cast<const char*>(q), static_cast<std::streamsize>(k)); };
	put("RIFF", 4); put(&h[0], 4); put("WAVEfmt ", 8); put(&h[1], 4); put(&f[0], 4); put(&h[2], 8); put(&f[2], 4); put("data", 4); put(&h[4], 4);
	for (const float v : a) { const std::int16_t q = static_cast<std::int16_t>(rnd(v * 32767)); put(&q, 2); }
}
/** The Choirmaster: angrepene i spillet og tonene i musikken må treffe hverandre. */
static void choir(const std::vector<u8>& file)
{
	expect(Choir::next(Choir::Gold, 0) == 3 * Choir::Beat && Choir::next(Choir::Red, 0) == 0 && std::fabs(Choir::next(Choir::Red, 41 * Choir::Beat) - 7 * Choir::Beat) < 1e-9 && std::fabs(Choir::next(Choir::Master, 100 * Choir::Beat) - 9 * Choir::Beat) < 1e-9, "neste slag er riktig, også over i neste runde");
	Audio a; a.load(file.data(), file.size()); a.setVolume(1, 1, 1, 0); a.setMusic(Audio::Chapel);
	// Spillet begynner et annet sted enn musikken, stopper litt opp av og til, og sender tiden 60 ganger i sekundet
	double t = 100; int lag = 0; auto fight = [&](double sec) { Sound s; for (int i = 0; i < static_cast<int>(sec * 60); i++) { if (i % 700 == 699) lag = 20; if (lag > 0) lag--; else t += 1. / 60; a.setPlace(t); const Sound q = play(a, 1. / 60); s.insert(s.end(), q.begin(), q.end()); } return s; };
	std::array<double, Choir::Voices> on{}, loud{}; double off = -99;
	for (int v = 0; v < Choir::Voices; v++)
	{
		a.setVoices(1u << v); fight(6); lag = 0; const double from = t; const Sound s = fight(11.4); loud[static_cast<size_t>(v)] = rms(s);
		auto rise = [&](double at) { auto e = [&](double x, double y) { double q = 1e-9; for (size_t i = static_cast<size_t>(x * 48000) * 2; i < static_cast<size_t>(y * 48000) * 2; i++) q += static_cast<double>(s[i]) * s[i]; return q / (y - x); }; return 10 * std::log10(e(at, at + .1) / e(at - .12, at - .01)); };
		double hit = 0, miss = 0; int n = 0, m = 0;
		for (double b = std::ceil((from + .2) / Choir::Beat * 2) / 2; b * Choir::Beat < from + 11.2; b += .5) { const double r = rise(b * Choir::Beat - from), w = Choir::next(v, b * Choir::Beat - 1e-6); if (w < .001) { hit += r; n++; } else { miss += r; m++; } }
		on[static_cast<size_t>(v)] = hit / n - miss / m; off = std::max(off, miss / m);
	}
	std::printf("     The Choirmaster: tonen stiger %.1f, %.1f, %.1f, %.1f og %.1f dB mer på slagene enn ellers\n", on[0], on[1], on[2], on[3], on[4]);
	expect(*std::min_element(on.begin(), on.end()) > 2, "hver stemme slår til akkurat når angrepet kommer, også når spillet har stått stille litt");
	a.setVoices(15); fight(4); const double full = rms(fight(28.8)); a.setVoices(1u << Choir::Master); fight(4); const double few = rms(fight(28.8)); a.setVoices(1u << Choir::Alone); fight(4); const double alone = rms(fight(28.8));
	std::printf("     koret %.1f dB, bare ham %.1f dB, alene %.1f dB\n", 20 * std::log10(full), 20 * std::log10(few), 20 * std::log10(alone));
	expect(few < full * .85 && alone > few && full < .2, "musikken blir tynnere når sangerne faller, og vokser når han synger alene");
	double step = 0; for (int i = 0; i < 6; i++) { t += 3.7; step = std::max(step, jump(fight(2))); }
	std::printf("     største hopp når musikken flytter seg: %.3f\n", step); expect(step < .12, "musikken flytter seg uten å smelle");
}
static void audio(const std::vector<u8>& file)
{
	{
		Audio a; const std::vector<u8> b = bank("music_hub", 2, 32000, 500, .3);
		expect(a.load(b.data(), b.size()), "leser en lydfil"); a.setVolume(1, 1, 1, 1); a.setMusic(Audio::Hearth);
		play(a, 6); const Sound s = play(a, 2); const double d = dirt(s, 500);
		std::printf("     forvrengning %.3f %%, topp %.2f\n", d * 100, top(s));
		expect(d < .003 && top(s) > .4, "en ren tone kommer ut like ren, også over skjøten i ringen");
		a.setVolume(1, 0, 1, 1); play(a, 1); expect(top(play(a, .5)) < .001, "musikk på null er helt stille");
		const std::vector<u8> cut(b.begin(), b.end() - 9); expect(!a.load(cut.data(), cut.size()) && !a.load(nullptr, 0), "avviser en ødelagt fil"); play(a, .1);
	}
	{
		Audio a; const std::vector<u8> b = bank("hit", 1, 8000, 300, .1); a.load(b.data(), b.size()); a.setVolume(1, 1, 1, 1);
		a.play(Sfx::Hit, {1, .7}); const Sound s = play(a, .3); expect(rms(s, 1) > rms(s, 0) * 1.4, "det som skjer til høyre, høres til høyre"); play(a, 9);
		a.play(Sfx::Hit); const double one = rms(play(a, .4));
		double many = 0; for (int i = 0; i < 12; i++) { a.play(Sfx::Hit); const Sound q = play(a, .4); if (i > 8) many = std::max(many, rms(q)); }
		std::printf("     samme lyd om igjen: %.1f dB\n", 20 * std::log10(many / one)); expect(many < one * .75, "en lyd som gjentas, trekker seg tilbake");
		play(a, 12); a.play(Sfx::Hit); expect(rms(play(a, .4)) > one * .8, "og kommer tilbake etter en pause");
	}
	{
		Audio a; const std::vector<u8> b = bank("door", 1, 32000, 220, .1); a.load(b.data(), b.size()); a.setVolume(1, 1, 1, 1);
		a.setDoor({1, .8}); play(a, 3); const Sound by = play(a, 1); a.setDoor({.3, .8}); play(a, 4); const double away = rms(play(a, 1)); a.setDoor({0, 0}); play(a, 8);
		expect(rms(by, 1) > rms(by, 0) * 1.4 && away < rms(by) * .4 && top(play(a, 1)) < .001, "døren høres fra riktig side, svakere på avstand, og er stille når den er lukket");
	}
	{
		// Pakket lyd skal gi nøyaktig samme lyd som upakket, også over grensen mellom to blokker og ved de ytterste verdiene
		const int n = 9000; std::vector<int> x; for (int i = 0; i < n; i++) x.push_back(rnd(std::sin(Tau * 300 * i / Audio::Rate) * 32767));
		std::vector<u8> plain = bank("hit", 1, n, 300, 1), tight = packed(x, 9);
		Audio p, q; expect(p.load(plain.data(), plain.size()) && q.load(tight.data(), tight.size()), "leser pakket lyd");
		for (Audio* w : {&p, &q}) { w->setVolume(1, 1, 1, 1); w->play(Sfx::Hit); }
		expect(play(p, .3) == play(q, .3), "pakket lyd er helt lik upakket");
		std::printf("     %zu byte pakkes til %zu\n", plain.size(), tight.size());
		Rng r(4); size_t taken = 0; for (int i = 0; i < 400; i++) { std::vector<u8> bad = tight; if (i % 2) bad.resize(static_cast<size_t>(r.next() * static_cast<double>(bad.size()))); else for (int j = 0; j < 6; j++) bad[static_cast<size_t>(r.next() * static_cast<double>(bad.size()))] ^= static_cast<u8>(r.range(1, 255)); Audio w; taken += w.load(bad.data(), bad.size()); }
		expect(taken < 200, "en ødelagt pakke krasjer ikke, og en avkuttet blir avvist");
	}
	Audio a; expect(a.load(file.data(), file.size()), "leser sound.bin"); a.setVolume(1, 1, 1, 1);
	bool all = true; for (const char* n : SfxNames) if (!a.variants(n)) { std::printf("     mangler %s\n", n); all = false; }
	for (const char* n : {"music_hub", "music_floor", "music_tension", "music_boss", "music_stair1", "music_stair2", "music_stair3", "music_stair4", "music_cells", "music_spree", "music_queen", "music_queen2", "music_choir", "music_choir1", "music_choir2", "music_choir3", "music_choir4", "music_choir5", "ambience", "door", "far", "far_cells", "drip"}) all &= a.variants(n) > 0;
	expect(all && a.variants("music_phrase") >= 8, "alle lydene og låtene finnes");
	const double still = rms(play(a, 4)); a.setDoor({1, 0}); play(a, 3); const Sound glow = play(a, 8); a.setDoor({0, 0}); play(a, 6);
	std::printf("     åpen dør rett ved siden av: %.1f dB, bare vinden: %.1f dB\n", 20 * std::log10(rms(glow)), 20 * std::log10(still));
	expect(rms(glow) > still * 1.2 && rms(glow) < .025, "en åpen dør høres, men bare svakt");
	double loudest = 0, quiet = 9;
	for (size_t i = 0; i < SfxCount; i++) { play(a, 6); a.play(static_cast<Sfx>(i)); const double t = top(play(a, 1)); loudest = std::max(loudest, t); quiet = std::min(quiet, t); }
	std::printf("     topp per effekt: %.2f til %.2f\n", quiet, loudest); expect(quiet > .01 && loudest < .8, "ingen effekt er borte eller for høy");
	a.setMusic(Audio::Boss); play(a, 6); double most = 0, bang = 0;
	for (int i = 0; i < 40; i++) { for (size_t k = 0; k < SfxCount; k++) a.play(static_cast<Sfx>(k)); const Sound s = play(a, .1); most = std::max(most, top(s)); bang = std::max(bang, rms(s)); }
	std::printf("     alt på en gang: topp %.2f, styrke %.2f\n", most, bang); expect(most <= .9 && bang < .3, "alt på en gang klipper ikke og blir ikke voldsomt");
	play(a, 8); double step = 0; for (const int t : {0, 1, 2, 1, 4, 1, 4, 2, 3, 2, 3, 5, 1, 6, 4, 0, -1}) { a.setMusic(t); a.setSpree(t % 2); a.setWater(1); a.setVoices(15); a.setTension(t == 1 || t >= 3); a.setClimb(t == 3); step = std::max(step, jump(play(a, 5))); }
	play(a, 6); std::printf("     største hopp ved bytte av musikk: %.3f\n", step); expect(step < .12, "musikken går mykt over i hverandre");
	a.setMusic(Audio::Floors); a.setTension(0); play(a, 12); const double calmFloor = rms(play(a, 60)); a.setMusic(Audio::Cells); play(a, 12); const double cells = rms(play(a, 60)); a.setTension(1); play(a, 12); const double fight = rms(play(a, 60));
	std::printf("     The Endless Cells: %.1f dB mot etasjene, %.1f dB mer i kamp\n", 20 * std::log10(cells / calmFloor), 20 * std::log10(fight / cells));
	expect(cells > calmFloor * .6 && cells < calmFloor * 1.6 && fight > cells * 1.1, "fengselet er like rolig som de andre etasjene, og musikken følger kampen");
	a.setTension(1); a.setSpree(0); a.setClimb(1); double least = 9, wildest = 0;
	for (const int t : {Audio::Floors, Audio::Cells, Audio::Stair}) { a.setMusic(t); a.setSpree(0); play(a, 12); const double plain = rms(play(a, 32)); a.setSpree(1); play(a, 8); const double v = rms(play(a, 32)); least = std::min(least, v / plain); wildest = std::max(wildest, v); }
	a.setSpree(0); a.setClimb(0); a.setTension(0);
	std::array<double, 3> deep{}; a.setMusic(Audio::Drowned); for (size_t i = 0; i < 3; i++) { a.setWater(static_cast<double>(i) / 2); play(a, 12); deep[i] = rms(play(a, 52)); }
	std::printf("     Killing Spree: minst %.1f dB mer, høyest %.1f dB. The Drowned Queen: %.1f, %.1f og %.1f dB\n", 20 * std::log10(least), 20 * std::log10(wildest), 20 * std::log10(deep[0]), 20 * std::log10(deep[1]), 20 * std::log10(deep[2]));
	expect(least > 1.1 && wildest < .2, "en rekke gjør musikken villere i alle slags etasjer");
	expect(deep[1] > deep[0] * 1.03 && deep[2] > deep[1] * 1.05 && deep[2] < .2, "musikken til The Drowned Queen blir tyngre når vannet stiger");
	choir(file);
	double before = 0, floor = 0; bool grows = true; a.setMusic(Audio::Boss); play(a, 12); const double boss = rms(play(a, 60)); a.setMusic(Audio::Stair); a.setTension(1);
	for (int i = 0; i < 4; i++) { a.setClimb(i / 3.); play(a, 12); const double v = rms(play(a, 64)); if (!i) floor = v; grows &= v > before; before = v; }
	a.setTension(0); play(a, 12); const double calm = rms(play(a, 64));
	std::printf("     trappen: %.1f dB fra bunn til topp, toppen er %.1f dB mot sjefen, uten fiender %.1f dB\n", 20 * std::log10(before / floor), 20 * std::log10(before / boss), 20 * std::log10(calm / before));
	expect(grows && before > floor * 1.3 && before < boss * 1.3 && calm < before * .9, "musikken i trappen vokser når man klatrer, og puster når det er stille");
	a.setClimb(0); a.setMusic(Audio::Hearth); const auto t0 = std::chrono::steady_clock::now(); play(a, 10); const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
	std::printf("     ti sekunder lyd tar %.0f ms\n", ms); expect(ms < 1000, "lyden er lett å regne ut");
}

int main(int c, char** v)
{
	const std::string mode = c > 1 ? v[1] : "input", arg = c > 2 ? v[2] : ".";
	std::setvbuf(stdout, nullptr, _IOLBF, 1 << 12);
	if (mode == "gen") return gen();
	Game g;
	const std::vector<u8> d = bytes("unreal/Content/Tower/tower.bin");
	const std::vector<u8> snd = bytes("unreal/Content/Tower/sound.bin");
	if (mode == "audio") { audio(snd); return failed; }
	if (!g.init(d.data(), d.size(), 3)) { std::puts("Fikk ikke lest tower.bin"); return 1; }
	if (!g.audio.load(snd.data(), snd.size())) { std::puts("Fikk ikke lest sound.bin"); return 1; }
	if (mode == "listen" && c > 4) { Sound s; tape = &s; g.save.volume = 1; g.save.music = .85; g.audio.setVolume(1, .85, 1, 1); bot(g, arg == "wizard" ? Cls::Wizard : arg == "hunter" ? Cls::Hunter : Cls::Warrior, std::atoi(v[3])); wav(s, v[4]); }
	else if (mode == "shot") shots(g, arg);
	else if (mode == "film") film(g, arg);
	else if (mode == "bot") bot(g, arg == "wizard" ? Cls::Wizard : arg == "hunter" ? Cls::Hunter : Cls::Warrior, c > 3 ? std::atoi(v[3]) : -1);
	else input(g, arg);
	return failed;
}
