// Skadede lagringer: 6144 tilfeldig endrede og de fem grensene fra sak 154 til 158. Skrevet av Codex (PR 159). Bare lagringer i minnet.
#include "TowerCore.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <random>
#include <sstream>
using namespace tower;

namespace {
constexpr u32 seed = 116026;
int failures = 0;
void check(bool ok, const char* name, int sample, long long value = 0)
{
	if (ok) return;
	if (++failures <= 20)
		std::printf("FEIL %s (frø %u, prøve %d, verdi %lld)\n", name, seed, sample, value);
}

bool validStats(const Stats& s)
{
	if (s.runs < 0 || s.wins < 0 || s.best < 0 || !std::isfinite(s.time) || s.time < 0) return false;
	for (const auto* counters : {&s.kills, &s.deaths, &s.byClass, &s.count})
		for (const auto& entry : *counters) if (entry.second < 0) return false;
	return true;
}

void limits()
{
	Save stats;
	stats.read("runs=-1\nwins=-2\nbest=-3\ntime=-4\nkill=-5 gast\nslain=-6 Ghoul\nplayed=-7 hunter\ncount=-8 steps\n");
	check(validStats(stats.stats), "negative tellere", -1, stats.stats.runs);

	Save old;
	old.read("version=5\nsouls=2147483647\nskill=1 heart\n");
	check(old.souls >= 0, "refusjon av gammel ferdighet", -2, old.souls);

	Save hero;
	hero.read("version=6\nsouls=10\ntalent=2147483647 warrior heart\n");
	hero.forget(Cls::Warrior);
	check(hero.souls >= 0, "Forget all", -3, hero.souls);

	Save round;
	round.read("souls=9999999999999999999999\n");
	round.pending = 1;
	const auto saved = round.write();
	Save restored;
	restored.read(saved);
	std::printf("Saldo før lagring %d, én ny sjel, etter innlesing %d\n", round.souls, restored.souls);
	check(saved.find("\nsouls=-") == std::string::npos && restored.souls >= round.souls,
		"sjeler ved lagring midt i runden", -4, restored.souls);

	std::string future = "version=99\n";
	for (int i = 0; i < 5001; ++i) future += "future=" + std::to_string(i) + "\n";
	Save newer;
	newer.read(future);
	const auto output = newer.write();
	int kept = 0;
	std::istringstream lines(output);
	for (std::string line; std::getline(lines, line);)
		if (line.find("future=") == 0) ++kept;
	check(kept == 5001 && output.find("\nfuture=5000\n") != std::string::npos,
		"ukjente felt i stor lagring", -5, kept);
}

// Start hele kjernen på et utvalg. Resten deler grafikken og menykartet,
// men får et tomt Save-objekt og bygger helten fra lagringen på nytt.
void boot(const std::vector<u8>& art, const std::string& input, int sample)
{
	Game g;
	g.save.read(input);
	if (!g.init(art.data(), art.size(), seed)) { check(false, "tower.bin", sample); return; }
	g.tick(1./60, {});
	check(g.mode == Mode::Menu && g.p.hp > 0, "startmeny", sample);
	Input enter;
	enter.accept = true;
	g.tick(1./60, enter);
	check(g.mode == Mode::Play && g.F.spec.hub && g.p.hp > 0, "The Hearth", sample);
}

void corpus(const std::vector<u8>& art)
{
	Game g;
	if (!g.init(art.data(), art.size(), seed)) { check(false, "tower.bin", 0); return; }
	g.resize(640, 360);
	std::mt19937 rng(seed);
	const std::string base = "version=6\nclass=1\nvolume=85\nsouls=203\ntalent=8 warrior heart\n"
		"cleared=1 steps\nghostdoor=1\nghost=2 1\nruns=7\nwins=3\nbest=4\ntime=120\n"
		"kill=4 gast\nslain=2 Ghoul\nplayed=2 warrior\ncount=32 steps\nlog=door 1\n";
	const std::string unknown = "gear=1 silver ring\ntalent=9 monk sun\nslot=1 monk sun\nfuture=a=b\n";
	const std::string changes = "0123456789=-\n\r abcdefghijklmnopqrstuvwxyz";
	for (int i = 0; i < 6144; ++i)
	{
		std::string input;
		switch (i % 3)
		{
		case 0:
			input = base.substr(0, (i / 3) % (base.size() + 1));
			if (i >= 3 && !input.empty()) input[rng() % input.size()] = changes[rng() % changes.size()];
			break;
		case 1:
			input = base;
			for (unsigned n = 1 + rng() % 12; n; --n)
			{
				const auto pos = rng() % input.size();
				const char ch = changes[rng() % changes.size()];
				switch (rng() % 3)
				{
				case 0: input.erase(pos, 1); break;
				case 1: input.insert(pos, 1, ch); break;
				default: input[pos] = ch;
				}
			}
			break;
		default:
			input = "class=" + std::string(80, '9') + "\nsouls=" + std::to_string(rng())
				+ "\ncount=" + std::to_string(rng()) + " steps\n";
			for (unsigned n = rng() % 96; n; --n) input += static_cast<char>(rng() % 256);
		}
		if (i < 3 || i == 6143) boot(art, input, i);
		// Avslutt den skadede linjen før de kjente kontrollfeltene legges til.
		input += "\nversion=99\n" + unknown;
		g.save = Save{};
		g.save.read(input);
		const Save& s = g.save;
		if (static_cast<unsigned>(s.cls) >= 3) { check(false, "ukjent helt", i); continue; }
		g.volumes();
		g.setHero(s.cls);
		g.ui(1./60);
		check(g.mode == Mode::Menu && !g.buttons.empty(), "meny", i);
		check(g.p.hp > 0 && g.p.hp == g.p.max && g.p.cls == s.cls, "helt", i);
		check(s.souls >= 0, "negativ saldo", i, s.souls);
		check(validStats(s.stats), "negativ statistikk", i);
		const std::string output = s.write();
		check(output.find("version=99\n") == 0 && output.find(unknown) != std::string::npos, "ukjente felt", i);
		Save copy;
		copy.read(output);
		check(copy.souls == s.souls, "saldo etter ny innlesing", i, copy.souls);
		check(validStats(copy.stats), "negativ statistikk etter ny innlesing", i);
	}
}
}

int main()
{
	const auto start = std::chrono::steady_clock::now();
	std::ifstream f("unreal/Content/Tower/tower.bin", std::ios::binary);
	const std::vector<u8> art{std::istreambuf_iterator<char>(f), {}};
	limits();
	corpus(art);
	const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
	std::printf("Frø %u, 6144 lagringer og 5 grensetester, %d feil (%.2f s)\n", seed, failures, seconds);
	return failures ? 1 : 0;
}
