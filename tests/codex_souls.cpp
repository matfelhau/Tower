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
	std::array<bool, SkillCount> owned{};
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
	auto has = [&](Skill s) { return owned[static_cast<int>(s)]; };
	auto verify = [&](int pending = 0) {
		check(g.save.souls >= 0 && g.save.souls + spent + pending == earned, "saldo");
		check(g.save.skills.size() == static_cast<size_t>(std::count(owned.begin(), owned.end(), true)), "antall");
		for (int i = 0; i < SkillCount; ++i)
			check(g.skill(static_cast<Skill>(i)) == owned[i], skillDef(i).id);
		check(g.p.cls == hero && g.p.max == classDef(hero).hp + has(Skill::Hjerte) + has(Skill::Ribbein), "hjerter");
		check(g.reach() == (has(Skill::Rekke) ? 1.2 : 1.), "rekkevidde");
		Save copy;
		copy.read(g.save.write());
		check(copy.souls == earned - spent && copy.skills == g.save.skills, "lagret saldo og ferdigheter");
	};
	auto reload = [&] {
		const auto bytes = g.save.write();
		g.save = Save{};
		g.save.read(bytes);
		g.enterHub();
		verify();
	};
	auto button = [&](const char* label) {
		g.layout();
		for (const auto& b : g.buttons) if (b.label == label) return b.id;
		check(false, label);
		return -1;
	};
	auto buy = [&](int i) {
		g.mode = Mode::Skills;
		const int price = skillDef(i).cost;
		if (!owned[i] && (i % BranchSize == 0 || owned[i-1]) && earned - spent >= price)
		{
			owned[i] = true;
			spent += price;
		}
		g.learn(i);
		verify();
	};
	auto forget = [&] {
		g.mode = Mode::Skills;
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
	run(skillDef(0).cost, 1);
	buy(0); // akkurat nok
	run(800, 2);
	buy(0); // allerede eid
	buy(3); // mangler forgjenger, har råd
	for (int i = 0; i < SkillCount; ++i) buy(i);
	reload();
	run(0, 3);
	forget();
	for (step = 1; step <= 500; ++step)
	{
		const unsigned action = rng() % 20;
		if (action < 14) buy(rng() % SkillCount);
		else if (action == 14 && spent) forget();
		else if (action < 17) reload();
		else
		{
			const int n = rng() % 48;
			run(n, rng() % 4);
		}
	}
}

int main()
{
	std::ifstream f("unreal/Content/Tower/tower.bin", std::ios::binary);
	const std::vector<u8> data{std::istreambuf_iterator<char>(f), {}};
	for (unsigned seed = 1; seed <= 12; ++seed) sequence(data, seed);
	std::puts("ok   12 x 500 handlinger med sjeler og ferdigheter");
}
