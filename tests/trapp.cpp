// En bot klatrer i The Endless Stair, tar alle handler og velger tilfeldige Echoes. Bygges med -fno-access-control.
//   trapp <helt> <etasjer> [frø]          udødelig: kommer den så høyt uten å stå fast, og hvor lang tid tar det dyreste bildet?
//   trapp <helt> spill <runder> [sjeler]  dødelig: hvor høyt kommer den? Sjelene er brukt på tilfeldige talenter.
#include "Bot.h"
#include "Ui.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>

namespace
{
/** Velger som en spiller som er litt grådig. */
void take(Game& g, Rng& q)
{
	if (g.gift == Gift::Three) g.press(TakeAll);
	else if (g.gift == Gift::Bargain) g.press(Strike);
	else g.press(FirstEcho + q.range(0, 2));
}
}

int main(int c, char** v)
{
	if (c < 3) { std::puts("trapp <helt> <etasjer> [frø]  |  trapp <helt> spill <runder> [sjeler]"); return 2; }
	const std::string hero = v[1]; const bool real = std::string(v[2]) == "spill";
	const Cls cls = hero == "wizard" ? Cls::Wizard : hero == "hunter" ? Cls::Hunter : Cls::Warrior;
	std::ifstream f("unreal/Content/Tower/tower.bin", std::ios::binary);
	const std::vector<u8> d{std::istreambuf_iterator<char>(f), {}};
	Game g;
	if (!g.init(d.data(), d.size(), 3)) return 1;
	g.useBot = true; g.resize(1920, 1080);
	const int door = static_cast<int>(doorDefs().size()) - 1, runs = real ? std::atoi(v[3]) : 1, goal = real ? 1000 : std::atoi(v[2]);
	const u32 seed = !real && c > 3 ? static_cast<u32>(std::atoi(v[3])) : 5;
	std::vector<int> reached; double minutes = 0; bool stuck = false;
	for (int n = 0; n < runs; n++)
	{
		g.save = Save(); g.save.cls = cls;
		if (real && c > 4) { Rng buy(static_cast<u32>(n) + 77); g.save.souls = std::atoi(v[4]); for (int i = 0; i < 4000; i++) g.save.learn(cls, buy.range(0, TalentCount - 1)); }
		g.rng = Rng(seed + static_cast<u32>(n) * 7919u);
		g.begin(g.runFor(door, seed + static_cast<u32>(n) * 104729u));
		Bot b{g, Rng(static_cast<u32>(n) + 5), {}}; Rng pick(static_cast<u32>(n) + 9);
		int at_ = 0; size_t foes = 0, shots = 0; double worst = 0; int worstAt = 0;
		for (int t = 0; g.run.i < goal && g.mode != Mode::End; t++)
		{
			if (g.mode == Mode::Echoes) { take(g, pick); continue; }
			if (g.run.i != at_) { at_ = g.run.i; t = 0; }
			if (t > 600 * 30) { std::printf("FEIL  %s sitter fast i etasje %d: %s, mål %d, %d av %d\n", hero.c_str(), at_ + 1, g.F.theme().id, static_cast<int>(g.F.spec.goal), g.got, g.F.need); stuck = true; break; }
			if (!real) g.p.inv = 9;
			b.act();
			const auto a = std::chrono::steady_clock::now();
			g.step(1 / 30.);
			if (!real && t % 10 == 0) { g.draw(1 / 30.); if (const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count(); ms > worst && t > 30) { worst = ms; worstAt = at_ + 1; } }
			foes = std::max(foes, g.foes.size()); shots = std::max(shots, g.shots.size());
		}
		reached.push_back(g.run.i + 1); minutes += g.run.time / 60;
		if (!real) { int e = 0; for (const int q : g.run.echo) e += q; std::printf("%s %s: etasje %d, %d Echoes, %d fiender og %d skudd på det meste, dyreste bilde %.1f ms (etasje %d), %d:%02d i spillet\n", stuck ? "FEIL " : "ok   ", hero.c_str(), g.run.i + 1, e, static_cast<int>(foes), static_cast<int>(shots), worst, worstAt, fl(g.run.time) / 60, fl(g.run.time) % 60); }
	}
	if (real) { std::sort(reached.begin(), reached.end()); std::printf("%s: etasje %d i midten, %d til %d, %.1f minutter i snitt\n", hero.c_str(), reached[reached.size() / 2], reached.front(), reached.back(), minutes / runs); }
	return stuck;
}
