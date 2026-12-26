// Vokter forbedringer som ikke skal gå tapt igjen: lys som tennes uten hakk, treff der fienden fortsatt synes, og nærkamp som lønner seg.
// Bygges med -fno-access-control. Kjøres fra roten av repoet, uten argumenter.
#include "TowerCore.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <set>
#include <string>
using namespace tower;

static int failed = 0;
static void expect(bool ok, const char* what) { std::printf("%s %s\n", ok ? "ok   " : "FEIL ", what); failed += !ok; }
static double now() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

static void room(Game& g, Theme t, Goal goal, u32 seed, Cls c = Cls::Warrior)
{
	Run r; FloorSpec s;
	s.theme = t; s.goal = goal; s.seed = seed; s.depth = 1;
	r.cls = c; r.lab = true; r.plan = {s};
	g.begin(r); g.foes.clear(); g.p.inv = 1e9;
}

/** Et nytt lys skal gi nøyaktig samme bilde som å tegne hele etasjen på nytt, men mye raskere. */
static void lights(Game& g)
{
	Renderer& R = g.R;
	double fast = 0, slow = 0; int wrong = 0;
	for (int t = 0; t < 4; t++)
		for (u32 seed = 1; seed <= 3; seed++)
		{
			room(g, static_cast<Theme>(t), Goal::Lys, seed);
			std::vector<Light> add;
			for (const Candle& c : g.candles) add.push_back({c.x, c.h + 1.9, c.z, 1.05, 5.6, false});
			const Doorway& d = g.F.doors[0];
			add.push_back({d.x(), 1.2, d.z(), 1, 5, true});
			for (const Light& l : add)
			{
				double a = now(); R.addLight(l); fast += now() - a;
				const int X = rnd((l.x - l.z) * 24), Y = rnd((l.x + l.z) * 12);
				a = now(); R.bake(X - l.r * 34 - 24, Y - l.r * 17 - 100, X + l.r * 34 + 24, Y + l.r * 17 + 90); slow += now() - a;
			}
			for (const Light& l : add) R.addLight(l);
			const std::vector<u32> color = R.WC; const std::vector<float> depth = R.WZ; const std::vector<u8> glow = R.WL;
			R.bake(-1e9, -1e9, 1e9, 1e9);
			wrong += color != R.WC || depth != R.WZ || glow != R.WL;
		}
	std::printf("      nytt lys: %.0f %% av tiden det tar å tegne området på nytt\n", fast / slow * 100);
	expect(!wrong, "et nytt lys gir samme bilde som å tegne etasjen på nytt");
	expect(fast < slow * .7, "et nytt lys tegner ikke området på nytt");
}

/** Et treff skal lyse opp fienden uten å gjøre den til en hvit flekk, og kaste hodet bort fra slaget. */
static void hits(Game& g)
{
	const Foe kinds[] = {Foe::Skjelett, Foe::Bueskytter, Foe::Druknet, Foe::Gast, Foe::Kaller, Foe::Vakt, Foe::Vokter};
	int flat = 0, still = 0, stuck = 0;
	for (const Foe k : kinds)
		for (const int side : {-1, 1})
		{
			room(g, Theme::Krypt, Goal::Sjeler, 12); g.pots.clear(); g.motes.clear();
			const Room& m = g.F.rooms[0]; g.p.x = m.cx - 4; g.p.z = m.cz - 4;
			g.spawn(k, m.cx, m.cz);
			Actor& f = g.foes[0]; f.hp = f.max = 99; f.st = St::Rest; f.t = 99; f.dir = 0; f.elite = false;
			// Bare fienden, alene i bildet
			struct Shape { size_t colors; double head; };
			auto shape = [&]
			{
				g.bits.clear(); g.shake = 0; g.lookX = f.x; g.lookZ = f.z; g.lookY = 0;
				const double y = f.y; f.y = -99; g.R.begin(f.x, 0, f.z); const std::vector<u32> empty = g.R.FB;
				f.y = y; g.R.actor(*f.sheet, g.foeFrame(f), f.x, 0, f.z, g.foeStyle(f));
				std::set<u32> c; double sum = 0; int n = 0, top = 1 << 30;
				for (int p = 0; p < g.R.VW * g.R.VH; p++)
				{
					if (g.R.FB[static_cast<size_t>(p)] == empty[static_cast<size_t>(p)]) continue;
					c.insert(g.R.FB[static_cast<size_t>(p)]); top = std::min(top, p / g.R.VW);
					if (p / g.R.VW < top + 10) { sum += p % g.R.VW; n++; }
				}
				return Shape{c.size(), sum / std::max(n, 1)};
			};
			const Shape before = shape();
			g.hitFoe(f, g.p, 1, side, -side, 0);
			const Shape struck = shape();
			flat += struck.colors < 8;
			still += (struck.head - before.head) * side < 3;
			for (int i = 0; i < 40; i++) g.step(1 / 60.);
			stuck += std::fabs(shape().head - before.head) > 3;
		}
	expect(!flat, "fienden beholder fargene sine når den blir truffet");
	expect(!still, "hodet kastes bort fra slaget");
	expect(!stuck, "fienden retter seg opp igjen");
}

/** Nærkamp skal lønne seg: slaget fra sverdet avbryter vanlige fiender som gjør seg klare, men ikke de tunge. Pilen avbryter ingen. */
static void melee(Game& g)
{
	auto broken = [&](Cls c, Foe k, bool elite)
	{
		room(g, Theme::Krypt, Goal::Sjeler, 12); g.pots.clear();
		const Room& m = g.F.rooms[0];
		g.setHero(c); g.p.x = m.cx; g.p.z = m.cz; g.p.dir = 0;
		g.spawn(k, m.cx, m.cz + 1.2);
		Actor& f = g.foes[0]; f.hp = f.max = 99; f.elite = elite; f.dir = Tau / 2; f.st = St::Wind; f.move = f.ai; f.wl = f.t = 9;
		g.p.combo = 0; g.p.heavy = false; g.release(g.p);
		for (int i = 0; i < 20 && f.st == St::Wind; i++) g.step(1 / 60.);
		return f.st == St::Rest;
	};
	for (const Foe k : {Foe::Skjelett, Foe::Druknet, Foe::Bueskytter, Foe::Gast, Foe::Kaller, Foe::Gjenferd}) expect(broken(Cls::Warrior, k, false), (std::string("sverdet avbryter ") + foeDef(k).name).c_str());
	for (const Foe k : {Foe::Vakt, Foe::Vokter, Foe::Klokkeren, Foe::Minne}) expect(!broken(Cls::Warrior, k, false), (std::string("sverdet avbryter ikke ") + foeDef(k).name).c_str());
	expect(!broken(Cls::Warrior, Foe::Skjelett, true), "sverdet avbryter ikke en mester");
	expect(!broken(Cls::Hunter, Foe::Skjelett, false), "pilen avbryter ingen");
}

/** Bevegelsen helten viser nå, og bildet i den. */
static std::pair<std::string, int> shown(const Game& g)
{
	const Sheet& s = g.assets.sheets.at(classDef(g.p.cls).id);
	const int f = g.heroFrame(g.p);
	for (const auto& a : s.a) if (f >= a.second.first && f < a.second.first + a.second.len * a.second.dirs) return {a.first, (f - a.second.first) % a.second.len};
	return {"", 0};
}

/** I The Hearth er våpenet vekk. Det trekkes i øvingsrommet og settes bort igjen etterpå. */
static void holstered(Game& g)
{
	int away = 0, walks = 0, draws = 0, ready = 0, back = 0;
	for (int c = 0; c < 3; c++)
	{
		g.save.cls = static_cast<Cls>(c); g.enterHub();
		const Room &hall = g.F.rooms[0], &yard = g.F.rooms[2];
		auto stay = [&](const Room& m, int n) { g.p.x = m.cx + 1; g.p.z = m.cz + 2; std::set<std::string> seen; for (int i = 0; i < n; i++) { g.step(1 / 60.); g.draw(1 / 60.); seen.insert(shown(g).first); } return seen; };
		stay(hall, 30); away += shown(g).first == "rest";
		g.p.mv = 1; walks += shown(g).first == "stroll";
		g.p.mv = 0; draws += stay(yard, 60).count("draw") > 0; ready += shown(g).first == "idle";
		back += stay(hall, 60).count("draw") > 0 && shown(g).first == "rest";
	}
	expect(away == 3 && walks == 3, "alle heltene står og går med våpenet vekk i The Hearth");
	expect(draws == 3 && ready == 3, "våpenet trekkes i øvingsrommet");
	expect(back == 3, "våpenet settes bort igjen");
	room(g, Theme::Krypt, Goal::Sjeler, 12); g.step(1 / 60.);
	expect(shown(g).first == "idle", "våpenet er klart inne i tårnet");
}

/** Når Hunter skyter flere piler på rad, skal man se at han henter en ny pil og trekker helt til kinnet. */
static void volley(Game& g)
{
	room(g, Theme::Krypt, Goal::Sjeler, 12); g.pots.clear(); g.setHero(Cls::Hunter); g.p.inv = 1e9;
	Input hold; hold.attack = true;
	std::set<int> seen; int shots = 0; size_t was = 0;
	for (int i = 0; i < 240; i++)
	{
		g.tick(1 / 60., hold);
		if (g.shots.size() > was) shots++;
		was = g.shots.size();
		if (i > 60 && g.p.hit > 0) seen.insert(shown(g).second);
	}
	for (const int k : {1, 2, 3, 4, 5, 6, 7, 8}) if (!seen.count(k)) std::printf("      mangler bilde %d\n", k);
	expect(seen.count(1) && seen.count(3) && seen.count(5) && seen.count(6) && seen.count(7), "hele strekket synes mellom skuddene");
	expect(!seen.count(10) && !seen.count(11), "buen senkes ikke mellom skuddene");
	expect(shots >= 9, "Hunter skyter like fort som før");
}

/** Foran en åpen dør i The Hearth er lyset sterkest. Helten skal fortsatt ha fargene sine (#68). */
static void doorlight(Game& g)
{
	int kept = 0;
	for (int c = 0; c < 3; c++)
	{
		g.save.cls = static_cast<Cls>(c); g.enterHub();
		const Cell& e = g.F.cells[static_cast<size_t>(g.F.doors[0].front)];
		g.p.x = e.i; g.p.z = e.j;
		for (int i = 0; i < 150; i++) g.tick(1 / 60., Input());
		int all = 0, white = 0;
		for (const u32 q : g.R.hero.px) if (q) { all++; white += (q & 255) > 170 && (q >> 8 & 255) > 170 && (q >> 16 & 255) > 170; }
		kept += all > 500 && white < all * .35;
	}
	expect(kept == 3, "heltene beholder fargene foran en åpen dør");
}

/** En fiende som står helt oppå helten, treffes av alle våpen. */
static void hugged(Game& g)
{
	for (const Cls c : {Cls::Warrior, Cls::Wizard, Cls::Hunter}) for (const Foe k : {Foe::Skalle, Foe::Gjenferd})
	{
		bool all = true;
		for (int a = 0; a < 8; a++)
		{
			room(g, Theme::Krypt, Goal::Sjeler, 3, c); g.useBot = false; g.p.inv = 1e9; g.foes.clear();
			Actor& f = g.foes[static_cast<size_t>(g.spawn(k, g.p.x + std::sin(a * Tau / 8) * .03, g.p.z + std::cos(a * Tau / 8) * .03))];
			f.st = St::Rest; f.t = 9; f.hp = f.max = 9;
			Input in; in.attack = true;
			for (int i = 0; i < 50; i++) { g.tick(1 / 60., in); in.attack = false; } // bare ett skudd, for etterpå har helten rygget
			all &= f.hp < 9;
		}
		expect(all, (std::string(classDef(c).name) + " treffer " + foeDef(k).name + " helt inntil seg").c_str());
	}
}

/** Vennen kommer alltid fram, også forbi hjørner som så vidt stikker inn i veien. */
static void companion(Game& g)
{
	Rng r(5); int lost = 0, idle = 0, tries = 0;
	auto open = [&] { for (size_t k = 0; k < g.F.bars.size(); k++) { g.latches[k].pulled = g.latches[k].open = g.latches[k].freed = true; for (const int n : g.F.bars[k].tiles) g.F.cells[static_cast<size_t>(n)].solid = false; } };
	auto spot = [&](double& x, double& z) { do { const Cell& c = r.pick(g.F.cells); x = c.i + r.next() - .5; z = c.j + r.next() - .5; } while (!g.stand(x, z, .26)); };
	for (u32 seed = 81; seed < 93; seed++) for (int n = 0; n < 40; n++)
	{
		if (!n) { room(g, Theme::Celler, Goal::Sjeler, seed); g.useBot = false; open(); }
		g.foes.clear(); g.shots.clear(); g.pots.clear(); while (g.heroes > 1) g.party[static_cast<size_t>(--g.heroes)] = Player();
		spot(g.p.x, g.p.z); g.p.inv = 1e9;
		Player& h = g.join(n % 2 ? Cls::Hunter : Cls::Warrior); h.guest = true; h.hp = h.max = 4; h.inv = 1e9; spot(h.x, h.z);
		// Tre steder der vennen hang fast før
		if (seed == 88 && !n) { h.x = 47.724; h.z = 64.797; g.p.x = 47.301; g.p.z = 38.067; }
		if (seed == 89 && !n) { h.x = 44.771; h.z = 45.726; g.p.x = 32.858; g.p.z = 45.726; }
		if (seed == 91 && !n) { h.x = 29.251; h.z = 32.803; g.p.x = 29.821; g.p.z = 11.954; }
		if (!n) expect(g.stand(h.x, h.z, .26) && g.stand(g.p.x, g.p.z, .26), "vennen og helten står på gulvet");
		tries++;
		if (n % 4 == 3)
		{
			// En fiende som står stille i nærheten, skal angripes
			Actor* f = nullptr;
			for (int i = 0; i < 200 && !f; i++) { const double x = h.x + r.next() * 10 - 5, z = h.z + r.next() * 10 - 5; bool see = g.stand(x, z, .26); const double d = hyp(x - h.x, z - h.z); for (double s = .3; s < d; s += .3) see &= g.stand(h.x + (x - h.x) / d * s, h.z + (z - h.z) / d * s, .2); if (see && d > 2) f = &g.foes[static_cast<size_t>(g.spawn(Foe::Skjelett, x, z))]; }
			if (!f) continue;
			g.p.x = h.x; g.p.z = h.z; f->st = St::Rest; f->t = 99; f->hp = f->max = 50;
			for (int i = 0; i < 420 && f->hp == 50; i++) g.step(1 / 60.);
			idle += f->hp == 50;
			continue;
		}
		for (int i = 0; i < 60 * 40 && hyp(h.x - g.p.x, h.z - g.p.z) > 3; i++) g.step(1 / 60.);
		lost += hyp(h.x - g.p.x, h.z - g.p.z) > 3;
	}
	expect(!lost, ("vennen kommer alltid fram til deg, hang fast " + std::to_string(lost) + " av " + std::to_string(tries)).c_str());
	expect(!idle, ("vennen når fram til fienden den ser, ikke " + std::to_string(idle) + " ganger").c_str());
	// Sjelene vennen plukker opp, er dine
	room(g, Theme::Celler, Goal::Sjeler, 60); g.useBot = false; g.p.hp = 2; g.p.soul = 8; const int had = g.run.souls;
	Player& h = g.join(Cls::Warrior); h.guest = true; h.hp = h.max = 4; h.x = g.p.x + 2; h.z = g.p.z; h.hp = 3;
	Soul q{}; q.x = h.x; q.z = h.z; q.t = 1; g.souls.push_back(q); for (int i = 0; i < 30; i++) g.step(1 / 60.);
	expect(g.souls.empty() && g.p.hp == 3 && h.hp == 3 && g.run.souls >= had, "sjelene vennen plukker opp, heler deg");
}

/** Står helten bak noe høyt, lyser omrisset i heltens farge, også i mørket. */
static void covered(Game& g)
{
	room(g, Theme::Kapell, Goal::Lys, 11); g.useBot = false; g.fade = 0;
	const u32 mine = classDef(g.p.cls).color; double most = 0, least = 1; int lit = 0, stray = 0;
	for (const Cell& c : g.F.cells)
	{
		if (!c.isFree() || !g.stand(c.i, c.j) || (most > .8 && least < .05)) continue;
		g.p.x = g.p.ox = g.lookX = c.i; g.p.z = g.p.oz = g.lookZ = c.j; g.p.y = g.p.oy = c.h; g.step(1 / 60.); g.draw(0);
		const double v = g.R.covered(g.figure(g.p), g.heroFrame(g.p), g.p.x, g.p.y, g.p.z);
		int n = 0; for (const u32 q : g.R.hero.px) n += (q & 0xffffff) == (mine & 0xffffff);
		if (v > most) { most = v; lit = n; }
		if (v < least) { least = v; stray = n; }
	}
	expect(most > .8 && lit > 60, "omrisset lyser når helten er skjult i mørket");
	expect(least < .05 && stray < 10, "og er borte når helten er synlig");
}

/** The Endless Cells: spaken åpner cellen, og den som sitter der, kommer ut som venn, fiende eller skatt. */
static void prison(Game& g)
{
	std::ifstream sf("unreal/Content/Tower/sound.bin", std::ios::binary);
	const std::vector<u8> snd{std::istreambuf_iterator<char>(sf), {}};
	expect(g.audio.load(snd.data(), snd.size()), "leser sound.bin");
	auto hush = [&] { g.audio.since.fill(99); g.audio.voices.clear(); };
	auto heard = [&](Sfx s) { return g.audio.since[static_cast<size_t>(s)] < 1; };
	bool loud = true;
	auto wait = [&](double s, bool use = false) { Input in; in.use = use; for (double t = 0; t < s; t += 1 / 60.) { g.tick(1 / 60., in); in.use = false; } };
	auto stand = [&](int lever) { for (const int n : {lever + 1, lever - 1, lever + GridN, lever - GridN}) if (n >= 0 && g.F.cells[static_cast<size_t>(n)].isFree() && g.F.cells[static_cast<size_t>(n)].cage < 0) { g.p.x = n / GridN; g.p.z = n % GridN; return; } };
	bool shut = true, opened = true, once = true, friends = true, foes = true, warned = true, hidden = true, stays = true, leaves = true, honest = true, dressed = true, tense = true, turns = true; int seen[3] = {};
	for (u32 seed = 1; seed <= 6; seed++)
	{
		room(g, Theme::Celler, Goal::Sjeler, seed); g.useBot = false; g.F.need = 1 << 20;
		for (size_t k = 0; k < g.F.bars.size(); k++)
		{
			const Bars b = g.F.bars[k];
			g.foes.clear(); g.shots.clear(); g.p.inv = 1e9; stand(b.lever); g.field(); wait(.1);
			const int n = b.tiles[0], heroes = g.heroes;
			shut &= !g.F.cells[static_cast<size_t>(n)].isFree() && g.wallAt(b.x, b.z);
			if (b.cage < 0) { wait(.05, true); wait(.8); opened &= g.stand(b.x, b.z) && !g.wallAt(b.x, b.z); continue; }
			const Cage c = g.F.cages[static_cast<size_t>(b.cage)];
			const size_t pots = g.pots.size();
			g.smashAll(b.x, b.z, 4); wait(.05);
			for (const Pot& q : g.pots) { const Cell* e = g.cellAt(q.x, q.z); hidden &= e != nullptr; }
			if (c.who == Inmate::Treasure) { size_t in = 0; for (const Pot& q : g.pots) { const Cell* e = g.cellAt(q.x, q.z); in += e && e->cage == b.cage; } hidden &= in == 2 && pots >= in; }
			honest &= c.who != Inmate::Treasure ? !g.whisper(c).empty() : g.whisper(c).empty();
			g.speech.clear(); hush(); wait(.02, true); loud &= heard(Sfx::Lever) && !heard(Sfx::Bars);
			once &= g.latches[k].pulled && !g.F.cells[static_cast<size_t>(n)].isFree();
			wait(.7, true);
			opened &= g.F.cells[static_cast<size_t>(n)].isFree();
			// En fange går ut av cellen før man får vite hvem det er
			if (c.who != Inmate::Treasure && b.kind == Bars::Cell) tense &= !g.latches[k].freed && g.heroes == heroes && g.foes.empty() && g.speech.empty() && !heard(Sfx::Friend) && !heard(Sfx::Fiend);
			wait(.8); loud &= heard(Sfx::Bars) && heard(Sfx::Friend) == (c.who == Inmate::Friend) && heard(Sfx::Fiend) == (c.who == Inmate::Enemy);
			seen[static_cast<int>(c.who)]++;
			if (c.who == Inmate::Friend) friends &= g.heroes == heroes + 1 && g.party[static_cast<size_t>(heroes)].guest && g.foes.empty();
			if (c.who == Inmate::Friend) dressed &= &g.figure(g.party[static_cast<size_t>(heroes)]) != &g.figure(g.p) && g.figure(g.party[static_cast<size_t>(heroes)]).a.count("die");
			if (c.who == Inmate::Enemy)
			{
				foes &= g.foes.size() == 1;
				dressed &= g.foes[0].type == (b.kind == Bars::Iron ? Foe::Vakt : Foe::Falsk);
				if (b.kind != Bars::Iron) { const Actor& f = g.foes[0]; const Anim& a = f.sheet->a.at("show"); const int i = g.foeFrame(f) - a.first; turns &= i >= 0 && i < a.len * a.dirs && i % a.len < a.len - 1; }
				// Man får se hvem det er i minst ett sekund før den gjør noe
				g.p.inv = 0; g.p.x = c.spot / GridN; g.p.z = c.spot % GridN; const int hp = g.p.hp = g.p.max; wait(.6); warned &= g.p.hp == hp;
			}
		}
		// Vennen går utenom vegger og holder følge
		if (g.heroes > 1)
		{
			g.foes.clear(); g.p.inv = 1e9; const Cell& s = g.F.start_(); g.p.x = s.i; g.p.z = s.j; wait(25);
			for (int i = 1; i < g.heroes; i++) stays &= hyp(g.party[static_cast<size_t>(i)].x - g.p.x, g.party[static_cast<size_t>(i)].z - g.p.z) < 3.5;
			room(g, Theme::Krypt, Goal::Sjeler, 3); leaves &= g.heroes == 1;
		}
	}
	expect(shut, "celler og porter stenger for alle til spaken er dratt");
	expect(once && opened, "spaken åpner døren etter et kort øyeblikk");
	expect(hidden, "kister i en stengt celle kan ikke knuses utenfra");
	expect(honest, "alle fanger svarer, og en skatt sier ingenting");
	expect(seen[0] && seen[1] && seen[2] && friends && foes, "venner slutter seg til deg, og fiender kommer ut alene");
	expect(tense, "man får ikke vite hvem fangen er før den har gått ut av cellen");
	expect(dressed, "fangene har sine egne figurer, også den falske");
	expect(turns, "den falske fangen forvandler seg foran deg");
	expect(warned, "en fiende gjør ingenting det første sekundet");
	expect(stays, "vennen finner veien tilbake til deg");
	expect(leaves, "vennen blir igjen når du går videre");
	room(g, Theme::Celler, Goal::Nokkel, 1);
	const Sheet* jailer = g.foes[static_cast<size_t>(g.spawn(Foe::Vokter, 0, 0))].sheet; room(g, Theme::Krypt, Goal::Nokkel, 1);
	expect(jailer == &g.assets.sheets.at("jailer") && g.foes[static_cast<size_t>(g.spawn(Foe::Vokter, 0, 0))].sheet == &g.assets.sheets.at("vokter"), "vakten med nøkkelen er fangevokter bare i fengselet");
	// Alarmen går én gang, når man kommer inn i et vaktrom der noen er på vakt
	int rang = 0, rooms = 0;
	for (u32 seed = 1; seed < 40 && rooms < 3; seed++)
	{
		room(g, Theme::Celler, Goal::Sjeler, seed); g.useBot = false; g.p.inv = 1e9; hush();
		for (const Room& q : g.F.rooms) if (roomDefs()[static_cast<size_t>(q.def)].kin == KinGuard)
		{
			wait(.1); loud &= !heard(Sfx::Alarm); g.p.x = q.cx; g.p.z = q.cz; g.foes.clear(); g.spawn(Foe::Skjelett, q.cx + 1, q.cz);
			wait(.1); rang += heard(Sfx::Alarm); hush(); wait(.3); rooms++; loud &= !heard(Sfx::Alarm); break;
		}
	}
	expect(rooms == 3 && rang == 3, "alarmen går én gang når man går inn i vaktrommet");
	expect(loud, "spaken, gitteret og fangene har egne lyder");
	expect(g.audio.want == Audio::Cells, "fengselet har egen musikk");
	// Vennen slåss, men runden er tapt når du faller
	room(g, Theme::Celler, Goal::Sjeler, 1); g.useBot = false;
	{ Player& h = g.join(Cls::Warrior); h.guest = true; h.hp = h.max = 4; }
	Actor& f = g.foes[static_cast<size_t>(g.spawn(Foe::Skjelett, g.p.x + 2.5, g.p.z))]; f.st = St::Chase; const int swings = g.save.stats.count["swings"];
	for (int i = 0; i < 600 && !g.foes.empty(); i++) wait(1 / 60.);
	expect(g.foes.empty() && g.save.stats.count["swings"] == swings, "vennen slåss for deg, og slagene teller ikke som dine");
	g.p.inv = 0; g.p.hp = 1; g.hurt(g.p, 1, "Skeleton");
	expect(g.over > 0 && g.p.down, "runden er tapt når du faller, selv om vennen står");
}

/** Sjefens entré: kameraet, låsen og navnet. Ingenting kan skade helten imens. */
static void arrivals(Game& g)
{
	const Input none; Input use; use.use = true;
	const Foe Boss[] = {Foe::Vokter, Foe::Klokkeren, Foe::Kormester, Foe::Dronning}; const Sfx Own[] = {Sfx::Warden, Sfx::Ringer, Sfx::Maestro, Sfx::Queen};
	auto heard = [&](Sfx s) { return g.audio.since[static_cast<size_t>(s)] < 50; };
	auto enter = [&](int door)
	{
		if (!g.run.plan.empty()) g.enterHub();
		do g.startRun(std::min(door, 1)); while (g.run.plan.back().boss != Boss[door]);
		g.run.i = static_cast<int>(g.run.plan.size()) - 1; g.enter(); g.useBot = false; g.p.inv = 0;
		g.audio.since.fill(99); g.audio.voices.clear();
		for (int i = 0; i < 600 && !g.arriving(); i++)
		{
			if (Actor* b = g.boss()) { const double d = hyp(b->x - g.p.x, b->z - g.p.z); if (d > 6) { g.p.x += (b->x - g.p.x) / d * .05; g.p.z += (b->z - g.p.z) / d * .05; } }
			g.tick(1 / 60., none);
		}
		return g.arriving();
	};
	auto last = [&] { double s = 0; while (g.arriving() && s < 9) { g.tick(1 / 60., none); s += 1 / 60.; } return s; };
	g.save = Save();
	const double Name[] = {1.15, 1.0, 1.0, 1.0}; // når navnet kommer
	for (const int door : {0, 1, 2, 3})
	{
		const std::string who = foeDef(Boss[door]).name;
		expect(enter(door), (who + " har en entré").c_str());
		Actor& b = *g.boss(); const double x = b.x, z = b.z, px = g.p.x, clock = g.run.time; const int hp = g.p.hp;
		Shot q{}; q.dmg = 1; q.life = 9; g.shoot(g.p.x, g.p.z, 0, .1, q);
		expect(!g.hurt(g.p, 1, "test"), "helten kan ikke bli skadet under entréen");
		Input held; held.attack = true; held.moveX = 1;
		for (int i = 0; i < 40; i++) g.tick(1 / 60., held);
		expect(g.arriving() && g.p.x == px && b.x == x && b.z == z && g.run.time == clock, "alt annet står stille, og klokken går ikke");
		const double rest = last();
		expect(rest + 40 / 60. > 1.8 && rest + 40 / 60. < 2.2, "første gang tar det to sekunder");
		expect(g.p.hp == hp && heard(Sfx::Seal) && heard(Sfx::Herald) && heard(Own[door]) && !heard(Own[(door + 1) % 3]) && !heard(Own[(door + 2) % 3]), "hver sjef har sin egen lyd");
		expect(hyp(g.lookX - x, g.lookZ - z) < 2.5, "kameraet har glidd bort til sjefen");
		expect(enter(door) && last() < 1.1, "andre gang er entréen kortere");
		// Bildet: først lange svarte felt, så navnet i gull, og ingen hjerter
		enter(door); const auto count = [&](u32 c) { long n = 0; for (int y = g.U.H * 4 / 5; y < g.U.H; y++) for (int x_ = 0; x_ < g.U.W; x_++) n += (g.U.px[static_cast<size_t>(y * g.U.W + x_)] & 0xffffffu) == (c & 0xffffffu); return n; };
		while (g.arriving() && g.arriveT < Name[door] + .3) g.tick(1 / 60., none);
		g.draw(0); const long dark = count(g.R.Ink0), all = static_cast<long>(g.U.W) * g.U.H / 5;
		expect(g.arriving() && dark > all * 7 / 10 && dark < all * 98 / 100, "navnet står på et svart felt nederst");
		while (g.arriving()) g.tick(1 / 60., none);
		g.draw(0); expect(count(g.R.Ink0) < all / 2, "feltet er borte når kampen begynner");
		enter(door); for (int i = 0; i < 20; i++) g.tick(1 / 60., none);
		const int swings = g.save.stats.count["swings"], dashes = g.save.stats.count["dashes"];
		Input skip; skip.accept = skip.attack = skip.dash = true; g.tick(1 / 60., skip);
		expect(!g.arriving() && g.mode == Mode::Play && g.save.stats.count["swings"] == swings && g.save.stats.count["dashes"] == dashes, "den kan hoppes over uten at helten slår eller kaster seg");
		enter(door); Input keys; keys.open.fill(true); g.tick(1 / 60., keys);
		expect(g.mode == Mode::Play && g.arriving(), "vinduene kan ikke åpnes under entréen"); last();
		// Pause midt i: entréen står stille, og fortsetter der den var. Knappen som lukker pausen, hopper ikke over den
		enter(door); for (int i = 0; i < 40; i++) g.tick(1 / 60., none);
		const double held_ = g.arriveT; Input esc; esc.pause = true; g.tick(1 / 60., esc);
		for (int i = 0; i < 60; i++) g.tick(1 / 60., none);
		expect(g.mode == Mode::Pause && g.arriveT <= held_ + .02, "entréen står stille i pausen");
		Input back; back.back = true; g.tick(1 / 60., back); if (g.mode == Mode::Pause) g.tick(1 / 60., esc);
		g.tick(1 / 60., none); expect(g.mode == Mode::Play && g.arriving() && g.arriveT < held_ + .1, "entréen fortsetter etter pausen"); last();
		// Når sjefen faller, går alt sakte et øyeblikk
		for (int i = 0; i < 30; i++) g.tick(1 / 60., none);
		g.p.inv = 1e9; g.audio.since.fill(99); g.kill(*g.boss());
		const double t0 = g.t; for (int i = 0; i < 24; i++) g.tick(1 / 60., none);
		expect(g.t - t0 < .2 && heard(Sfx::Fallen), "når sjefen faller, går alt sakte et øyeblikk");
		int n = 0; while (g.mode == Mode::Play && n < 600) { g.tick(1 / 60., none); n++; }
		expect(g.mode == Mode::End && g.won && n < 240, "belønningen kommer like etterpå");
	}
	g.enterHub(); g.startRun(1); expect(!g.arriving(), "vanlige etasjer har ingen entré");
	g.save = Save();
}

/** På åpent gulv skal ingen del av en figur forsvinne ned i gulvet, heller ikke når den ligger der. */
static void whole(Game& g)
{
	room(g, Theme::Klokke, Goal::Boss, 5); g.useBot = false; g.foes.clear(); g.pots.clear();
	const Room& m = g.F.rooms[0]; double x = m.cx, z = m.cz, best = 1e9;
	for (const Cell& c : g.F.cells) if (bool bare = c.isFree()) { for (int k = 0; k < 49; k++) { const Cell* q = g.F.cell(at(c.i + k / 7 - 2, c.j + k % 7 - 2)); bare &= q && q->isFree(); } if (const double d = hyp(c.i - m.cx, c.j - m.cz); bare && d < best) { best = d; x = c.i; z = c.j; } }
	g.p.x = x - 4; g.p.z = z - 4; g.lookX = x; g.lookZ = z; g.fade = 0; g.over = 9; g.draw(0);
	std::string cut;
	for (const char* id : {"warrior", "wizard", "hunter", "prisoner", "prisonerbow", "skjelett", "vokter", "druknet", "bueskytter", "gjenferd", "klokkeren", "gast", "kaller", "gravvakt", "skalle", "false", "jailer", "choirmaster", "singergold", "singerred", "singergreen", "queen"})
	{
		const Sheet& S = g.assets.sheets.at(id); double most = 0;
		for (size_t f = 0; f < S.f.size(); f++) most = std::max(most, g.R.covered(S, static_cast<int>(f), x, 0, z));
		if (most > .002) cut += std::string(" ") + id + " " + std::to_string(rnd(most * 100)) + " %";
	}
	expect(cut.empty(), ("ingen figur synker ned i gulvet" + cut).c_str());
}

/** Hvert sted har en form man kjenner igjen, men ikke hver gang. */
static void shapes()
{
	const std::pair<Theme, Layout> own[] = {{Theme::Krypt, Layout::Floke}, {Theme::Druknet, Layout::Ring}, {Theme::Kapell, Layout::Stjerne}, {Theme::Galleri, Layout::Slange}, {Theme::Celler, Layout::Floke}};
	for (const auto& q : own)
	{
		int n[5] = {};
		for (u32 seed = 1; seed <= 200; seed++) { FloorSpec s; s.theme = q.first; s.goal = themeDef(q.first).goals[0]; s.seed = seed; n[static_cast<int>(buildFloor(s).layout)]++; }
		int kinds = 0; for (const int k : n) kinds += k > 0;
		const int mine = n[static_cast<int>(q.second)];
		expect(mine > 110 && mine < 160 && kinds == (q.first == Theme::Celler ? 3 : 4), (std::string(themeDef(q.first).name) + " har sin egen form omtrent to av tre ganger").c_str());
	}
}

int main()
{
	std::ifstream f("unreal/Content/Tower/tower.bin", std::ios::binary);
	const std::vector<u8> d{std::istreambuf_iterator<char>(f), {}};
	Game g;
	if (!g.init(d.data(), d.size(), 3)) { std::puts("Fikk ikke lest tower.bin (kjør git lfs pull)"); return 1; }
	lights(g);
	hits(g);
	melee(g);
	holstered(g);
	volley(g);
	doorlight(g);
	shapes();
	whole(g);
	hugged(g);
	covered(g);
	companion(g);
	prison(g);
	arrivals(g);
	return failed;
}
