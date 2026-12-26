// Prøver for Killing Spree: trinnene, når rekken slutter, hva den gir, telleren og lagringen.
#include "TowerCore.h"
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace tower;

static int failed = 0;
static void expect(bool ok, const std::string& what) { std::printf("%s %s\n", ok ? "ok   " : "FEIL ", what.c_str()); failed += !ok; }
static void begin(Game& g, Cls c = Cls::Warrior)
{
	FloorSpec s; s.seed = 5; s.depth = 1; Run r; r.cls = c; r.plan = {s};
	g.save = Save(); g.begin(r); g.useBot = false; g.foes.clear(); g.pots.clear(); g.p.inv = 1e9; g.cardT = 0; g.shots.clear();
}
static void slay(Game& g, int n) { for (int i = 0; i < n; i++) { Actor& f = g.foes[static_cast<size_t>(g.spawn(Foe::Skjelett, g.p.x + 5, g.p.z))]; g.kill(f, &g.p); } }
static void run(Game& g, double s, const Input& in = Input()) { for (double t = 0; t < s; t += 1 / 60.) g.tick(1 / 60., in); }
/** Hvor langt helten går på et halvt sekund. */
static double pace(Game& g, int kills)
{
	double best = 0;
	for (int k = 0; k < 8; k++) { begin(g); slay(g, kills); g.souls.clear(); Input in; in.moveX = std::cos(k * Tau / 8); in.moveY = std::sin(k * Tau / 8); const double x = g.p.x, z = g.p.z; run(g, .3, in); best = std::max(best, hyp(g.p.x - x, g.p.z - z)); }
	return best;
}
static long lit(Game& g) { long n = 0; g.draw(0); for (int y = 30; y < 140; y++) for (int x = g.U.W * 2 / 5; x < g.U.W * 3 / 5; x++) n += (g.U.px[static_cast<size_t>(y * g.U.W + x)] >> 24) != 0; return n; }

int main()
{
	std::ifstream f("unreal/Content/Tower/tower.bin", std::ios::binary), sf("unreal/Content/Tower/sound.bin", std::ios::binary);
	const std::vector<u8> d{std::istreambuf_iterator<char>(f), {}}, snd{std::istreambuf_iterator<char>(sf), {}};
	Game g;
	if (!g.init(d.data(), d.size(), 3) || !g.audio.load(snd.data(), snd.size())) { std::puts("tower.bin eller sound.bin er ikke hentet"); return 1; }
	g.resize(960, 540);
	auto hush = [&] { g.audio.since.fill(99); g.audio.voices.clear(); };
	auto heard = [&](Sfx s) { return g.audio.since[static_cast<size_t>(s)] < 50; };

	begin(g); hush(); slay(g, 9); expect(!g.spreeTier() && !heard(Sfx::Spree), "ni drap er ikke en rekke");
	const int need[] = {10, 25, 50}; const Sfx sound[] = {Sfx::Spree, Sfx::Blaze, Sfx::Rampage};
	for (int k = 0; k < 3; k++) { g.audio.voices.clear(); slay(g, need[k] - g.spree.kills - 1); expect(g.spreeTier() == k && !heard(sound[k]), "ett drap før trinn " + std::to_string(k + 1)); g.audio.voices.clear(); slay(g, 1); expect(g.spreeTier() == k + 1 && heard(sound[k]), std::to_string(need[k]) + " drap gir trinn " + std::to_string(k + 1)); }
	expect(g.spreeDmg() == 1 && g.spreeSouls() == 100, "femti gir skade og dobbelt med sjeler");

	const double slow = pace(g, 0), fast = pace(g, 10), most = pace(g, 50);
	expect(fast > slow * 1.1 && most > fast * 1.1, "man går fortere for hvert trinn");
	begin(g); g.attack(); const double cd = g.p.cd; begin(g); slay(g, 10); g.attack(); expect(g.p.cd < cd * .9, "man slår fortere");

	begin(g); slay(g, 12); hush(); run(g, 3.5); expect(g.spreeTier() == 1, "rekken tåler en liten pause");
	slay(g, 1); run(g, 3.5); expect(g.spreeTier() == 1, "et drap til gir ny tid");
	hush(); run(g, 1.5); expect(!g.spree.kills && heard(Sfx::Cooled), "rekken slutter når man stopper opp");
	hush(); slay(g, 3); run(g, 5); expect(!heard(Sfx::Cooled), "en liten rekke slutter uten lyd");
	begin(g); slay(g, 12); const double left = g.spree.left; g.pause(true); run(g, 6); g.pause(false); run(g, .05); expect(g.spree.left > left - .2, "klokken står stille i pausen");
	begin(g); slay(g, 12); g.loadFloor(g.run.plan[0], true); expect(!g.spree.kills, "rekken begynner på nytt i neste etasje");

	// Ilden
	auto burnt = [&](int kills, double far) { begin(g); slay(g, kills); g.foes.clear(); Actor& e = g.foes[static_cast<size_t>(g.spawn(Foe::Skjelett, g.p.x + far, g.p.z))]; e.hp = e.max = 50; e.st = St::Rest; e.t = 99; g.shake = 0; run(g, 1.2); return 50 - g.foes[0].hp; };
	expect(!burnt(24, 1), "ingen ild før tjuefem"); expect(burnt(25, 1) >= 2, "ilden svir dem som står nær"); expect(!burnt(25, 3), "men ikke dem som står lenger unna");
	expect(burnt(50, 1.9) > 0 && g.shake < .02, "ilden er større ved femti, og rister ikke bildet");

	// Ilden er ikke et slag fra helten: den gir ikke liv, teller ikke mot Last Toll, og lar ikke Wildfire tenne den samme fienden om igjen
	begin(g); slay(g, 25); g.foes.clear(); g.souls.clear(); g.save.tree(Cls::Warrior).add(Cls::Warrior, talentIndex(Cls::Warrior, "drinker")); g.run.echo[static_cast<size_t>(Echo::Toll)] = 1;
	for (int i = 0; i < 10; i++) { Actor& e = g.foes[static_cast<size_t>(g.spawn(Foe::Skjelett, g.p.x + std::sin(i * Tau / 10), g.p.z + std::cos(i * Tau / 10)))]; e.hp = e.max = 500; e.st = St::Rest; e.t = 99; e.charred = true; }
	g.p.hp = 1; const int blows = g.p.strikes, tolls = g.run.tolls; const auto [hurt_, sum] = [&] { run(g, 3); int n = 0, c = 0; for (const Actor& e : g.foes) { n += 500 - e.hp; c += e.charred; } return std::pair{n, c}; }();
	expect(hurt_ >= 40 && sum == 10, "ilden svir ti fiender, og Wildfire får ikke tenne dem på nytt (" + std::to_string(hurt_) + ")");
	expect(g.p.hp == 1 && g.p.strikes == blows && g.run.tolls == tolls, "Lifesteal gir ingen hjerter av ilden alene (liv " + std::to_string(g.p.hp) + ", slag " + std::to_string(g.p.strikes - blows) + ", klokke " + std::to_string(g.run.tolls - tolls) + ")");
	// Sjelene
	begin(g); slay(g, 50); g.souls.clear(); g.run.souls = 0;
	for (int i = 0; i < 20; i++) { Soul q{}; q.x = g.p.x; q.z = g.p.z; q.t = 1; q.loose = true; g.souls.push_back(q); }
	run(g, .1); expect(g.run.souls == 40, "dobbelt med sjeler ved femti (" + std::to_string(g.run.souls) + " av 20)");

	// Lagringen
	expect(g.save.stats.count["best spree"] == 50, "beste rekke lagres"); slay(g, 2); run(g, 6); slay(g, 4); expect(g.save.stats.count["best spree"] == 52, "en kortere rekke endrer den ikke");
	Save s = g.save; s.spree = false; Save q; q.read(s.write()); expect(!q.spree && q.stats.count["best spree"] == 52, "valget og rekken overlever lagringen");
	Save old; old.read("version=6\nnumbers=1\n"); expect(old.spree, "telleren er på i eldre lagringer");

	// Telleren
	begin(g); slay(g, 27); g.cardT = 0; g.foes.clear(); const long on = lit(g); g.save.spree = false; const long off = lit(g);
	expect(on > off + 1000, "telleren vises stort"); expect(g.spreeTier() == 2, "rekken gjelder også når telleren er slått av");
	begin(g); slay(g, 9); g.cardT = 0; expect(lit(g) == off, "telleren vises ikke før ti");
	g.enterHub(); expect(!g.spree.kills, "ingen rekke i The Hearth");
	return failed;
}
