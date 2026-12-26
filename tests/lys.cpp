// Living Light (sak 77): lysene er bare tegning, de er raske, og de skjuler ingen angrep. Bygges med -fno-access-control.
#include "TowerCore.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace tower;

static int failed = 0;
static void expect(bool ok, const std::string& what) { std::printf("%s %s\n", ok ? "ok   " : "FEIL ", what.c_str()); failed += !ok; }

static void begin(Game& g, Cls c, Theme t, bool light)
{
	FloorSpec s; s.theme = t; s.seed = 77; s.depth = 1; s.goal = t == Theme::Kapell ? Goal::Lys : Goal::Sjeler; if (t == Theme::Kapell) s.rules = {Rule::Morke};
	Run r; r.cls = c; r.plan = {s};
	g.R.living = light; g.rng = Rng(5); g.sparks = Rng(5); g.begin(r); g.cardT = 0; g.fade = 0;
}
static int sum(u32 c) { return static_cast<int>((c & 255) + (c >> 8 & 255) + (c >> 16 & 255)); }
static Shot bolt(const Game& g, double dx, double dz, bool mine = true) { Shot s{}; s.x = g.p.x + dx; s.y = 1; s.z = g.p.z + dz; s.mine = mine; s.kind = 1; s.life = 9; return s; }

/** Det samme slaget, med og uten lys, ender helt likt. */
static void same(const std::vector<u8>& d)
{
	for (int c = 0; c < 3; c++)
	{
		std::string end[2];
		for (int on = 0; on < 2; on++)
		{
			Game g; g.init(d.data(), d.size(), 3); g.resize(1280, 720); begin(g, static_cast<Cls>(c), Theme::Krypt, on); g.useBot = true;
			for (int k = 0; k < 6; k++) g.spawn(k % 2 ? Foe::Skjelett : Foe::Bueskytter, g.p.x + 3 * std::sin(k * 1.), g.p.z + 3 * std::cos(k * 1.), false);
			for (int i = 0; i < 900; i++)
			{
				const Actor* f = nullptr; double nd = 1e9; for (const Actor& a : g.foes) if (const double d = hyp(a.x - g.p.x, a.z - g.p.z); a.alive() && d < nd) { nd = d; f = &a; }
				g.botX = g.botZ = 0; g.p.hp = g.p.max;
				if (f) { g.p.dir = std::atan2(f->x - g.p.x, f->z - g.p.z); g.attack(); if (nd > 1.3) { g.botX = (f->x - g.p.x) / nd; g.botZ = (f->z - g.p.z) / nd; } }
				g.tick(1 / 60., Input());
			}
			char l[200]; std::snprintf(l, sizeof l, "%.9f %.9f %d %zu %d", g.p.x, g.p.z, g.run.souls, g.foes.size(), static_cast<int>(g.rng.next() * 1e9)); end[on] = l;
			for (const Actor& a : g.foes) end[on] += " " + std::to_string(a.hp) + "/" + std::to_string(a.x);
		}
		expect(end[0] == end[1], std::string(classDef(static_cast<Cls>(c)).name) + ": kampen ender likt med og uten lys");
	}
}

/** Lyset gjør det som er nær lysere, og rører ikke resten. */
static void near_(Game& g)
{
	begin(g, Cls::Wizard, Theme::Kapell, true); g.foes.clear();
	g.spawn(Foe::Gjenferd, g.p.x + 1.6, g.p.z, false);
	std::vector<u32> pic[2];
	for (int on = 0; on < 2; on++) { g.R.living = on; g.shots.clear(); g.shots.push_back(bolt(g, 1, .6)); g.lookX = g.p.x; g.lookZ = g.p.z; g.shake = 0; g.sparks = Rng(9); g.draw(0); pic[on] = g.R.FB; }
	int X, Y, more = 0, less = 0, outside = 0; g.R.project(g.p.x + 1, 1, g.p.z + .6, X, Y);
	for (int y = 0; y < g.R.VH; y++) for (int x = 0; x < g.R.VW; x++)
	{
		const size_t p = static_cast<size_t>(y * g.R.VW + x); const int d = sum(pic[1][p]) - sum(pic[0][p]);
		more += d > 0; less += d < 0; outside += d && hyp(x - X, y - Y) > 3 * 34 + 3;
	}
	expect(more > 4000 && !less && !outside, "et skudd lyser opp rundt seg, og ingenting blir mørkere (" + std::to_string(more) + " piksler)");
	int fx, fy, was = 0, is = 0; g.R.project(g.p.x + 1.6, .9, g.p.z, fx, fy);
	for (int y = fy - 8; y < fy + 8; y++) for (int x = fx - 6; x < fx + 6; x++) { const size_t p = static_cast<size_t>(y * g.R.VW + x); was += sum(pic[0][p]); is += sum(pic[1][p]); }
	expect(is > was * 1.15, "i et mørkt rom avslører skuddet fienden ved siden av");
	expect(sum(pic[1][static_cast<size_t>(Y * g.R.VW + X)]) >= sum(pic[0][static_cast<size_t>(Y * g.R.VW + X)]), "selve skuddet er minst like klart som før");
}

/** Tjue lys oppå hverandre gjør ikke bildet hvitt, og skudd fra fiender synes like godt. */
static void clear_(Game& g)
{
	begin(g, Cls::Wizard, Theme::Krypt, true); g.foes.clear();
	std::vector<u32> pic[2];
	for (int on = 0; on < 2; on++)
	{
		g.R.living = on; g.shots.clear(); for (int i = 0; i < 20; i++) g.shots.push_back(bolt(g, 2.2 * std::sin(i * .31), 2.2 * std::cos(i * .31)));
		Shot e = bolt(g, .8, -.8, false); g.shots.push_back(e); g.sparks = Rng(9); g.lookX = g.p.x; g.lookZ = g.p.z; g.draw(0); pic[on] = g.R.FB;
	}
	int X, Y, moved = 0, white = 0, all = 0; g.R.project(g.p.x + .8, 1, g.p.z - .8, X, Y);
	for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) moved += pic[0][static_cast<size_t>((Y + y) * g.R.VW + X + x)] != pic[1][static_cast<size_t>((Y + y) * g.R.VW + X + x)];
	for (size_t p = 0; p < pic[1].size(); p++) if (pic[0][p] != pic[1][p]) { all++; white += sum(pic[1][p]) > 660; }
	expect(!moved, "et skudd fra en fiende er like tydelig med tjue lys rundt"); expect(all > 9000 && white < all / 50, "tjue lys gjør ikke bildet hvitt (" + std::to_string(white) + " av " + std::to_string(all) + ")");
	begin(g, Cls::Wizard, Theme::Krypt, true); int up[2];
	for (int k = 0; k < 2; k++) { g.save.flash = k; g.shots.clear(); g.R.begin(g.p.x, .7, g.p.z); g.fx.clear(); g.fx.push_back({true, g.p.x, 0, g.p.z, 0, 1, false, 0}); int was = 0, is = 0; for (const u32 c : g.R.FB) was += sum(c); g.lightUp(); g.R.shine(); for (const u32 c : g.R.FB) is += sum(c); up[k] = is - was; }
	expect(up[0] > 0 && up[0] < up[1] * .75, "smell lyser svakere når Flashes er av");
}

/** Alle bredder og alle kanter av skjermen. Med minnesjekk oppdages det hvis noe leses eller skrives utenfor. */
static void edges(Game& g)
{
	begin(g, Cls::Wizard, Theme::Krypt, true); bool whole = true;
	for (int w = 0; w < 5; w++)
	{
		g.R.size(320 + w, 181); g.R.begin(g.p.x, .7, g.p.z);
		const std::vector<u32> was = g.R.FB;
		for (int i = 0; i < 20; i++) { const double a = i * Tau / 20, r = i % 2 ? 9 : 5; g.R.lamp(g.p.x + r * std::sin(a), .5, g.p.z + r * std::cos(a), 3.5, 0xffffffffu, 1); }
		g.R.lamp(g.p.x, .5, g.p.z, 40, 0xffffffffu, 1); g.R.shine();
		for (size_t p = 0; p < was.size(); p++) whole &= sum(g.R.FB[p]) >= sum(was[p]) && g.R.FB[p] >> 24 == 255;
	}
	expect(whole, "lysene tåler alle bredder og kantene av skjermen"); expect(g.R.lamps.empty(), "lysene tømmes etter hvert bilde");
	g.resize(1920, 1080);
}

static void speed(Game& g)
{
	begin(g, Cls::Wizard, Theme::Krypt, true); g.resize(2560, 1440); double best = 1e9;
	for (int i = 0; i < 200; i++)
	{
		g.R.begin(g.p.x, .7, g.p.z);
		for (int k = 0; k < 20; k++) g.R.lamp(g.p.x + std::sin(k * .7 + i * .05) * (1 + k * .2), .8, g.p.z + std::cos(k * .7 + i * .05) * (1 + k * .2), 3, 0xffffd07fu, 1);
		const auto a = std::chrono::steady_clock::now(); g.R.shine();
		best = std::min(best, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count());
	}
	// Målet er 1 ms. Grensen er romslig, for maskinen som kjører testene er opptatt med andre tester samtidig
#ifdef __SANITIZE_ADDRESS__ // minnesjekken gjør alt flere ganger tregere, så tiden sier noe bare i den vanlige kjøringen
	const double limit = 1e9;
#else
	const double limit = 6;
#endif
	expect(best < limit, "tjue lys i 2560 x 1440 tar " + std::to_string(best) + " ms");
}

int main()
{
	std::ifstream f("unreal/Content/Tower/tower.bin", std::ios::binary);
	const std::vector<u8> d{std::istreambuf_iterator<char>(f), {}};
	Game g; if (!g.init(d.data(), d.size(), 3)) { std::puts("tower.bin er ikke hentet"); return 1; }
	g.resize(1920, 1080);
	same(d); near_(g); clear_(g); edges(g); speed(g);
	return failed > 0;
}
