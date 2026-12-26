// Tester gear på figuren (Core/Look.h): at alle lagene finnes, at de kan legges sammen, og at en helt uten gear ser ut som før. Bygges og kjøres av tests/kjor.sh.
// look <mappe> lagrer også arkene som rå filer, så tools/pixel/gear_check.py kan se på dem.
#include "Look.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace tower;

static int failed = 0;
static void expect(bool ok, const char* what) { std::printf("%s %s\n", ok ? "ok   " : "FEIL ", what); failed += !ok; }
static std::vector<u8> bytes(const char* p) { std::ifstream f(p, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }
static bool sound(const Sheet& s, const Sheet& base)
{
	bool ok = s.f.size() == base.f.size() && s.a.size() == base.a.size() && s.r.size() == static_cast<size_t>(s.W) * static_cast<size_t>(s.H) && s.g.size() == s.r.size() && s.b.size() == s.r.size();
	for (const Frame& f : s.f) ok &= f.x >= 0 && f.y >= 0 && f.w > 0 && f.h > 0 && f.x + f.w <= s.W && f.y + f.h <= s.H;
	return ok;
}
/** Hvor mange prosent av figurens piksler som har et annet materiale enn i dagens ark. Konturene telles ikke, for hvert lag har sine egne. */
static double unlike(const Sheet& a, const Sheet& b)
{
	const auto at = [](const Sheet& s, size_t k, int x, int y) { const Frame& f = s.f[k]; x -= f.ox; y -= f.oy; return x < 0 || y < 0 || x >= f.w || y >= f.h ? 255 : static_cast<int>(s.r[static_cast<size_t>((f.y + y) * s.W + f.x + x)]); };
	long all = 0, other = 0;
	for (size_t k = 0; k < a.f.size(); k++) for (int y = -260; y < 90; y++) for (int x = -150; x < 150; x++) { const int p = at(a, k, x, y), q = at(b, k, x, y); if (p == 250 || q == 250 || (p == 255 && q == 255)) continue; all++; other += p == 255 || q == 255 || p % 64 != q % 64; }
	return 100. * static_cast<double>(other) / static_cast<double>(all);
}

int main(int c, char** v)
{
	const std::vector<u8> art = bytes("unreal/Content/Tower/tower.bin"), gear = bytes("unreal/Content/Tower/gear.bin");
	Assets A; GearLook L;
	if (!A.load(art.data(), art.size())) { std::puts("Fikk ikke lest tower.bin (kjør git lfs pull)"); return 1; }
	if (!L.load(gear.data(), gear.size())) { std::puts("Fikk ikke lest gear.bin (kjør git lfs pull)"); return 1; }

	static const char* Grades[] = {"common", "rare", "epic", "legend"};
	bool all = true;
	for (const BaseDef& d : baseDefs()) if (d.hero >= 0) for (int r = 0; r < 4; r++) { Item it; it.base = static_cast<int>(&d - baseDefs().data()); it.rarity = static_cast<Rarity>(r); all &= L.has(it.icon()); }
	expect(all, "alle våpen, hjelmer, brystplater og støvler har et lag med samme navn som ikonet");
	static const char* More[] = {"shoulder", "cape", "gloves", "belt", "legs", "wrist"};
	all = true;
	for (const char* h : {"warrior", "wizard", "hunter"}) for (const char* m : More) for (const char* g : Grades) for (const char* p : {"", "portrait_", "large_"}) all &= L.has(std::string(p) + h + "_" + m + "_" + g);
	expect(all, "skuldre, kappe, hansker, belte, bein og håndledd har lag til alle heltene");

	double slowest = 0, most = 0;
	for (int h = 0; h < HeroCount; h++)
	{
		const std::string id = classDef(static_cast<Cls>(h)).id; const Sheet& base = A.sheets.at(id);
		const auto wear = [&](int a, int b, int e, int f) { return std::vector<std::string>{id + "_weapon_" + Grades[a], id + "_helm_" + Grades[b], id + "_chest_" + Grades[e], id + "_boots_" + Grades[f]}; };
		Sheet bare, s; bool ok = L.dress(id, base, {}, bare) && sound(bare, base);
		expect(ok, (id + " uten gear får et helt ark").c_str());
		const double d = ok ? unlike(bare, base) : 100;
		std::printf("      %s uten gear: %.2f %% av pikslene har et annet materiale enn i dag\n", id.c_str(), d);
		expect(d < 2, (id + " uten gear ser ut som før").c_str());
		ok = true;
		for (int m = 0; m < 16; m++)
		{
			// 16 blandinger der hver sjeldenhet på en plass møter hver sjeldenhet på naboplassen
			const int a = m % 4, b = m / 4; const auto t = std::chrono::steady_clock::now();
			ok &= L.dress(id, base, wear(a, b, (a + b) % 4, (a + 2 * b) % 4), s) && sound(s, base);
			slowest = std::max(slowest, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count());
		}
		expect(ok, (id + " tåler blandet gear").c_str());
		Sheet amulet; expect(L.dress(id, base, {"alle_amulet_epic"}, amulet) && amulet.r == bare.r, (id + ": gear som ikke synes, endrer ingenting").c_str());
		{
			// Det store bildet i Character: heltens seks bilder i arket «portrett»
			Sheet mine = A.sheets.at("portrett"), big; mine.f = {mine.f.begin() + h * 6, mine.f.begin() + h * 6 + 6}; mine.a.clear();
			ok = L.portrait(id, {}, big) && sound(big, mine);
			expect(ok, (id + ": det store bildet uten gear er helt").c_str());
			const double e = ok ? unlike(big, mine) : 100;
			std::printf("      %s stort bilde uten gear: %.2f %% av pikslene har et annet materiale enn i dag\n", id.c_str(), e);
			expect(e < 2, (id + ": det store bildet uten gear ser ut som før").c_str());
			ok = true;
			for (int m = 1; m < 16; m++) ok &= L.portrait(id, wear(m % 4, m / 4, (m % 4 + m / 4) % 4, (m % 4 + m / 2) % 4), s) && sound(s, mine) && s.r != big.r;
			expect(ok, (id + ": det store bildet viser blandet gear").c_str());
			// Den store utgaven: samme figur, halvannen gang så høy
			Sheet huge; ok = L.portrait(id, {}, huge, true) && huge.f.size() == 6;
			for (size_t k = 0; ok && k < 6; k++) ok = std::abs(huge.f[k].h - big.f[k].h * 1.5) < 6 && std::abs(huge.f[k].w - big.f[k].w * 1.5) < 6;
			expect(ok, (id + ": den store utgaven er halvannen gang så stor").c_str());
		}
		{
			// Hver av de nye plassene synes for seg, og alle ti kan bæres samtidig
			ok = true;
			for (const char* m : More) ok &= L.dress(id, base, {std::string("alle_") + m + "_rare"}, s) && sound(s, base) && (s.r != bare.r || s.W * s.H != bare.W * bare.H);
			expect(ok, (id + ": hver av de seks nye plassene synes").c_str());
			ok = true;
			for (int m = 0; m < 4; m++)
			{
				std::vector<std::string> w = wear(m, m, m, m); for (int k = 0; k < 6; k++) w.push_back(std::string("alle_") + More[k] + "_" + Grades[(m + k) % 4]);
				const auto t = std::chrono::steady_clock::now();
				ok &= L.dress(id, base, w, s) && sound(s, base) && L.portrait(id, w, s);
				most = std::max(most, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count());
			}
			expect(ok, (id + " tåler gear på alle ti plassene").c_str());
		}
		if (c > 1) for (int k = 0; k < 6; k++)
		{
			L.dress(id, base, k < 4 ? wear(k, k, k, k) : wear(1, 2, 3, 0), s);
			if (k == 5) { std::vector<std::string> w = wear(1, 2, 3, 0); for (int j = 0; j < 6; j++) w.push_back(std::string("alle_") + More[j] + "_" + Grades[j % 4]); L.dress(id, base, w, s); }
			std::ofstream o(std::string(v[1]) + "/" + id + std::to_string(k) + ".ark", std::ios::binary);
			o << s.W << " " << s.H << " " << s.f.size() << "\n";
			for (const Frame& f : s.f) o << f.x << " " << f.y << " " << f.w << " " << f.h << " " << f.ox << " " << f.oy << "\n";
			for (const auto* q : {&s.r, &s.g, &s.b}) o.write(reinterpret_cast<const char*>(q->data()), static_cast<std::streamsize>(q->size()));
		}
	}
	std::printf("      tregeste bytte: %.0f ms, med alle ti plassene og det store bildet: %.0f ms\n", slowest, most);

	Sheet kept; kept.W = 7; GearLook broken;
	expect(!L.dress("warrior", A.sheets.at("dukke"), {}, kept) && !L.dress("tull", A.sheets.at("warrior"), {}, kept) && kept.W == 7, "feil ark eller ukjent helt avvises, og arket er uendret");
	expect(!broken.load(gear.data(), gear.size() / 2) && !broken.load(gear.data() + 1, gear.size() - 1) && !broken.load(gear.data(), 0), "en avkuttet eller ødelagt fil avvises");
	{
		std::vector<u8> bad = gear; for (size_t i = bad.size() / 50; i < bad.size(); i += 997) bad[i] = static_cast<u8>(bad[i] ^ 0x5a);
		if (broken.load(bad.data(), bad.size())) for (const char* h : {"warrior", "wizard", "hunter"}) broken.dress(h, A.sheets.at(h), {}, kept);
		expect(true, "ødelagte bilder krasjer ikke");
	}
	std::printf("%d feil\n", failed);
	return failed;
}
