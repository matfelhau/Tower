// Tester utviklerpanelet (Core/Dev.h). Bygges og kjøres av tests/kjor.sh.
#include "Dev.h"
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace tower;

static int failed = 0;
static void expect(bool ok, const char* what) { std::printf("%s %s\n", ok ? "ok   " : "FEIL ", what); failed += !ok; }

int main(int c, char** v)
{
	std::ifstream f("unreal/Content/Tower/tower.bin", std::ios::binary);
	const std::vector<u8> d{std::istreambuf_iterator<char>(f), {}};
	Game g; Dev dev;
	if (!g.init(d.data(), d.size(), 3)) { std::puts("Fikk ikke lest tower.bin"); return 1; }
	auto wait = [&](double s) { for (double t = 0; t < s; t += 1 / 60.) dev.tick(g, 1 / 60., Input(), false); };
	auto key = [&](bool Input::* k) { Input in; in.*k = true; dev.tick(g, 1 / 60., in, false); };

	expect(dev.command(g, "door 2 3") && g.mode == Mode::Play && g.run.door == 1 && g.run.i == 2, "hopper til dør 2, etasje 3");
	expect(!dev.command(g, "door 9 1") && !dev.command(g, "door 1 99") && !dev.command(g, "door") && !dev.command(g, "tull") && g.run.door == 1, "ukjente kommandoer avvises og endrer ingenting");
	expect(dev.command(g, "named 1") && g.foes.back().named == 0 && !dev.command(g, "named 16") && !dev.command(g, "named"), "reiser en navngitt fiende");
	expect(dev.command(g, "boss 3") && g.F.theme().boss && g.run.door == 2, "hopper til sjefen bak dør 3");
	expect(dev.command(g, "hero hunter") && g.p.cls == Cls::Hunter && g.F.theme().boss, "bytter helt på samme sted");
	{
		expect(dev.command(g, "door 2 1 77"), "tar imot et frø"); const int a = g.F.gate; const u32 s = g.F.spec.seed;
		dev.command(g, "door 2 2 77"); dev.command(g, "door 2 1 77"); expect(g.F.gate == a && g.F.spec.seed == s && g.run.seed == 77, "samme frø gir samme etasje");
	}
	g.foes.clear();
	expect(dev.command(g, "foe kaller 3") && g.foes.size() == 3 && g.foes[0].type == Foe::Kaller, "setter frem tre Grave Callers");
	bool floor = true; for (const Actor& e : g.foes) { const Cell* q = g.cellAt(e.x, e.z); floor &= q && q->isFree() && hyp(e.x - g.p.x, e.z - g.p.z) > 1.5; }
	expect(floor, "fiendene står på gulvet, ikke oppå helten");
	expect(!dev.command(g, "foe drage 1") && !dev.command(g, "foe gast 500"), "ukjent fiende og altfor mange avvises");
	expect(dev.command(g, "god")  && dev.immortal, "udødelig på");
	{ const int hp = g.p.hp; for (int i = 0; i < 4; i++) dev.command(g, "foe gast 5"); wait(20); expect(g.p.hp == hp && g.mode == Mode::Play, "helten tar ikke skade i 20 sekunder mot 23 fiender"); }
	dev.command(g, "god"); g.p.inv = 0; { const int hp = g.p.hp; wait(20); expect(g.p.hp < hp || g.mode == Mode::End, "skade virker igjen når udødelig er av"); }
	dev.command(g, "door 1 1"); g.save.souls = 5;
	expect(dev.command(g, "souls 200") && g.save.souls == 205, "gir sjeler");
	expect(dev.command(g, "skills all") && g.save.tree(g.p.cls).has(TalentCount - 1) && g.p.max == classDef(g.p.cls).hp + g.save.tree(g.p.cls).stat(Stat::Hearts) && g.p.hp == g.p.max, "gir alle ferdighetene, med hjertene");
	expect(dev.command(g, "skills none") && !g.save.tree(g.p.cls).spent() && g.p.max == classDef(g.p.cls).hp, "tar dem bort igjen");
	g.foes.clear(); expect(dev.command(g, "exit"), "åpner utgangen"); wait(.2); expect(g.open, "veien ut er åpen");
	expect(dev.command(g, "door 1 1; souls 10; god") && dev.immortal && g.save.souls == 215, "flere kommandoer på en linje"); dev.command(g, "god");

	dev.tick(g, 1 / 60., Input(), true); expect(dev.open, "panelet åpnes");
	{ const double x = g.run.time; const double px = g.p.x; Input in; in.moveX = 1; for (int i = 0; i < 30; i++) dev.tick(g, 1 / 60., in, false); expect(g.run.time == x && g.p.x == px, "spillet står stille mens panelet er åpent"); }
	key(&Input::right); key(&Input::accept); expect(g.run.door == 0 && g.run.i == 1 && !dev.open, "valget i panelet hopper til neste etasje og lukker panelet");
	dev.tick(g, 1 / 60., Input(), true); key(&Input::back); expect(!dev.open && g.mode == Mode::Play, "Esc lukker panelet uten å pause spillet");
	for (int n = 0; n < 40; n++) { dev.tick(g, 1 / 60., Input(), !dev.open); for (int k = 0; k < n % 10; k++) key(&Input::down); if (n % 3) key(&Input::left); key(&Input::accept); }
	expect(true, "alle linjene i panelet kan velges uten krasj");
	if (dev.open) dev.tick(g, 1 / 60., Input(), true);

	dev.takeLog(); dev.command(g, "door 2 1 5"); wait(6);
	const std::string log = dev.takeLog();
	expect(log.find("> door 2 1 5") != std::string::npos && log.find("seed 5") != std::string::npos && log.find("frame") != std::string::npos, "loggen har kommandoen, frøet og bildetiden");
	expect(dev.takeLog().empty(), "loggen tømmes når den er hentet");
	expect(dev.average() > 0 && dev.worst() >= dev.average(), "bildetiden måles");
	if (c > 1)
	{
		g.resize(1280, 720); dev.command(g, "foe vakt 2"); dev.tick(g, 1 / 60., Input(), !dev.open);
		std::ofstream o(std::string(v[1]) + "/panel.ppm", std::ios::binary); o << "P6 1280 720 255\n";
		for (int y = 0; y < 720; y++) for (int x = 0; x < 1280; x++) { const u32 a = g.U.px[static_cast<size_t>(y / g.uiScale() * g.U.W + x / g.uiScale())], q = a ? a : g.R.FB[static_cast<size_t>(y / g.scale() * g.R.VW + x / g.scale())]; const char b[3] = {static_cast<char>(q), static_cast<char>(q >> 8), static_cast<char>(q >> 16)}; o.write(b, 3); }
	}
	std::printf("%d feil\n", failed);
	return failed;
}
