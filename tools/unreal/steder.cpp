// Tar bildene av stedene til Places i journalen, rett fra spillet. Kjøres av steder.py.
#include "TowerCore.h"
#include <fstream>
#include <iterator>
using namespace tower;

/** Stedet, frøet, og hvor mange fliser innover i rommet kameraet står. */
struct View { Theme theme; u32 seed; double in; };

int main(int, char** v)
{
	std::ifstream f("unreal/Content/Tower/tower.bin", std::ios::binary);
	const std::vector<u8> d{std::istreambuf_iterator<char>(f), {}};
	const View Views[] = {{Theme::Krypt, 51, 0}, {Theme::Druknet, 52, 0}, {Theme::Kapell, 43, 0}, {Theme::Galleri, 24, 0}, {Theme::Klokke, 5, 10}, {Theme::Celler, 36, 0}, {Theme::Koret, 5, 11}, {Theme::Hoffet, 5, 4}};
	for (const View& s : Views)
	{
		Game g;
		if (!g.init(d.data(), d.size(), 3)) return 1;
		g.resize(1920, 1080);
		FloorSpec q; q.theme = s.theme; q.goal = themeDef(s.theme).boss ? Goal::Boss : Goal::Sjeler; if (s.theme == Theme::Koret) q.boss = Foe::Kormester; if (s.theme == Theme::Hoffet) { q.boss = Foe::Dronning; q.rules = {Rule::Tidevann}; } q.seed = s.seed; q.depth = 2;
		Run r; r.lab = true; r.plan = {q};
		g.begin(r);
		const double x = g.p.x - s.in, z = g.p.z - s.in;
		for (int i = 0; i < 80; i++) { if (s.theme != Theme::Hoffet) g.foes.clear(); g.p.x = x; g.p.z = z; g.tick(1 / 60., Input()); }
		std::ofstream o(std::string(v[1]) + "/" + themeDef(s.theme).id + ".bin", std::ios::binary);
		o << g.R.VW << " " << g.R.VH << "\n";
		for (const u32 c : g.R.FB) for (int k = 0; k < 24; k += 8) o.put(static_cast<char>(c >> k & 255));
	}
}
