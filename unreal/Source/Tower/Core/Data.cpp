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
		{"warrior", "Warrior", "Sword", "Toughest. Every third strike knocks enemies back.", 6, 4.1, .36, true, 1, 2, 1.9, 1.15, 4.5, 10, 0, 0, 0, 0, hexColor("#ff5a3c")},
		{"wizard", "Wizard", "Staff", "Fragile, but each bolt explodes and hits a group.", 5, 3.9, .66, false, 2, 2, 0, 0, 4, 4, 1.4, 0, 8.5, 9, hexColor("#58d8ff")},
		{"hunter", "Hunter", "Bow", "Fastest. Arrows fly far and pierce the first enemy.", 5, 4.6, .38, false, 1, 1, 0, 0, 5, 5, 0, 1, 16, 12, hexColor("#a8e05a")}};
	return D[static_cast<int>(c)];
}

const FoeDef& foeDef(Foe f)
{
	static const FoeDef D[] = {
		{"skjelett", "Skeleton", 0, 3, 2.2, 1.25, .55, .7, Move::Hugg, 8, 1, false},
		{"vokter", "Key Warden", 0, 9, 2.0, 1.8, .75, .8, Move::Hugg, 8, 1.5, false},
		{"druknet", "Drowned One", 1, 5, 1.35, 1.45, .8, .9, Move::Hugg, 8, 1, false},
		{"bueskytter", "Bone Archer", 0, 2, 1.9, 6.5, .8, 1.3, Move::Skudd, 6.5, 1, false},
		{"gjenferd", "Wraith", 1, 3, 1.8, 3.6, .7, 1.1, Move::Sprang, 8, 1, true},
		{"minne", "Your Former Self", 0, 8, 2.9, 1.5, .5, .6, Move::Hugg, 8, 1.12, false},
		{"klokkeren", "The Bell Ringer", 1, 48, 1.5, 9, .9, 1.2, Move::Boss, 8, 1.75, false},
		{"gast", "Ghoul", 0, 3, 3.2, 1.3, .45, .9, Move::Hugg, 8, 1, false},
		{"kaller", "Grave Caller", 1, 4, 1.7, 7, 1, 1.9, Move::Krans, 4.4, 1, false},
		{"gravvakt", "Tomb Guard", 1, 5, 1.5, 1.45, .65, 1.1, Move::Hugg, 8, 1.05, false},
		{"skalle", "Burning Skull", 0, 1, 2.7, 3.4, .5, 1, Move::Sprang, 8, .8, true},
		{"false", "False Prisoner", 0, 3, 2.7, 1.3, .55, .8, Move::Hugg, 8, 1, false},
		{"choirmaster", "The Choirmaster", 1, 44, 1.2, 2.2, .9, .6, Move::Boss, 8, 1.55, false},
		{"singer", "Choir Singer", 1, 7, 0, 0, 1, 1, Move::Hugg, 4.2, 1.05, true},
		{"queen", "The Drowned Queen", 1, 44, 1.5, 2.9, .8, 1, Move::Boss, 8, 1.5, false},
		{"robber", "The Grave Robber", 1, 9, 3.1, 0, 1, 1, Move::Hugg, 8, .95, false},
		{"dukke", "Training Dummy", 9, 99, 0, 0, 1, 1, Move::Hugg, 8, 1, false}};
	return D[static_cast<int>(f)];
}

const ThemeDef& themeDef(Theme t)
{
	static const ThemeDef D[] = {
		{"krypt", "The Bone Crypt", static_cast<int>(Rule::Gjenreis), {Goal::Sjeler, Goal::Nokkel}, {{Foe::Skjelett, 4}, {Foe::Bueskytter, 1.5}, {Foe::Gast, 2.2}, {Foe::Vakt, 1.4}}, false, hexColor("#ff9040"), hexColor("#e0b48c")},
		{"druknet", "The Drowned Hall", static_cast<int>(Rule::Tidevann), {Goal::Lys, Goal::Sjeler, Goal::Nokkel}, {{Foe::Druknet, 3}, {Foe::Gast, 2}, {Foe::Bueskytter, 1.2}, {Foe::Kaller, .8}}, false, hexColor("#c9ff7d"), hexColor("#b8ffe0")},
		{"kapell", "The Unlit Chapel", static_cast<int>(Rule::Morke), {Goal::Lys}, {{Foe::Gjenferd, 3}, {Foe::Skjelett, 1.5}, {Foe::Skalle, 1.6}, {Foe::Kaller, 1.3}}, false, hexColor("#ffc85a"), hexColor("#c8c4ff")},
		{"galleri", "The Shattered Gallery", static_cast<int>(Rule::Speil), {Goal::Nokkel, Goal::Sjeler}, {{Foe::Gjenferd, 2}, {Foe::Bueskytter, 2}, {Foe::Skjelett, 1.5}, {Foe::Skalle, 1.2}, {Foe::Vakt, 1.4}}, false, hexColor("#7ff5e2"), hexColor("#ffffff")},
		{"klokke", "The Bell Chamber", -1, {Goal::Boss}, {{Foe::Skjelett, 1}}, true, hexColor("#ff4326"), hexColor("#ff8860")},
		{"celler", "The Endless Cells", static_cast<int>(Rule::Fanger), {Goal::Nokkel, Goal::Sjeler}, {{Foe::Vakt, 2}, {Foe::Skjelett, 3}, {Foe::Bueskytter, 1.5}, {Foe::Gast, 1.5}, {Foe::Kaller, .6}}, false, hexColor("#ffb060"), hexColor("#d8b090")},
		{"koret", "The Unlit Choir", static_cast<int>(Rule::Morke), {Goal::Boss}, {{Foe::Gjenferd, 1}}, true, hexColor("#ffc85a"), hexColor("#c8c4ff")},
		{"hoffet", "The Sunken Court", static_cast<int>(Rule::Tidevann), {Goal::Boss}, {{Foe::Druknet, 1}}, true, hexColor("#c9ff7d"), hexColor("#b8ffe0")}};
	return D[static_cast<int>(t)];
}

const RuleDef& ruleDef(Rule r)
{
	static const RuleDef D[] = {
		{"Skeletons rise again. Smash the bones."},
		{"High water slows you and wakes the drowned."},
		{"The dead are weaker near lit candles."},
		{"Shots bounce off the walls."},
		{"Levers open cells. Not every prisoner is a friend."}};
	return D[static_cast<int>(r)];
}

const char* goalText(Goal g)
{
	static const char* D[] = {"Collect the souls", "Take the key from the Warden", "Light the candles", "Defeat the Bell Ringer"};
	return D[static_cast<int>(g)];
}

const std::vector<DoorDef>& doorDefs()
{
	static const std::vector<DoorDef> D = {
		{"steps", "The First Steps", "Four short floors. A good place to learn.", 0, nullptr, Foe::Vokter, 0, {
			{"The Waking Crypt", Theme::Krypt, -1, Goal::Sjeler, 3, .7},
			{"The Broken Gallery", Theme::Galleri, -1, Goal::Sjeler, 4, .85},
			{"The Dim Chapel", Theme::Kapell, static_cast<int>(Rule::Morke), Goal::Lys, 4, 1},
			{"The Warden's Hall", Theme::Klokke, -1, Goal::Boss, 0, 1}}},
		{"bell", "The Bell Tower", "Five floors, and a keeper waiting at the top.", 1, "steps", Foe::Klokkeren, 0, {}},
		{"restless", "The Restless Tower", "The same tower, but its laws have moved.", 2, "bell", Foe::Klokkeren, 1, {}},
		{"stair", "The Endless Stair", "A tower without a top. An Echo waits after every floor.", 1, nullptr, Foe::Klokkeren, 0, {}, true}};
	return D;
}

const BranchDef& branchDef(int i)
{
	static const BranchDef D[] = {{"Vigor", "Live longer", hexColor("#e0483a")}, {"Wrath", "Hit harder", hexColor("#f0a83c")}, {"Spirit", "Fire, cold and abilities", hexColor("#58c8f0")}, {"Shadow", "Move and throw", hexColor("#94c850")}};
	return D[i];
}
}
