// TALLVERDIER. Bare data, ingen logikk. Lengder i ruter, tid i sekunder.
#include "TowerCore.h"

namespace tower
{
u32 hexColor(const char* h)
{
	auto v = [&](int i) { const char c = h[i]; return static_cast<u32>(c <= '9' ? c - '0' : (c | 32) - 'a' + 10); };
	return 0xff000000u | (v(5) * 16 + v(6)) << 16 | (v(3) * 16 + v(4)) << 8 | (v(1) * 16 + v(2));
}

const ClassDef& classDef(Cls c)
{
	static const ClassDef D[] = {
		//  id         navn       våpen    tekst                                                                       liv fart kjøl  nær  dmg tung rekk  bue   støt tungt splæsj gj. skudd rekk
		{"warrior", "Warrior", "Sverd", "Tåler mest. Hvert tredje hugg slår fienden bakover, gjerne utfor kanten.", 6, 4.1, .36, true, 1, 2, 1.9, 1.15, 4.5, 10, 0, 0, 0, 0, hexColor("#ff5a3c")},
		{"wizard", "Wizard", "Stav", "Skjør og treg, men kulene eksploderer og treffer flere.", 5, 3.9, .66, false, 2, 2, 0, 0, 4, 4, 1.4, 0, 8.5, 9, hexColor("#58d8ff")},
		{"hunter", "Hunter", "Bue", "Raskest. Pilene går langt og rett gjennom den første fienden.", 5, 4.6, .38, false, 1, 1, 0, 0, 5, 5, 0, 1, 16, 12, hexColor("#a8e05a")}};
	return D[static_cast<int>(c)];
}

const FoeDef& foeDef(Foe f)
{
	static const FoeDef D[] = {
		{"skjelett", "Skjelett", 3, 2.2, 1.25, .55, .7, Move::Hugg, 8, 1, false},
		{"vokter", "Nøkkelvokteren", 9, 2.0, 1.8, .75, .8, Move::Hugg, 8, 1.5, false},
		{"druknet", "Druknet", 5, 1.35, 1.45, .8, .9, Move::Hugg, 8, 1, false},
		{"bueskytter", "Beinskytter", 2, 1.9, 6.5, .8, 1.3, Move::Skudd, 6.5, 1, false},
		{"gjenferd", "Gjenferd", 3, 1.8, 3.6, .7, 1.1, Move::Sprang, 8, 1, true},
		{"minne", "Ditt forrige jeg", 8, 2.9, 1.5, .5, .6, Move::Hugg, 8, 1.12, false},
		{"klokkeren", "Klokkeren", 48, 1.5, 9, .9, 1.2, Move::Boss, 8, 1.75, false}};
	return D[static_cast<int>(f)];
}

const ThemeDef& themeDef(Theme t)
{
	using R = RoomType;
	static const ThemeDef D[] = {
		{"krypt", "Beinkrypten", "De døde her nekter å ligge stille.", static_cast<int>(Rule::Gjenreis), {Goal::Sjeler, Goal::Nokkel}, {R::Hall, R::Rund, R::Soyler, R::Kors}, {{Foe::Skjelett, 4}, {Foe::Bueskytter, 1.5}}, false, hexColor("#ff9040"), hexColor("#e0b48c")},
		{"druknet", "Den druknede salen", "Havet husker veien inn.", static_cast<int>(Rule::Tidevann), {Goal::Lys, Goal::Sjeler, Goal::Nokkel}, {R::Hall, R::Brygge, R::Basseng, R::Rund}, {{Foe::Druknet, 3}, {Foe::Skjelett, 1.5}, {Foe::Bueskytter, 1}}, false, hexColor("#c9ff7d"), hexColor("#b8ffe0")},
		{"kapell", "Det lysløse kapellet", "Noen har blåst ut alle lysene.", static_cast<int>(Rule::Morke), {Goal::Lys}, {R::Hall, R::Soyler, R::Kors, R::Skip}, {{Foe::Gjenferd, 4}, {Foe::Skjelett, 1.5}}, false, hexColor("#ffc85a"), hexColor("#c8c4ff")},
		{"galleri", "Det knuste galleriet", "Gulvet glemmer deg idet du går.", static_cast<int>(Rule::Rasgulv), {Goal::Nokkel, Goal::Sjeler}, {R::Rund, R::Basseng, R::Hall, R::Kors}, {{Foe::Gjenferd, 2}, {Foe::Bueskytter, 2.5}, {Foe::Skjelett, 1.5}}, false, hexColor("#7ff5e2"), hexColor("#ffffff")},
		{"klokke", "Klokkerommet", "Han ringer for alle som dør. Han har ringt for deg før.", -1, {Goal::Boss}, {R::Arena}, {{Foe::Skjelett, 1}}, true, hexColor("#ff4326"), hexColor("#ff8860")}};
	return D[static_cast<int>(t)];
}

const RuleDef& ruleDef(Rule r)
{
	static const RuleDef D[] = {
		{"Urolige bein", "Skjeletter reiser seg igjen. Knus beinhaugen."},
		{"Tidevann", "Når vannet stiger, blir du treg, og druknede kommer opp."},
		{"Mørke", "Tente lys svekker alt som er dødt."},
		{"Gulvet raser", "Stå aldri stille. Rull over hullene."}};
	return D[static_cast<int>(r)];
}

const char* goalText(Goal g)
{
	static const char* D[] = {"Samle sjeler", "Ta nøkkelen fra vokteren", "Tenn sjelelysene", "Fell Klokkeren"};
	return D[static_cast<int>(g)];
}

const char* layoutName(Layout l)
{
	static const char* D[] = {"Slange", "Stjerne", "Ring", "Floke", "Arena"};
	return D[static_cast<int>(l)];
}
}
