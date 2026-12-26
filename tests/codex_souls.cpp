// Kjøres med -fno-access-control, som play.cpp. All lagring skjer i minnet.
#include "TowerCore.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <random>
using namespace tower;

static void sequence(const std::vector<u8>& data, unsigned seed)
{
	Game g;
	std::mt19937 rng(seed);
	int step = 0, earned = 0, spent = 0;
	std::array<bool, TalentCount> owned{};
	auto check = [&](bool ok, const char* what) {
		if (ok) return;
		std::fprintf(stderr, "FEIL %s (seed=%u steg=%d tjent=%d brukt=%d saldo=%d)\n",
			what, seed, step, earned, spent, g.save.souls);
		std::exit(1);
	};
	check(g.init(data.data(), data.size(), seed), "tower.bin");
	const Cls hero = static_cast<Cls>(seed % 3);
	g.save.cls = hero;
	g.enterHub();
	const std::vector<TalentDef>& D = talentDefs(hero);
	const auto tree = [&]() -> Talents& { return g.save.tree(hero); };
	// Summen regnes ut her på nytt, så spillet ikke retter sin egen prøve
	auto sum = [&](Stat s) { int n = 0; for (int i = 0; i < TalentCount; ++i) if (owned[i] && D[i].stat == s) n += D[i].amount; return n; };
	auto verify = [&](int pending = 0) {
		check(g.save.souls >= 0 && g.save.souls + spent + pending == earned, "saldo");
		for (int c = 0; c < 3; ++c) if (static_cast<Cls>(c) != hero) check(!g.save.trees[c].spent(), "de andre heltene");
		for (int i = 0; i < TalentCount; ++i)
			check(tree().has(i) == owned[i], D[i].id);
		for (int k = 1; k < static_cast<int>(Stat::Count); ++k) check(g.stat(g.p, static_cast<Stat>(k)) == sum(static_cast<Stat>(k)), "virkning");
		check(g.p.cls == hero && g.p.max == classDef(hero).hp + sum(Stat::Hearts), "hjerter");
		check(std::fabs(g.reach(g.p) - (1 + sum(Stat::Reach) / 100.)) < 1e-9, "rekkevidde");
		Save copy;
		copy.read(g.save.write());
		check(copy.souls == earned - spent && copy.write() == g.save.write(), "lagret saldo og ferdigheter");
	};
	auto reload = [&] {
		const auto bytes = g.save.write();
		g.save = Save{};
		g.save.read(bytes);
		g.enterHub();
		verify();
	};
	auto button = [&](const char* label) {
		if (g.mode == Mode::Skills) g.window(); else g.layout();
		for (const auto& b : g.buttons) if (b.label == label) return b.id;
		check(false, label);
		return -1;
	};
	auto buy = [&](int i) {
		g.openWindow(Mode::Skills);
		const int price = D[i].cost;
		if (!owned[i] && (D[i].need[0] < 0 || owned[D[i].need[0]] || (D[i].need[1] >= 0 && owned[D[i].need[1]])) && earned - spent >= price)
		{
			owned[i] = true;
			spent += price;
		}
		g.learn(i);
		verify();
	};
	auto forget = [&] {
		g.openWindow(Mode::Skills);
		const int id = button("Forget all");
		owned.fill(false);
		spent = 0;
		g.press(id);
		verify();
		g.press(id); // samme hendelse en gang til, selv om knappen nå er skjult
		verify();
	};
	auto run = [&](int n, int end) {
		g.startRun(rng() % 3);
		verify();
		for (int i = 0; i < n; ++i) g.souls.push_back({g.p.x, g.p.z, 0, false, false});
		g.tick(1./60, Input{});
		earned += n;
		check(g.run.souls == n, "oppsamling");
		verify(n);
		if (end == 0) { reload(); return; }
		if (end == 1) g.die();
		else if (end == 2) g.finish(true);
		else g.mode = Mode::Pause;
		g.press(button("Return to the Hearth"));
		check(g.F.spec.hub, "The Hearth");
		verify();
	};
	buy(0); // tom saldo
	run(D[0].cost, 1);
	buy(0); // akkurat nok
	run(800, 2);
	buy(0); // allerede eid
	buy(3); // mangler forgjenger, har råd
	for (int i = 0; i < TalentCount; ++i) buy(i);
	reload();
	run(0, 3);
	forget();
	for (step = 1; step <= 500; ++step)
	{
		const unsigned action = rng() % 20;
		if (action < 14) buy(rng() % TalentCount);
		else if (action == 14 && spent) forget();
		else if (action < 17) reload();
		else
		{
			const int n = rng() % 48;
			run(n, rng() % 4);
		}
	}
}

/** Frøene kan deles på flere kjøringer: codex_souls <første> <siste>. */
int main(int c, char** v)
{
	std::ifstream f("unreal/Content/Tower/tower.bin", std::ios::binary);
	const std::vector<u8> data{std::istreambuf_iterator<char>(f), {}};
	const int first = c > 2 ? std::atoi(v[1]) : 1, last = c > 2 ? std::atoi(v[2]) : 12;
	for (int seed = first; seed <= last; ++seed) sequence(data, static_cast<unsigned>(seed));
	std::printf("ok   %d x 500 handlinger med sjeler og ferdigheter\n", last - first + 1);
}
