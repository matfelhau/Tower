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
		{"celler", "The Endless Cells", static_cast<int>(Rule::Fanger), {Goal::Nokkel, Goal::Sjeler}, {{Foe::Vakt, 2}, {Foe::Skjelett, 3}, {Foe::Bueskytter, 1.5}, {Foe::Gast, 1.5}, {Foe::Kaller, .6}}, false, hexColor("#ffb060"), hexColor("#d8b090")}};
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
		{"bell", "The Bell Tower", "Five floors, and the one who rings for the dead.", 1, "steps", Foe::Klokkeren, 0, {}},
		{"restless", "The Restless Tower", "The same tower, but its laws have moved.", 2, "bell", Foe::Klokkeren, 1, {}}};
	return D;
}

const BranchDef& branchDef(int i)
{
	static const BranchDef D[] = {{"Vigor", "Live longer", hexColor("#e0483a")}, {"Wrath", "Hit harder", hexColor("#f0a83c")}, {"Spirit", "Borrow magic", hexColor("#58c8f0")}, {"Shadow", "Move and throw", hexColor("#94c850")}};
	return D[i];
}

const SkillDef& skillDef(int i)
{
	static const SkillDef D[] = {
		{"heart", "Strong Heart", "One more heart.", 8, ".##...##.#ab#.#aa##baaaaaa##aaaaaaa#.#aaaaa#...#aaa#.....#a#.......#............."},
		{"rest", "Deep Rest", "Heal two more hearts between floors.", 16, "...###.....#bb#....#bb#....#ab#.....#ab#.....#aab#..#..#aabbb#...#aaa#.....###..."},
		{"feast", "Soul Feast", "Souls heal you more often: every sixth instead of every ninth.", 28, "....#.......#a#......#aa#...#.#aaa#.#a#aabaa##aaabbba##aabbbba#.#abbba#...#####.."},
		{"ribs", "Iron Ribs", "One more heart.", 45, "....#.....##b#b##.#aa#b#aa#.##b#b##.#aa#b#aa#.##b#b##..#a#b#a#...##b##......#...."},
		{"last", "Last Breath", "Once per run, a killing blow leaves you with one heart and throws enemies back.", 70, "..#####...#bbbbb#.#b##b##b##b##b##b##bbb#bbb#.#bbbbb#...#b#b#....#a#a#.....#.#..."},
		{"edge", "Honed Edge", "Every third attack deals one more damage.", 8, "......###.....#bb#....#bb#....#bb#..#.#bb#...#a#b#.....#a#.....#a#a#....##.#....."},
		{"reach", "Long Reach", "Your swings and shots reach a fifth further.", 16, "........#####...#b#bbb#.#b##aa#b#b#..#a#bb#....#bbb#...#bbbb#..#aaa###..###......"},
		{"crush", "Crushing Blow", "Hits push enemies further and stun them longer.", 28, ".######..#bbaaaa#.#baaaaa#.#aaaaaa#..##aa##....#ba#.....#ba#.....#ba#......##...."},
		{"blood", "Blood Price", "Every twelfth kill gives back a heart.", 45, "....#.......#b#......#b#.....#baa#...#baaaa#..#baaaa#.#aaaaaaa#.#aaaaa#...#####.."},
		{"circle", "Reaper's Circle", "Every third attack also strikes everything around you.", 70, "..#####...#abbba#.#ab###ba##b#...#b##b#.#.#b##b#...#b##ab###ba#.#abbba#...#####.."},
		{"bolt", "Soul Bolt", "Every third attack also casts a bolt that explodes. Any hero can use it.", 8, ".....###.....#aab#.#.#abbb#..#aabbb#.#.#abba##...#aa#....#.##....#..............."},
		{"fire", "Grave Fire", "Your hits set enemies on fire. The fire hurts them a little later.", 16, "....#.......#a#......#aa#...#.#aaa#.#a#aabaa##aaabbaa##aabbbba#.#abbba#...#####.."},
		{"frost", "Cold Hands", "Enemies you hit are slower for two seconds.", 28, "....b.....b..a..b...b.a.b.....bab...baaabaaab...bab.....b.a.b...b..a..b.....b...."},
		{"ricochet", "Restless Bolts", "Your bolts and arrows bounce once off walls, and explosions are wider.", 45, "#........#b......b#.b....b.#..b..b..#...bb...#..a..a..#.a....###a.....###........"},
		{"burst", "Soul Burst", "Your dash ends in a blast that hurts everything close.", 70, "b...a...b.b..a..b...b.a.b.....#b#...aaabbbaaa...#b#.....b.a.b...b..a..b.b...a...b"},
		{"foot", "Light Foot", "Move a little faster.", 8, "..####.....#ab#.....#ab#.....#ab#.....#aab##..#aaaabb#.#aaaaaa#.#######.........."},
		{"hands", "Quick Hands", "Attack faster.", 16, "....#......##b##...#b#b#b#..#a#a#a##.#a#a#a#a#a#aaaaa##aaaaaa#..#aaaa#....####..."},
		{"fleet", "Fleeting Shadow", "Your dash is ready much sooner.", 28, "#..#..#..b#.b#.b#.ab#ab#ab#.ab#ab#ab..ab#ab#a.ab#ab#abab#ab#ab#b#.b#.b#.#..#..#.."},
		{"throw", "Thrown Blade", "Every third attack also throws a blade that flies through one enemy.", 45, ".......##......#b#.....#b#.....#b#...#.#b#....#a#b#.....#a#.....#a#a#...#a#.##..."},
		{"volley", "Volley", "Thrown Blade throws three blades instead of one.", 70, "#b#.....##b#...#b#.#b#.#b#...#b#b#..#bb###bb#..#b#b#...#b#.#b#.#b#...#b##b#.....#"}};
	return D[i];
}
}
