// Vokter forbedringer som ikke skal gå tapt igjen: lys som tennes uten hakk, og treff der fienden fortsatt synes.
// Bygges med -fno-access-control. Kjøres fra roten av repoet, uten argumenter.
#include "TowerCore.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <set>
using namespace tower;

static int failed = 0;
static void expect(bool ok, const char* what) { std::printf("%s %s\n", ok ? "ok   " : "FEIL ", what); failed += !ok; }
static double now() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

static void room(Game& g, Theme t, Goal goal, u32 seed)
{
	Run r; FloorSpec s;
	s.theme = t; s.goal = goal; s.seed = seed; s.depth = 1;
	r.lab = true; r.plan = {s};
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

int main()
{
	std::ifstream f("unreal/Content/Tower/tower.bin", std::ios::binary);
	const std::vector<u8> d{std::istreambuf_iterator<char>(f), {}};
	Game g;
	if (!g.init(d.data(), d.size(), 3)) { std::puts("Fikk ikke lest tower.bin (kjør git lfs pull)"); return 1; }
	lights(g);
	hits(g);
	return failed;
}
