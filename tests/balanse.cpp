// Måler vanskelighetsgraden med en bot. Boten er ikke et menneske: den ser alle angrep i det de starter, siden den leser tilstanden
// og ikke bildet. Tallene er bare nyttige for å sammenligne utgaver, helter og dører, ikke for å si hvor vanskelig spillet føles.
//   balanse <warrior|wizard|hunter> <dør 1-3> <ingen|alle ferdigheter> <antall runder> [farlig]
// Boten går den trygge veien når det er to dører, eller den farlige hvis det er bedt om.
// Kjør tests/balanse.sh for hele tabellen. Bygges med -fno-access-control.
#include "Bot.h"
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace tower;

int main(int c, char** v)
{
	if (c < 5) { std::puts("balanse <helt> <dør> <ingen|alle|antall sjeler> <runder>"); return 2; }
	const std::string hero = v[1], skills = v[3];
	const int door = std::atoi(v[2]) - 1, runs = std::atoi(v[4]);
	std::ifstream f("unreal/Content/Tower/tower.bin", std::ios::binary);
	const std::vector<u8> d{std::istreambuf_iterator<char>(f), {}};
	Game g;
	if (!g.init(d.data(), d.size(), 3) || door < 0 || door > 2 || runs < 1) return 1;
	g.useBot = true;
	int wins = 0, floors = 0, hits = 0, souls = 0, stuck = 0; double time = 0; std::map<std::string, int> cause;
	for (int n = 0; n < runs; n++)
	{
		g.save = Save(); g.save.cls = hero == "wizard" ? Cls::Wizard : hero == "hunter" ? Cls::Hunter : Cls::Warrior;
		if (skills == "alle") for (int i = 0; i < TalentCount; i++) g.save.tree(g.save.cls).add(g.save.cls, i);
		else if (const int budget = std::atoi(skills.c_str()))
		{
			// Så mange sjeler, brukt på tilfeldige kjøp
			Rng buy(static_cast<u32>(n) + 77); g.save.souls = budget;
			for (int i = 0; i < 4000; i++) g.save.learn(g.save.cls, buy.range(0, TalentCount - 1));
		}
		g.rng = Rng(static_cast<u32>(n) * 7919u + 1); // samme runder i alle utgaver så lenge spillet trekker likt
		g.startRun(door);
		Bot b{g, Rng(static_cast<u32>(n) + 5), {}};
		for (int t = 0; g.mode == Mode::Play && t < 900 * 30; t++) { if (c > 5 && g.F.doors.size() == 2) g.F.gate = g.F.doors[1].front; b.act(); g.step(1 / 30.); }
		wins += g.mode == Mode::End && g.won; stuck += g.mode != Mode::End;
		floors += g.run.i + 1; time += g.run.time; hits += g.save.stats.count["hits taken"]; souls += g.run.souls;
		if (g.mode == Mode::End && !g.won) cause[g.cause]++;
	}
	std::vector<std::pair<int, std::string>> l;
	for (const auto& q : cause) l.push_back({-q.second, q.first});
	std::sort(l.begin(), l.end());
	std::string why;
	for (size_t i = 0; i < l.size() && i < 3; i++) why += (i ? ", " : "") + l[i].second + " " + std::to_string(-l[i].first);
	std::printf("| %d | %s | %s | %d %% | %.1f av %d | %.1f | %.1f | %d:%02d | %s |%s\n", door + 1, hero.c_str(), skills.c_str(), rnd(100. * wins / runs), static_cast<double>(floors) / runs, static_cast<int>(planDoor(doorDefs()[static_cast<size_t>(door)], 1).size()), static_cast<double>(hits) / runs, static_cast<double>(souls) / runs, fl(time / runs) / 60, fl(time / runs) % 60, why.empty() ? "-" : why.c_str(), stuck ? (" boten kom ikke videre: " + std::to_string(stuck)).c_str() : "");
	return 0;
}
