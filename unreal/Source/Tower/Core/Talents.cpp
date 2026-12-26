// TALENTENE: ett tre for hver helt, kjøpt med felles sjeler.
// Trærne har samme form og deler det meste. Åtte plasser er egne for hver helt, og det er der evnene ligger.
// En ny virkning er en Stat, og den leses med save.stat(helt, Stat::...) der den brukes.
#include "TowerCore.h"
#include <numeric>

namespace tower
{
namespace
{
/** Plassene som er egne for hver helt. icon er id-en til talentet tegningen lånes fra. */
struct Own { int at; const char* id; const char* name; const char* text; const char* icon; Stat stat; int amount, kind; };

const std::vector<Own>& own(Cls c)
{
	static const std::vector<Own> D[] = {
		{
			{9, "drinker", "Blood Drinker", "Every fifteenth enemy you strike gives back a heart.", "leech", Stat::Lifesteal, 1, 1},
			{31, "will", "Iron Will", "Abilities are ready 8% sooner.", "focus1", Stat::Cooldown, 8, 0},
			{39, "oath", "Old Oath", "Abilities deal one more damage.", "power", Stat::AbilityDmg, 1, 1},
			{46, "stride", "War Stride", "Move 5% faster.", "foot", Stat::Speed, 5, 0},
			{54, "drill", "Sword Drill", "Attack 6% faster.", "hands", Stat::Haste, 6, 1}},
		{
			{1, "ward", "Warded Robe", "6% chance that a hit does nothing.", "skin1", Stat::Armor, 6, 0},
			{16, "insight", "Insight", "Another 5% of your hits deal double damage.", "keen", Stat::Crit, 5, 0},
			{24, "tallstaff", "Tall Staff", "Your bolts reach 15% further.", "reach", Stat::Reach, 15, 1},
			{46, "drift", "Drifting Robe", "Move 5% faster.", "foot", Stat::Speed, 5, 0},
			{54, "thread", "Loose Thread", "Your dash is ready 15% sooner.", "fleet", Stat::DashCd, 15, 1}},
		{
			{1, "hide", "Hide Vest", "6% chance that a hit does nothing.", "skin1", Stat::Armor, 6, 0},
			{9, "dressing", "Field Dressing", "Heal one more heart between floors.", "rest", Stat::FloorHeal, 1, 1},
			{16, "aim", "Steady Aim", "Another 5% of your hits deal double damage.", "keen", Stat::Crit, 5, 0},
			{24, "rain", "Rain of Arrows", "Ability. Arrows fall where you point for two seconds.", "volley", Stat::Ability, static_cast<int>(Ability::Rain), 2},
			{31, "patience", "Patience", "Abilities are ready 8% sooner.", "focus1", Stat::Cooldown, 8, 0},
			{39, "trail", "Trail Sense", "10% chance that a soul counts twice.", "greed1", Stat::Greed, 10, 1}}};
	return D[static_cast<int>(c)];
}

/** Formen alle deler. id, navn, tekst, pris, ikon, gren, plass, det som må være kjøpt først (én av to), virkning, mengde, slag. */
const std::vector<TalentDef>& shape()
{
	static const std::vector<TalentDef> D = {
		{"heart", "Strong Heart", "One more heart.", 12, ".##...##.#ab#.#aa##baaaaaa##aaaaaaa#.#aaaaa#...#aaa#.....#a#.......#.............", 0, -1.20, 0.00, {-1, -1}, Stat::Hearts, 1, 0},
		{"boneshield", "Bone Shield", "Ability. Bones circle you and stop the next two hits. They last eight seconds.", 30, ".#######.#bbbabbb##baa#aab##ba###ab##baa#aab##baa#aab#.#baaab#...#bab#.....###...", 0, -2.25, 0.00, {0, -1}, Stat::Ability, 0, 2},
		{"skin1", "Thick Skin", "6% chance that a hit does nothing.", 45, "..#####...#bbbbb#.#bab#bab##aaa#aaa#.#aa#aa#..#aa#aa#..#aa#aa#...#a#a#.....#.#...", 0, -3.10, 0.90, {1, -1}, Stat::Armor, 6, 0},
		{"ribs", "Iron Ribs", "One more heart.", 75, "....#.....##b#b##.#aa#b#aa#.##b#b##.#aa#b#aa#.##b#b##..#a#b#a#...##b##......#....", 0, -4.10, 1.35, {2, -1}, Stat::Hearts, 1, 1},
		{"skin2", "Grave Leather", "Another 8% chance that a hit does nothing.", 90, "..#####...#bbbbb#.#bab#bab##aaa#aaa#.#aa#aa#..#aa#aa#..#aa#aa#...#a#a#.....#.#...", 0, -5.00, 2.25, {3, -1}, Stat::Armor, 8, 0},
		{"last", "Last Breath", "Once per run, a killing blow leaves you with one heart and throws enemies back.", 190, "..#####...#bbbbb#.#b##b##b##b##b##b##bbb#bbb#.#bbbbb#...#b#b#....#a#a#.....#.#...", 0, -6.05, 2.50, {4, -1}, Stat::LastBreath, 1, 3},
		{"thorns", "Bone Thorns", "Enemies that strike you up close are hurt by it.", 80, "#...#...#b#.#b#.#b.a##a##a...#aaa#..#baa#aab#..#aaa#...a##a##a.b#.#b#.#b#...#...#", 0, -5.15, 0.75, {3, -1}, Stat::Thorns, 1, 0},
		{"stone", "Stone Blood", "After a hit you cannot be hurt again for almost twice as long.", 120, "...###.....#bbb#...#baaab#.#baa#aaa##aaa##aa##aa#aaaa#.#aaaaa#...#aaa#.....###...", 0, -6.20, 1.00, {6, -1}, Stat::Steady, 1, 1},
		{"rest", "Deep Rest", "Heal two more hearts between floors.", 45, "...###.....#bb#....#bb#....#ab#.....#ab#.....#aab#..#..#aabbb#...#aaa#.....###...", 0, -3.10, -0.90, {1, -1}, Stat::FloorHeal, 2, 0},
		{"harvest", "Soul Harvest", "Ability. Tears at everything near you. Every three enemies hit give back a heart.", 100, "b...b...b.a.a.a.a...aa#aa...a#bbb#a.ba#bbb#ab.a#b#b#a...a###a...a.a.a.a.b...b...b", 0, -4.10, -1.35, {8, -1}, Stat::Ability, 1, 2},
		{"feast", "Soul Feast", "Souls heal you more often: every sixth instead of every ninth.", 95, "....#.......#a#......#aa#...#.#aaa#.#a#aabaa##aaabbba##aabbbba#.#abbba#...#####..", 0, -5.00, -2.25, {9, -1}, Stat::Feast, 1, 0},
		{"blood", "Blood Price", "Every twelfth kill gives back a heart.", 190, "....#.......#b#......#b#.....#baa#...#baaaa#..#baaaa#.#aaaaaaa#.#aaaaa#...#####..", 0, -6.05, -2.50, {10, -1}, Stat::Blood, 1, 3},
		{"breath", "Slow Breath", "Abilities are ready 8% sooner.", 75, "#########.#bbbbb#..#baaab#...#bab#.....#a#.....#.b.#...#..a..#..#aaaaa#.#########", 0, -5.15, -0.75, {9, -1}, Stat::Cooldown, 8, 0},
		{"second", "Second Heart", "One more heart.", 130, ".##...##.#ab#.#aa##baaaaaa##aaaaaaa#.#aaaaa#...#aaa#.....#a#.......#.............", 0, -6.20, -1.00, {12, -1}, Stat::Hearts, 1, 1},
		{"unbroken", "Unbroken", "Two more hearts.", 295, "#...#...#b#.#b#.#b#a#bab#a##aa#a#aa##aaaaaaa##abababa##aaaaaaa##bbbbbbb##########", 0, -7.10, 0.00, {7, 13}, Stat::Hearts, 2, 3},
		{"keen", "Keen Edge", "5% of your hits deal double damage.", 12, "....b........b.......#b#.....#bab#..bbbaaabbb..#bab#.....#b#.......b........b....", 1, 0.00, -1.20, {-1, -1}, Stat::Crit, 5, 0},
		{"reap", "Reaper's Arc", "Ability. A huge sweep in front of you that deals three damage.", 30, "...####....#bbbb#..#..#baa##....#ba#.....#ba#....#baa#.#.#baa#...#aaa#.....###...", 1, 0.00, -2.25, {15, -1}, Stat::Ability, 2, 2},
		{"crush", "Crushing Blow", "Hits push enemies further and stun them longer.", 45, ".######..#bbaaaa#.#baaaaa#.#aaaaaa#..##aa##....#ba#.....#ba#.....#ba#......##....", 1, -0.90, -3.10, {16, -1}, Stat::Knock, 1, 0},
		{"edge", "Honed Edge", "Every third attack deals one more damage.", 75, "......###.....#bb#....#bb#....#bb#..#.#bb#...#a#b#.....#a#.....#a#a#....##.#.....", 1, -1.35, -4.10, {17, -1}, Stat::Third, 1, 1},
		{"keen2", "Cruel Edge", "Another 7% of your hits deal double damage.", 90, "....b........b.......#b#.....#bab#..bbbaaabbb..#bab#.....#b#.......b........b....", 1, -2.25, -5.00, {18, -1}, Stat::Crit, 7, 0},
		{"circle", "Reaper's Circle", "Every third attack also strikes everything around you.", 190, "..#####...#abbba#.#ab###ba##b#...#b##b#.#.#b##b#...#b##ab###ba#.#abbba#...#####..", 1, -2.50, -6.05, {19, -1}, Stat::Whirl, 1, 3},
		{"haste1", "Battle Pace", "Attack 6% faster.", 80, "....#......##b##...#b#b#b#..#a#a#a##.#a#a#a#a#a#aaaaa##aaaaaa#..#aaaa#....####...", 1, -0.75, -5.15, {18, -1}, Stat::Haste, 6, 0},
		{"execute", "Mercy Stroke", "Hits that leave an enemy almost dead finish it.", 120, "..#####...#bbbbb#.#b#bbb#b##bb###bb###b###b##aa#bbb#aa.aa#b#aa.aa.aaa.aaa...a...a", 1, -1.00, -6.20, {21, -1}, Stat::Execute, 1, 1},
		{"reach", "Long Reach", "Your swings and shots reach a fifth further.", 45, "........#####...#b#bbb#.#b##aa#b#b#..#a#bb#....#bbb#...#bbbb#..#aaa###..###......", 1, 0.90, -3.10, {16, -1}, Stat::Reach, 20, 0},
		{"slam", "Grave Slam", "Ability. Strike the ground. Everything near you takes two damage and is stunned.", 100, "...###.....#bbb#....#bab#....#bab#.....#a#...a.#.b.#.a.aa###aa.#b.aaa.b#.###.###.", 1, 1.35, -4.10, {23, -1}, Stat::Ability, 3, 2},
		{"keen3", "Butcher", "Another 8% of your hits deal double damage.", 95, "....b........b.......#b#.....#bab#..bbbaaabbb..#bab#.....#b#.......b........b....", 1, 2.25, -5.00, {24, -1}, Stat::Crit, 8, 0},
		{"rage", "Cornered", "With two hearts or fewer, all your attacks deal one more damage.", 190, "#.#...#.#b#b#.#b#b#ab###ba#.#aaaaa#.#a#aaa#a##aa#a#aa##aaaaaaa#.#b#b#b#...#.#.#..", 1, 2.50, -6.05, {25, -1}, Stat::Rage, 1, 3},
		{"haste2", "War Rhythm", "Attack 6% faster.", 75, "....#......##b##...#b#b#b#..#a#a#a##.#a#a#a#a#a#aaaaa##aaaaaa#..#aaaa#....####...", 1, 0.75, -5.15, {24, -1}, Stat::Haste, 6, 0},
		{"giant", "Giant Slayer", "One more damage against masters and bosses.", 130, ".#.....#.#b#...#b##bb###bb#.#bbbbb#.#a#aaa#a##aa#a#aa#.#aaaaa#..#a###a#...#...#..", 1, 1.00, -6.20, {27, -1}, Stat::Giant, 1, 1},
		{"deathhand", "Death's Hand", "Your double damage becomes triple.", 295, "...#.#.....#b#b##..##b#b#b##b#b#b#b##b#b#b#b##aaaaaab##aa#a#aa#.#aa#aa#...#####..", 1, 0.00, -7.10, {22, 28}, Stat::CritDmg, 1, 3},
		{"focus1", "Focus", "Abilities are ready 6% sooner.", 12, "#########.#bbbbb#..#baaab#...#bab#.....#a#.....#.b.#...#..a..#..#aaaaa#.#########", 2, 1.20, 0.00, {-1, -1}, Stat::Cooldown, 6, 0},
		{"lance", "Soul Lance", "Ability. A spear of light that flies through everything and deals three damage.", 30, ".......bb......bab.....bab.....bab..#..bab....#bab......#b......#.#.....#...#....", 2, 2.25, 0.00, {30, -1}, Stat::Ability, 4, 2},
		{"fire", "Grave Fire", "Your hits set enemies on fire. The fire hurts them a little later.", 45, "....#.......#a#......#aa#...#.#aaa#.#a#aabaa##aaabbaa##aabbbba#.#abbba#...#####..", 2, 3.10, -0.90, {31, -1}, Stat::Burn, 1, 0},
		{"bolt", "Soul Bolt", "Every third attack also casts a bolt that explodes. Any hero can use it.", 75, ".....###.....#aab#.#.#abbb#..#aabbb#.#.#abba##...#aa#....#.##....#...............", 2, 4.10, -1.35, {32, -1}, Stat::Bolt, 1, 1},
		{"wild", "Wildfire", "The fire hurts twice as much.", 90, "..#...#...#a#.#a#..#aa#aa###aab#baa##abb#bba##aabbbaa##aabbbaa#.#aabaa#...#####..", 2, 5.00, -2.25, {33, -1}, Stat::Burn, 1, 0},
		{"contagion", "Pyre", "Burning enemies explode when they die.", 190, "a...a...a.a..a..a...##b##....#bbb#..aab###baa..#bbb#....##b##...a..a..a.a...a...a", 2, 6.05, -2.50, {34, -1}, Stat::Contagion, 1, 3},
		{"focus2", "Clear Mind", "Abilities are ready 8% sooner.", 80, "#########.#bbbbb#..#baaab#...#bab#.....#a#.....#.b.#...#..a..#..#aaaaa#.#########", 2, 5.15, -0.75, {33, -1}, Stat::Cooldown, 8, 0},
		{"ricochet", "Restless Bolts", "Your bolts and arrows bounce once off walls, and explosions are wider.", 120, "#........#b......b#.b....b.#..b..b..#...bb...#..a..a..#.a....###a.....###........", 2, 6.20, -1.00, {36, -1}, Stat::Bounce, 1, 1},
		{"frost", "Cold Hands", "Enemies you hit are slower for two seconds.", 45, "....b.....b..a..b...b.a.b.....bab...baaabaaab...bab.....b.a.b...b..a..b.....b....", 2, 3.10, 0.90, {31, -1}, Stat::Frost, 1, 0},
		{"frostnova", "Winter Grave", "Ability. Freezes everything around you for a moment.", 100, "....b.....b..a..b...a.a.a.....###...baa#b#aab...###.....a.a.a...b..a..b.....b....", 2, 4.10, 1.35, {38, -1}, Stat::Ability, 5, 2},
		{"deep", "Deep Cold", "Cold enemies are almost standing still.", 95, "##########b#bbb#b#.#b#b#b#..#a#b#a#...#a#a#....#a#a#.....#a#......#a#.......#....", 2, 5.00, 2.25, {39, -1}, Stat::Frost, 1, 0},
		{"echo", "Echo", "One in four abilities is ready again at once.", 190, "..###.....#aaa#...#a#b##...#a#bbb#..#a#bab#a..#abbb#a...###b#a....a###......aaa..", 2, 6.05, 2.50, {40, -1}, Stat::Echo, 25, 3},
		{"focus3", "Stillness", "Abilities are ready 8% sooner.", 75, "#########.#bbbbb#..#baaab#...#bab#.....#a#.....#.b.#...#..a..#..#aaaaa#.#########", 2, 5.15, 0.75, {39, -1}, Stat::Cooldown, 8, 0},
		{"power", "Old Words", "Abilities deal one more damage.", 130, "...###.....#bbb#...#bbabb#..#baaab#..#bbabb#...#bbb#.....###.....#aaa#...#######.", 2, 6.20, 1.00, {42, -1}, Stat::AbilityDmg, 1, 1},
		{"storm", "Spirit Storm", "Every ability also sends six soul bolts out around you.", 295, "b...a...b.a.###.a...#bbb#...#bb#bb#.a#b###b#a.#bb#bb#...#bbb#...a.###.a.b...a...b", 2, 7.10, 0.00, {37, 43}, Stat::Storm, 1, 3},
		{"foot", "Light Foot", "Move 7% faster.", 12, "..####.....#ab#.....#ab#.....#ab#.....#aab##..#aaaabb#.#aaaaaa#.#######..........", 3, 0.00, 1.20, {-1, -1}, Stat::Speed, 7, 0},
		{"step", "Shadow Step", "Ability. Vanish, and appear with a strike where you point.", 30, ".....###.....#bbb#.a..#b#b#a.a.#bbb#.a.a#aa#.a.a#aaaa#.a.a#aa#.a.a.#a#a#.a.a#.#.#", 3, 0.00, 2.25, {45, -1}, Stat::Ability, 6, 2},
		{"hands", "Quick Hands", "Attack 10% faster.", 45, "....#......##b##...#b#b#b#..#a#a#a##.#a#a#a#a#a#aaaaa##aaaaaa#..#aaaa#....####...", 3, 0.90, 3.10, {46, -1}, Stat::Haste, 10, 0},
		{"fleet", "Fleeting Shadow", "Your dash is ready much sooner.", 75, "#..#..#..b#.b#.b#.ab#ab#ab#.ab#ab#ab..ab#ab#a.ab#ab#abab#ab#ab#b#.b#.b#.#..#..#..", 3, 1.35, 4.10, {47, -1}, Stat::DashCd, 38, 1},
		{"foot2", "Soft Steps", "Move 6% faster.", 90, "..####.....#ab#.....#ab#.....#ab#.....#aab##..#aaaabb#.#aaaaaa#.#######..........", 3, 2.25, 5.00, {48, -1}, Stat::Speed, 6, 0},
		{"burst", "Soul Burst", "Your dash ends in a blast that hurts everything close.", 190, "b...a...b.b..a..b...b.a.b.....#b#...aaabbbaaa...#b#.....b.a.b...b..a..b.b...a...b", 3, 2.50, 6.05, {49, -1}, Stat::Nova, 1, 3},
		{"greed1", "Soul Thief", "15% chance that a soul counts twice.", 80, "....#.......#b#.....#bab#...#baaab#.#baa#aab#.#baaab#...#bab#.....#b#.......#....", 3, 0.75, 5.15, {48, -1}, Stat::Greed, 15, 0},
		{"twin", "Second Shadow", "You can dash twice in a row.", 120, ".#...#....b#..b#...ab#.ab#..aab#aab#.aaab#aab.aab#aab#.ab#.ab#..b#..b#...#...#...", 3, 1.00, 6.20, {51, -1}, Stat::Dash2, 1, 1},
		{"throw", "Thrown Blade", "Every third attack also throws a blade that flies through one enemy.", 45, ".......##......#b#.....#b#.....#b#...#.#b#....#a#b#.....#a#.....#a#a#...#a#.##...", 3, -0.90, 3.10, {46, -1}, Stat::Throw, 1, 0},
		{"fan", "Blade Fan", "Ability. Throws nine blades out in front of you.", 100, "b...b...b.b..b..b..ab.b.ba...ab#ba.....###.....#aaa#....#a#a#.....###............", 3, -1.35, 4.10, {53, -1}, Stat::Ability, 7, 2},
		{"pierce", "Needle Point", "Thrown blades fly through two more enemies.", 95, ".......bb......bab##..##ba.#a##ab##.#a#ab#a#.##ab##a#..ab.####.bb.......b........", 3, -2.25, 5.00, {54, -1}, Stat::Pierce, 2, 0},
		{"volley", "Volley", "Thrown Blade throws three blades instead of one.", 190, "#b#.....##b#...#b#.#b#.#b#...#b#b#..#bb###bb#..#b#b#...#b#.#b#.#b#...#b##b#.....#", 3, -2.50, 6.05, {55, -1}, Stat::Volley, 1, 3},
		{"greed2", "Grave Robber", "Another 20% chance that a soul counts twice.", 75, "....#.......#b#.....#bab#...#baaab#.#baa#aab#.#baaab#...#bab#.....#b#.......#....", 3, -0.75, 5.15, {54, -1}, Stat::Greed, 20, 0},
		{"far", "Ghost Walk", "Your dash goes a third further.", 130, "..#####...#bbbbb#.#bb#b#bb##bb#b#bb##bbbbbbb##aaaaaaa##aaaaaaa##a#aaa#a#.#.###.#.", 3, -1.00, 6.20, {57, -1}, Stat::DashFar, 1, 1},
		{"killdash", "Death Dance", "Killing an enemy makes your dash ready at once.", 295, "#..#..#..b#.b#.b#.ab#ab#ab#.ab#ab#ab..ab#ab#a.ab#ab#abab#ab#ab#b#.b#.b#.#..#..#..", 3, 0.00, 7.10, {52, 58}, Stat::KillDash, 1, 3},
		{"leech", "Red Harvest", "Every tenth double hit gives back a heart.", 150, "....b.......#b#.....#bab#...bbaaabb...#bab#...#.#b#...#a#.b..#.#aa#..#a#.##....#.", 0, -4.15, -4.15, {10, 19}, Stat::Leech, 1, 1},
		{"soulfire", "Soulfire", "Burning enemies are 20% more likely to take double damage.", 150, "..#...#...#a#.#a#..#aa#aa###aab#baa##abb#bba##aabbbaa##aabbbaa#.#aabaa#...#####..", 1, 4.15, -4.15, {25, 34}, Stat::Soulfire, 20, 1},
		{"wake", "Cold Wake", "Enemies near you when you dash become cold.", 150, "b.a.......b.a..##.b.a.##aa#.b.a#aaa#b.a##aaa#.b.a#aaa#b.a.##aa#.b.a..##.b.a......", 2, 4.15, 4.15, {40, 49}, Stat::Wake, 1, 1},
		{"dance", "Grave Dance", "For a second after a dash, 35% chance that a hit does nothing.", 150, "..#####...#bbbbb#.#bb#b#bb##bb#b#bb##bbbbbbb##aaaaaaa##aaaaaaa##a#aaa#a#.#.###.#.", 3, -4.15, 4.15, {55, 4}, Stat::Dance, 35, 1}};
	return D;
}
}

const AbilityDef& abilityDef(Ability a)
{
	static const AbilityDef D[] = {{"boneshield", 24}, {"harvest", 22}, {"reap", 10}, {"slam", 14}, {"lance", 7}, {"frostnova", 14}, {"step", 8}, {"fan", 9}, {"rain", 14}};
	return D[static_cast<int>(a)];
}

const std::vector<TalentDef>& talentDefs(Cls c)
{
	static const std::array<std::vector<TalentDef>, 3> T = [] {
		std::array<std::vector<TalentDef>, 3> all;
		for (int k = 0; k < 3; k++)
		{
			std::vector<TalentDef>& l = all[static_cast<size_t>(k)] = shape();
			for (const Own& o : own(static_cast<Cls>(k)))
			{
				TalentDef& d = l[static_cast<size_t>(o.at)];
				d.id = o.id; d.name = o.name; d.text = o.text; d.stat = o.stat; d.amount = o.amount; d.kind = o.kind;
				for (const TalentDef& q : shape()) if (std::string(q.id) == o.icon) d.icon = q.icon;
			}
		}
		return all;
	}();
	return T[static_cast<size_t>(c)];
}

int talentIndex(Cls c, const std::string& id)
{
	const std::vector<TalentDef>& D = talentDefs(c);
	const auto it = std::find_if(D.begin(), D.end(), [&](const TalentDef& d) { return id == d.id; });
	return it == D.end() ? -1 : static_cast<int>(it - D.begin());
}

bool Talents::ready(Cls c, int i) const
{
	const std::array<int, 2> need = talentDefs(c)[static_cast<size_t>(i)].need;
	return !has(i) && (need[0] < 0 || has(need[0]) || (need[1] >= 0 && has(need[1])));
}

/** Ingen talenter har kostet mer. Står det et høyere tall i lagringen, er den skadet, og dagens pris gjelder. */
constexpr int MostPaid = 10000;

bool Talents::add(Cls c, int i, int price)
{
	if (i < 0 || i >= TalentCount || has(i)) return false;
	const TalentDef& d = talentDefs(c)[static_cast<size_t>(i)];
	paid[static_cast<size_t>(i)] = price > 0 && price <= MostPaid ? price : d.cost;
	if (d.stat != Stat::Ability) { sum[static_cast<size_t>(d.stat)] += d.amount; return true; }
	for (int& q : slots) if (q < 0) { q = d.amount; break; }
	return true;
}

int Talents::spent() const { return std::accumulate(paid.begin(), paid.end(), 0); }

int oldSkillCost(const std::string& id)
{
	static const std::map<std::string, int> C = {{"heart", 8}, {"rest", 16}, {"feast", 28}, {"ribs", 45}, {"last", 70}, {"edge", 8}, {"reach", 16}, {"crush", 28}, {"blood", 45}, {"circle", 70}, {"bolt", 8}, {"fire", 16}, {"frost", 28}, {"ricochet", 45}, {"burst", 70}, {"foot", 8}, {"hands", 16}, {"fleet", 28}, {"throw", 45}, {"volley", 70}};
	const auto it = C.find(id);
	return it == C.end() ? 0 : it->second;
}

bool Save::learn(Cls c, int i)
{
	Talents& T = tree(c);
	if (i < 0 || i >= TalentCount || !T.ready(c, i)) return false;
	const int cost = talentDefs(c)[static_cast<size_t>(i)].cost;
	if (souls < cost) return false;
	souls -= cost;
	const bool ok = T.add(c, i); counted();
	return ok;
}

void Save::Builds::rename(int i, const std::string& s)
{
	std::string n; for (const char q : s) if (q >= ' ' && q <= '~' && n.size() < Longest && !(q == ' ' && n.empty())) n += q;
	while (!n.empty() && n.back() == ' ') n.pop_back();
	name[static_cast<size_t>(i)] = n;
}

bool Save::makeBuild(Cls c, bool copy)
{
	Builds& b = build(c);
	if (b.made) return false;
	b.made = true; b.other = copy ? tree(c) : Talents();
	if (copy) gear.kept[static_cast<size_t>(c)] = gear.worn[static_cast<size_t>(c)]; else gear.kept[static_cast<size_t>(c)].fill(0);
	return true;
}

bool Save::changeBuild(Cls c)
{
	Builds& b = build(c); const long long left = leftAfter(c);
	if (!b.made || left < 0) return false;
	souls = bounded(left); std::swap(tree(c), b.other); b.active = 1 - b.active; gear.change(c); counted();
	return true;
}

void Save::forget(Cls c) { souls = bounded(static_cast<long long>(souls) + tree(c).spent()); tree(c) = Talents(); counted(); }

void Save::counted() { for (size_t c = 0; c < trees.size(); c++) for (size_t s = 0; s < StatCount; s++) gear.talents[c][s] = trees[c].stat(static_cast<Stat>(s)); }
}
