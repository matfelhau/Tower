// Bygg som play.cpp med -fno-access-control. Trenger tower.bin og sound.bin.
#include "TowerCore.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
using namespace tower;

namespace {
constexpr u32 seed = 47017;
int roundNo = 0, frame = 0;
u32 floorSeed = 0;
void check(bool ok, const char* what)
{
	if (ok) return;
	std::fprintf(stderr, "FEIL %s (frø %u, runde %d, etasjefrø %u, trinn %d)\n",
		what, seed, roundNo, floorSeed, frame);
	std::exit(1);
}

std::vector<u8> bytes(const char* path)
{
	std::ifstream in(path, std::ios::binary);
	check(in.good(), path);
	return {std::istreambuf_iterator<char>(in), {}};
}

void state(Game& g)
{
	auto valid = [](double x, double y, double z, double vx, double vz) {
		return std::isfinite(x) && std::isfinite(y) && std::isfinite(z)
			&& std::isfinite(vx) && std::isfinite(vz);
	};
	const Player& p = g.p;
	check(valid(p.x, p.y, p.z, p.vx, p.vz) && p.hp > 0 && p.hp <= p.max, "helt");
	check(g.cellAt(p.x, p.z) != nullptr, "helt uten gulv");
	for (const Actor& f : g.foes)
	{
		// Døde står i listen mens dødsanimasjonen spilles.
		const bool fallen = f.st == St::Dead || f.st == St::Pile;
		check(valid(f.x, f.y, f.z, f.kx, f.kz) && f.hp <= f.max && (f.hp <= 0) == fallen, f.D->id);
		check(g.cellAt(f.x, f.z) != nullptr, "fiende uten gulv");
	}
	for (const Shot& s : g.shots)
		check(valid(s.x, s.y, s.z, s.vx, s.vz) && std::isfinite(s.life), "skudd");
	for (const Bit& b : g.bits)
		check(valid(b.x, b.y, b.z, b.vx, b.vz) && std::isfinite(b.vy) && std::isfinite(b.l), "partikkel");
	check(g.audio.voices.size() <= 24, "for mange samtidige lyder");
}

void fresh(Game& g)
{
	floorSeed = g.F.spec.seed;
	frame = 0;
	check(g.shots.empty() && g.rings.empty() && g.bits.empty() && g.fx.empty() && g.souls.empty(), "rester fra forrige etasje");
	// Et tidligere dødsfall kan gi én ekstra fiende på den nye etasjen.
	const bool ghost = g.save.hasGhost && g.save.ghostDoor == g.run.door
		&& g.save.ghostDepth == g.F.spec.depth && !g.F.theme().boss;
	// The Grave Robber kommer noen ganger i tillegg, men aldri mer enn én.
	const auto thieves = std::count_if(g.foes.begin(), g.foes.end(), [](const Actor& f) { return f.type == Foe::Tyv; });
	check(thieves <= 1, "for mange tyver");
	check(g.foes.size() == g.F.foes.size() + ghost + static_cast<size_t>(thieves), "feil antall fiender ved start");
	state(g);
}

void sound(Game& g, int blocks)
{
	float samples[2048];
	for (int i = 0; i < blocks; ++i)
	{
		g.audio.render(samples, 1024, 2, Audio::Rate);
		for (float s : samples) check(std::isfinite(s), "ugyldig lyd");
	}
}

void crowd(Game& g)
{
	// Legg 100 fiender på ledige ruter i startrommet, fire per rute.
	const Player& p = g.p;
	const int room = g.F.start_().room;
	g.foes.clear();
	g.pots.clear();
	g.candles.clear();
	for (const Cell& c : g.F.cells)
	{
		if (c.room != room || !c.isFree() || hyp(c.i - p.x, c.j - p.z) < 2) continue;
		for (int i = 0; i < 4; ++i)
			g.spawn(i ? Foe::Gast : Foe::Bueskytter, c.i + (i & 1 ? .23 : -.23), c.j + (i & 2 ? .23 : -.23));
		if (g.foes.size() == 100) break;
	}
	check(g.foes.size() == 100, "for lite startrom");
	for (int i = 0; i < 100; ++i)
	{
		const double a = Tau * i / 100, dx = std::sin(a), dz = std::cos(a);
		if (i % 25 == 0)
		{
			g.candles.push_back({p.x + dx, p.z + dz, p.y, .999, false});
			g.pots.push_back({p.x + .75 * dx, p.z + .75 * dz, 0});
		}
		Shot s{};
		s.mine = true; s.life = 1; s.kind = 1; s.dmg = 1; s.knock = 4;
		g.shoot(p.x + .7 * dx, p.z + .7 * dz, a, 9, s);
	}
	check(g.shots.size() == 100 && g.pots.size() == 4, "oppsett");
	g.world(Game::Beat);
	check(g.pots.empty() && !g.bits.empty() && !g.audio.voices.empty(), "knusing og lyd");
	check(g.candles.size() == 4, "antall lys");
	for (const Candle& c : g.candles) check(c.on, "lys");
	state(g);
	g.draw(Game::Beat);
	for (frame = 1; frame <= 120; ++frame)
	{
		g.step(Game::Beat);
		state(g);
		// Kun bueskytterne kan lage flere skudd. Ingen i rommet tilkaller fiender.
		check(g.foes.size() <= 100 && g.shots.size() <= 125, "vekst i kamp");
		if (frame % 12 == 0) g.draw(Game::Beat * 12);
		if (frame % 4 == 0) sound(g, 1);
	}
	// Bytt mens det fremdeles er skudd og partikler i rommet.
	Shot s{};
	s.life = 1;
	g.shoot(p.x, p.z, 0, 5, s);
	g.burst(p.x, p.y, p.z, 0xffffffffu);
	g.finish(false);
	fresh(g);
	// Lydeffekter kan klinge ut på neste etasje, men skal så forsvinne.
	sound(g, 200);
	check(g.audio.voices.empty(), "lydeffekter ble hengende");
}
}

int main()
{
	const auto start = std::chrono::steady_clock::now();
	Game g;
	const auto art = bytes("unreal/Content/Tower/tower.bin");
	check(g.init(art.data(), art.size(), seed), "tower.bin");
	const auto audio = bytes("unreal/Content/Tower/sound.bin");
	check(g.audio.load(audio.data(), audio.size()), "sound.bin");
	for (roundNo = 1; roundNo <= 100; ++roundNo)
	{
		g.save.cls = static_cast<Cls>((roundNo + roundNo / 3) % 3);
		g.startRun(roundNo % 3);
		fresh(g);
		check(g.p.cls == g.save.cls && g.run.door == roundNo % 3, "helt og dør");
		if (roundNo % 10 == 1) crowd(g);
		Input in{};
		in.attack = true;
		in.moveX = roundNo % 2 ? 1 : -1;
		g.tick(1./60, in);
		state(g);
		for (frame = 1; frame <= 100; ++frame)
		{
			g.step(Game::Beat);
			state(g);
		}
		sound(g, 1);
		// Avslutt direkte for å teste 100 overganger uten å spille hele tårnet.
		g.die();
		check(g.mode == Mode::End && g.save.stats.runs == roundNo, "runden telles én gang");
	}
	const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
	std::printf("ok   100 runder, 10 kamper med 100 fiender og 100 skudd, frø %u (%.2f s)\n", seed, seconds);
}
