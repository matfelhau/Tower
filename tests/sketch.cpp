// Skisser av vinduene med spillets egen tegnemotor.
#define private public
#include "TowerCore.h"
#undef private
#include <fstream>
#include <cstdio>
using namespace tower;
static std::vector<u8> bytes(const char* p) { std::ifstream f(p, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }
static void ppm(const Game& g, const std::string& p)
{
	const int s = g.scale(), u = g.uiScale(), W = std::min((g.R.VW - 1) * s, g.U.W * u), H = std::min((g.R.VH - 1) * s, g.U.H * u);
	std::ofstream o(p, std::ios::binary); o << "P6 " << W << " " << H << " 255\n";
	const auto& h = g.R.hero; const int ox = rnd(g.R.subX * s), oy = rnd(g.R.subY * s), hx = rnd((h.x + h.dx - g.R.subX) * s), hy = rnd((h.y + h.dy - g.R.subY) * s);
	for (int y = 0; y < H; y++) for (int x = 0; x < W; x++)
	{
		u32 c = g.R.FB[static_cast<size_t>(std::min(g.R.VH - 1, (y + oy) / s) * g.R.VW + std::min(g.R.VW - 1, (x + ox) / s))];
		if (x >= hx && y >= hy && x < hx + h.w * s && y < hy + h.h * s) if (const u32 q = h.px[static_cast<size_t>((y - hy) / s * h.w + (x - hx) / s)]) c = q;
		const u32 a = g.U.px[static_cast<size_t>(y / u * g.U.W + x / u)], k = a >> 24;
		char q[3]; for (int i = 0; i < 3; i++) q[i] = static_cast<char>(((a >> i * 8 & 255) * k + (c >> i * 8 & 255) * (255 - k)) / 255);
		o.write(q, 3);
	}
}
int main(int, char** v)
{
	const std::string d = v[1];
	Game g; const auto b = bytes("unreal/Content/Tower/tower.bin");
	Save& s = g.save;
	s.souls = 173; s.stats.runs = 34; s.stats.wins = 11; s.stats.time = 15321; s.stats.byClass = {{"warrior", 19}, {"hunter", 9}, {"wizard", 6}};
	s.stats.kills = {{"skjelett", 812}, {"bueskytter", 233}, {"gast", 190}, {"skalle", 301}, {"druknet", 120}, {"gravvakt", 41}, {"vokter", 11}};
	s.stats.count = {{"damage", 5120}, {"swings", 4120}, {"arrows", 911}, {"bolts", 620}, {"hits taken", 288}, {"souls", 1711}, {"candles", 96}, {"broken", 340}, {"dashes", 1502}, {"steps", 21450}};
	s.stats.deaths = {{"Drowned One", 9}, {"Bell Ringer", 4}};
	for (int i = 0; i < 14; i++) s.stats.log.push_back(std::string(i % 3 ? "warrior" : "hunter") + " door " + std::to_string(i % 2) + " seed 123 loop 1 floor " + std::to_string(i % 4 + 1) + " krypt " + std::to_string(2 + i % 4) + ":3" + std::to_string(i % 10) + " kills " + std::to_string(30 + i * 7) + " damage 90 souls 40 " + (i % 4 == 1 ? "victory" : "Drowned One"));
	s.skills = {"heart", "boneshield", "skin1", "keen", "reap", "crush", "edge", "reach", "slam", "foot"}; s.cleared = {"steps"}; s.refresh(); s.slots = {{0, 2, 3}};
	if (!g.init(b.data(), b.size(), 3)) return 1;
	g.resize(1280, 720);
	auto play = [&](int n, Input in = Input()) { for (int i = 0; i < n; i++) g.tick(1 / 60., in); };
	auto shot = [&](const char* n) { ppm(g, d + "/" + n + ".ppm"); };
	Input m; m.hasMouse = m.mouseMoved = true; m.mouseX = .93; m.mouseY = .7;
	g.enterHub(); play(90, m); shot("hub");
	g.open_(Mode::Talents); play(3, m); shot("talenter");
	g.picked = skillIndex("fire"); g.moved = true; play(60, m); shot("talenter2");
	g.open_(Mode::Records); play(3, m); shot("rekorder"); g.page = 1; play(3, m); shot("fiender"); g.page = 2; play(3, m); shot("runder");
	g.open_(Mode::Settings); play(3, m); shot("lyd"); g.page = 1; play(2, m); shot("skjerm"); g.page = 2; play(2, m); shot("kontroller");
	g.mode = Mode::Play; g.startRun(1); g.p.inv = 1e9; play(260, m);
	for (size_t k = 0; k < 3; k++) { const Room& q = g.F.rooms[k]; for (int a = -4; a < 5; a++) if (const Cell* c = g.cellAt(q.cx + a, q.cz + 1)) if (c->isFree()) { g.p.x = c->i; g.p.z = c->j; play(2, m); } }
	play(60, m); shot("spill"); g.open_(Mode::Map); play(2, m); shot("kart");
	g.showMenu(); play(3, m); shot("meny");
}
