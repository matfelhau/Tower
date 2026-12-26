// Alle kombinasjoner av rom, møblering og retning. Trenger ingen grafikk eller lyd.
#include "TowerCore.h"
#include <chrono>
#include <cstdio>
#include <functional>
#include <set>
#include <thread>
using namespace tower;

namespace {
constexpr int batches = 420, workers = 4;
constexpr double minDistance = 4.; // mer enn én vanlig dash (3,3 ruter)
using Variant = std::array<int, 3>;
struct Results
{
	std::set<Variant> seen;
	int floors = 0, errors = 0;
	double nearest = 1e9;
};

void inspect(Floor f, u32 seed, const char* door, int level, Results& out)
{
	++out.floors;
	auto fail = [&](const char* what, int n) {
		if (++out.errors <= 5)
			std::printf("FEIL %s, dør %s, frø %u, etasje %d, etasjefrø %u, rute %d\n",
				what, door, seed, level, f.spec.seed, n);
	};
	if (f.blocked) fail("møblering måtte fjernes", f.start);
	else for (const Room& r : f.rooms) out.seen.insert({r.def, r.set, r.turn});
	auto valid = [&](int n) { return n >= 0 && static_cast<size_t>(n) < f.cells.size(); };
	if (!valid(f.start) || !f.cells[f.start].isFree()) { fail("start", f.start); return; }
	auto dist = flood(f.cells, f.start);
	auto reached = [&](int n) { return valid(n) && dist[n] >= 0; };
	auto beside = [&](int n) {
		if (!valid(n)) return false;
		const int x = n / GridN, z = n % GridN;
		return reached(at(x - 1, z)) || reached(at(x + 1, z)) ||
			reached(at(x, z - 1)) || reached(at(x, z + 1));
	};
	// En spak bak sitt eget gitter skal ikke gi en falsk vei ut.
	std::vector<bool> pulled(f.bars.size());
	for (;;)
	{
		bool changed = false;
		for (size_t i = 0; i < f.bars.size(); ++i)
		{
			const Bars& b = f.bars[i];
			if (pulled[i] || !beside(b.lever)) continue;
			pulled[i] = true;
			changed = true;
			for (int n : b.tiles)
			{
				if (!valid(n)) { fail("gitter", n); return; }
				f.cells[n].solid = false;
			}
		}
		if (!changed) break;
		dist = flood(f.cells, f.start);
	}
	for (size_t i = 0; i < pulled.size(); ++i) if (!pulled[i]) fail("spak", f.bars[i].lever);
	auto accessible = [&](int n, const char* what) {
		if (!valid(n) || !f.cells[n].used || !(reached(n) || beside(n))) fail(what, n);
	};
	for (const FoeSpawn& enemy : f.foes)
	{
		const int n = enemy.cell;
		if (!reached(n)) { fail("fiende", n); continue; }
		const double d = hyp(n / GridN - f.start / GridN, n % GridN - f.start % GridN);
		out.nearest = std::min(out.nearest, d);
		if (d < minDistance) fail("fiende nær start", n);
	}
	for (const Cage& c : f.cages) accessible(c.spot, "innhold i celle");
	for (int n : f.lights) accessible(n, "lys");
	for (const Pot& p : f.pots) if (p.kind >= 3) accessible(at(rnd(p.x), rnd(p.z)), "kiste");
	if (f.horde >= 0) accessible(at(rnd(f.prize.x), rnd(f.prize.z)), "Horde-kiste");
	if (!f.theme().boss && (f.doors.empty() || !reached(f.gate))) fail("utgang", f.gate);
	for (const Doorway& d : f.doors) if (!reached(d.front)) fail("dør", d.front);
}

void run(int worker, Results& out)
{
	for (int i = worker; i < batches; i += workers)
	{
		const u32 seed = 117001u + i * 7919u;
		for (const DoorDef& door : doorDefs())
		{
			int level = 0;
			for (const FloorSpec& spec : planDoor(door, seed))
				inspect(buildFloor(spec), seed, door.id, ++level, out);
		}
	}
}
}

int main()
{
	const auto start = std::chrono::steady_clock::now();
	std::array<Results, workers> results;
	std::array<std::thread, workers> threads;
	for (int i = 0; i < workers; ++i) threads[i] = std::thread(run, i, std::ref(results[i]));
	for (auto& t : threads) t.join();
	Results all;
	for (const auto& r : results)
	{
		all.floors += r.floors;
		all.errors += r.errors;
		all.nearest = std::min(all.nearest, r.nearest);
		all.seen.insert(r.seen.begin(), r.seen.end());
	}
	const auto& defs = roomDefs();
	int expected = 0;
	for (size_t i = 0; i < defs.size(); ++i)
	{
		const RoomDef& d = defs[i];
		for (int s = 0; s < static_cast<int>(d.sets.size()); ++s)
			for (int t = 0; t < 8; ++t)
			{
				if (d.turn == TurnMirror && t > 1) continue;
				if (d.turn == TurnSwap && t != 0 && t != 4) continue;
				++expected;
				if (all.seen.erase({static_cast<int>(i), s, t})) continue;
				std::printf("FEIL mangler %s, møblering %d, retning %d (frø 117001 + 7919*i)\n", d.name, s, t);
				++all.errors;
			}
	}
	for (const auto& v : all.seen)
	{
		std::printf("FEIL ukjent romvariant %d/%d/%d\n", v[0], v[1], v[2]);
		++all.errors;
	}
	const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
	std::printf("%d etasjer, %zu kart, %d forventede kombinasjoner, minste avstand %.2f, %d feil (%.2f s)\n",
		all.floors, defs.size(), expected, all.nearest, all.errors, seconds);
	return all.errors ? 1 : 0;
}
