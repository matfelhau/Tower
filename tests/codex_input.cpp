// Kjøres som play.cpp med -fno-access-control. Bruker bare tower.bin.
#include "TowerCore.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <random>
using namespace tower;

namespace {
constexpr u32 seed = 48001;
int trial = 0, frame = 0, errors = 0;
void check(bool ok, const char* what)
{
	if (ok) return;
	std::fprintf(stderr, "FEIL %s (frø %u, forsøk %d, bilde %d)\n", what, seed, trial, frame);
	std::exit(1);
}
void expect(bool ok, const char* what)
{
	if (!ok) { std::printf("FEIL %s (frø %u, forsøk %d)\n", what, seed, trial); ++errors; }
}
Input key(bool Input::*k)
{
	Input in;
	in.*k = true;
	return in;
}
void init(Game& g, const std::vector<u8>& data)
{
	check(g.init(data.data(), data.size(), seed), "tower.bin");
	g.resize(640, 360);
}
void place(Game& g, const Cell& c)
{
	g.p.safe = at(c.i, c.j);
	g.p.x = g.p.ox = c.i; g.p.z = g.p.oz = c.j; g.p.y = g.p.oy = c.h;
}
// Finn seks ledige ruter frem til en vegg. Samme bane i alle forsøk.
void lane(Game& g)
{
	g.startRun(0);
	g.foes.clear(); g.pots.clear();
	for (const Cell& c : g.F.cells)
	{
		if (!c.isFree() || !g.wallAt(c.i + 1, c.j)) continue;
		int n = 0;
		while (n < 6 && g.stand(c.i - n, c.j) && !g.wallAt(c.i - n, c.j)) ++n;
		if (n == 6) { place(g, c); return; }
	}
	check(false, "ingen testbane");
}
struct Result { double distance, dash, ready, time; int damage; };
Result measure(const std::vector<u8>& data, int fps, bool hitch)
{
	Game g;
	init(g, data);
	lane(g);
	const double end = g.p.x;
	Input walk;
	walk.moveX = 1; walk.moveY = -1;
	// Et hakk erstatter bildene i det første halve sekundet.
	auto play = [&](int seconds, auto input) {
		for (frame = 0; frame < seconds * fps;)
		{
			const bool slow = hitch && frame == 0;
			g.tick(slow ? .5 : 1. / fps, input(frame));
			frame += slow ? fps / 2 : 1;
		}
	};
	g.p.x -= 5;
	play(1, [&](int) { return walk; });
	const double distance = g.p.x - (end - 5);
	g.setHero(Cls::Warrior);
	g.p.x = end - 5; g.p.dir = Tau / 4;
	double ready = 0;
	play(2, [&](int f) {
		if (f && !ready && g.p.dcd <= 0) ready = double(f) / fps;
		Input in; in.dash = f == 0; return in;
	});
	const double dash = g.p.x - (end - 5);
	check(ready > 0 && dash > 2, "dash ble ikke utført");
	g.setHero(Cls::Warrior);
	g.p.x = end - 1;
	g.spawn(Foe::Gast, end, g.p.z);
	Actor& target = g.foes.front();
	target.hp = target.max = 1000;
	const double start = g.run.time;
	play(2, [&](int) { return key(&Input::attack); });
	const double time = g.run.time - start;
	std::printf("%d fps%s: vei %.3f, dash %.3f, klar %.3f s, skade %d, kamptid %.3f s\n",
		fps, hitch ? " + 500 ms" : "", distance, dash, ready, g.run.dealt, time);
	return {distance, dash, ready, time, g.run.dealt};
}

void walls(const std::vector<u8>& data)
{
	Game g;
	init(g, data);
	lane(g);
	const double wall = g.p.x + .5, z = g.p.z;
	g.p.x -= 1;
	g.spawn(Foe::Gast, wall - .7, z);
	g.foes.front().kx = 10;
	Shot s{}; s.life = 2; s.dmg = 1;
	g.shoot(wall - .7, z, Tau / 4, 14, s);
	for (frame = 0; frame < 20; ++frame)
	{
		Input in;
		in.moveX = 1; in.moveY = -1; in.dash = !frame;
		g.tick(frame % 3 ? 1./60 : .5, in);
		check(g.p.x < wall && g.cellAt(g.p.x, g.p.z), "helt gjennom vegg");
		check(!g.foes.empty() && g.foes.front().x < wall && g.cellAt(g.foes.front().x, g.foes.front().z), "fiende gjennom vegg");
		for (const Shot& q : g.shots) check(q.x < wall, "skudd gjennom vegg");
	}
	check(g.shots.empty(), "skudd ble stående");
}

// Finn veien hjem med tastene spilleren har, uten å nullstille spillet.
void home(Game& g)
{
	for (int i = 0; i < 150; ++i)
	{
		if (g.mode == Mode::Play && g.F.spec.hub && g.leaving < 0) return;
		Input in;
		if (g.mode == Mode::Play) in.pause = g.leaving < 0;
		else if (g.mode == Mode::Pause || g.mode == Mode::Menu || g.mode == Mode::End)
		{
			const char* goal = g.mode == Mode::Menu ? "Enter the tower" :
				g.mode == Mode::Pause && g.F.spec.hub ? "Resume" : "Return to the Hearth";
			if (!g.buttons.empty() && g.buttons.at(g.focus).label == goal) in.accept = true;
			else in.down = true;
		}
		else if (g.mode == Mode::Echoes) in.accept = true; // valget må tas, det kan ikke lukkes
		else in.back = true;
		g.tick(1./60, in);
		check(!g.quit, "uventet avslutning");
	}
	std::fprintf(stderr, "modus %d, hub %d, dør %d\n", int(g.mode), int(g.F.spec.hub), g.leaving);
	check(false, "kommer ikke hjem");
}
void keys(const std::vector<u8>& data)
{
	Game g;
	init(g, data);
	std::mt19937 rand(seed);
	constexpr bool Input::*buttons[] = {&Input::up, &Input::down, &Input::left, &Input::right,
		&Input::attack, &Input::dash, &Input::use, &Input::accept, &Input::back, &Input::pause,
		&Input::tabLeft, &Input::tabRight, &Input::zoom};
	// Tastene over, og de fem som åpner hver sin fane
	auto any = [&](Input& in) { const size_t k = rand() % (std::size(buttons) + in.open.size()); if (k < std::size(buttons)) in.*buttons[k] = true; else in.open[k - std::size(buttons)] = true; };
	auto tap = [&](bool Input::*k) { g.tick(1./60, key(k)); };
	g.startRun(0);
	Input space;
	space.attack = space.accept = true;
	g.tick(1./240, space);
	for (int i = 0; i < 8; ++i) g.tick(1./240, {});
	const int taps = g.save.stats.count["swings"];
	expect(taps == 1, "kort angrep ved 240 fps");
	g.startRun(0);
	g.tick(1./240, space);
	std::printf("240 fps: slag ved første bilde %d, ved neste simuleringstrinn %d\n",
		taps, g.save.stats.count["swings"] - taps);
	check(g.save.stats.count["swings"] == taps + 1, "kontrolltrykk ved neste trinn");
	g.startRun(0);
	tap(&Input::pause);
	check(g.mode == Mode::Pause, "P alene");
	tap(&Input::pause);
	check(g.mode == Mode::Play, "fortsett");
	Input both;
	both.pause = both.attack = both.accept = true; // P + Space
	g.tick(1./60, both);
	std::printf("P + Space: modus %d (Play=%d, Pause=%d)\n", int(g.mode), int(Mode::Play), int(Mode::Pause));
	expect(g.mode == Mode::Pause, "P + Space må pause");
	home(g);
	g.save.souls = 500;
	std::array<int, 15> visited{};
	for (trial = 0; trial < 75; ++trial)
	{
		const int scene = trial % 15;
		if (scene < 5)
		{
			g.showMenu();
			for (int i = 0; i < std::min(scene, 3); ++i) tap(&Input::down);
			if (scene) tap(&Input::accept);
			if (scene == 4) { for (int i = 0; i < 4; ++i) tap(&Input::down); tap(&Input::accept); }
		}
		else if (scene < 8)
		{
			g.enterHub();
			if (scene == 5)
			{
				for (int i : {1, -1, GridN, -GridN})
				{
					const Cell& c = g.F.cells.at(g.F.altar + i);
					if (c.isFree()) { place(g, c); break; }
				}
				tap(&Input::use);
				check(g.mode == Mode::Skills, "alter");
			}
			else
			{
				place(g, g.F.cells.at(g.F.doors[0].front));
				Input door = key(&Input::use);
				door.dash = scene == 7;
				g.tick(1./60, door);
				check(g.mode == Mode::Ask, "dørvalg");
				if (scene == 7) { tap(&Input::accept); check(g.leaving == 0, "dash og dør"); }
			}
		}
		else if (scene == 14) { g.enterHub(); g.openWindow(Mode::Builds); check(g.mode == Mode::Builds, "oppsettene"); }
		else if (scene == 13)
		{
			g.enterHub();
			g.save.gold = g.save.iron = g.save.souls = 5000;
			for (int i = 0; i < 12; ++i) g.save.gear.add(rollItem(g.luck, static_cast<Cls>(i % 3), i));
			for (int i : {1, -1, GridN, -GridN})
			{
				const Cell& c = g.F.cells.at((trial / 15 % 2 ? g.F.runes : g.F.anvil) + i);
				if (c.isFree()) { place(g, c); break; }
			}
			tap(&Input::use);
			check(g.mode == Mode::Forge, "smia");
		}
		else
		{
			g.startRun(0);
			if (scene == 8) tap(&Input::pause);
			if (scene == 9) { Input in; in.open[3] = true; g.tick(1./60, in); check(g.mode == Mode::Map, "kartet"); }
			if (scene == 12) { g.run.echoes = true; g.offer(static_cast<Gift>(trial / 15 % 3)); check(g.mode == Mode::Echoes, "valg av Echo"); }
			else if (scene >= 10)
			{
				g.p.inv = 0;
				check(g.hurt(g.p, g.p.hp, "test"), "dødelig treff");
				if (scene == 11) for (int i = 0; i < 110; ++i) g.tick(1./60, {});
			}
		}
		for (frame = 0; frame < 64; ++frame)
		{
			++visited.at(static_cast<size_t>(g.mode));
			Input in;
			any(in);
			if (rand() % 2) any(in);
			if (g.mode == Mode::Menu && !g.buttons.empty() && g.buttons.at(g.focus).label == "Quit")
				in.accept = false; // Avslutt er et bevisst valg uten vei tilbake.
			g.tick(rand() % 3 ? 1./60 : 1./240, in);
			check(!g.quit, "uventet Quit");
		}
		home(g);
	}
	for (int n : visited) check(n > 0, "manglende meny");
	std::puts("ok   4800 tilfeldige bilder, alle 15 tilstander og 75 returer til The Hearth");
}
}

int main()
{
	std::ifstream file("unreal/Content/Tower/tower.bin", std::ios::binary);
	const std::vector<u8> data{std::istreambuf_iterator<char>(file), {}};
	const auto base = measure(data, 60, false);
	check(base.damage > 0 && base.distance > 2, "referansekamp");
	for (int fps : {15, 30, 144, 240}) // et langt hakk tas ikke igjen med vilje, se #135
	{
		trial = fps;
		const auto r = measure(data, std::abs(fps), fps < 0);
		expect(std::abs(r.time - base.time) < .08 && std::abs(r.distance - base.distance) < .2
			&& std::abs(r.dash - base.dash) < .1 && std::abs(r.ready - base.ready) < .08
			&& std::abs(r.damage - base.damage) <= 1, "ulikt kampforløp");
	}
	trial = 0;
	walls(data);
	keys(data);
	return errors ? 1 : 0;
}
