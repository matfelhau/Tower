// Spillkjernen til Hollow Spire. Ren C++17 uten avhengighet til Unreal, så den kan testes for seg.
// Unreal-laget (TowerGameMode.cpp) gir inn styring og tid, og viser bildet og lyden som kommer ut.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <deque>
#include <iterator>
#include <map>
#include <set>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace tower
{
using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;

constexpr double Tau = 6.283185307179586;
inline double hyp(double a, double b) { return std::sqrt(a * a + b * b); }
inline double lerp(double a, double b, double t) { return a + (b - a) * t; }
inline double clampd(double v, double a, double b) { return v < a ? a : v > b ? b : v; }
inline int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
inline int fl(double v) { return static_cast<int>(std::floor(v)); }
inline int cei(double v) { return static_cast<int>(std::ceil(v)); }
inline int rnd(double v) { return static_cast<int>(std::floor(v + .5)); }
inline double wrapAngle(double a) { return std::atan2(std::sin(a), std::cos(a)); }

/** Tilfeldige tall fra et frø. Samme rekke som nettleserversjonen. */
struct Rng
{
	u32 a = 0;
	explicit Rng(u32 seed = 1) : a(seed) {}
	double next();
	int range(int lo, int hi) { return lo + fl(next() * (hi - lo + 1)); }
	template <class T> const T& pick(const std::vector<T>& l) { return l[static_cast<size_t>(next() * static_cast<double>(l.size()))]; }
	template <class T> std::vector<T> shuffle(std::vector<T> l)
	{
		for (int i = static_cast<int>(l.size()) - 1; i > 0; i--)
		{
			const int j = fl(next() * (i + 1));
			std::swap(l[static_cast<size_t>(i)], l[static_cast<size_t>(j)]);
		}
		return l;
	}
};

// ---------------------------------------------------------------- tallverdier (Data.cpp)
/** Navnet på spillet står bare her og i Config/DefaultGame.ini. Mappen for lagring har et eget, fast navn, så navnet kan byttes. */
constexpr const char* GameTitle[] = {"Hollow", "Spire"};
/** Små utgaver øker det siste tallet, store det midterste. Legg alltid en ny liste øverst i releases(). */
constexpr const char* GameVersion = "0.2.1";
struct Release { const char* version; std::vector<const char*> news; };
const std::vector<Release>& releases();
constexpr int SaveVersion = 6;

enum class Cls { Warrior, Wizard, Hunter };
enum class Foe { Skjelett, Vokter, Druknet, Bueskytter, Gjenferd, Minne, Klokkeren, Gast, Kaller, Vakt, Skalle, Falsk, Kormester, Sanger, Dronning, Tyv, Dukke };
enum class Theme { Krypt, Druknet, Kapell, Galleri, Klokke, Celler, Koret, Hoffet };
enum class Rule { Gjenreis, Tidevann, Morke, Speil, Fanger };
enum class Goal { Sjeler, Nokkel, Lys, Boss };
enum class Layout { Slange, Stjerne, Ring, Floke, Arena };
enum class Move { Hugg, Skudd, Sprang, Boss, Bolge, Vifte, Vekk, Krans, /** Kreftene til The Named Dead. */ Kast, Frys, Rop };

struct ClassDef
{
	const char* id; const char* name; const char* weapon; const char* text;
	int hp; double speed, cool; bool melee; int dmg, heavy; double reach, arc, knock, heavyKnock;
	double splash; int pierce; double shot, range; u32 color;
};
/** grade: laveste vanskelighetsgrad (dør) der fienden dukker opp. */
struct FoeDef { const char* id; const char* name; int grade; int hp; double speed, reach, wind, rest; Move ai; double shot, size; bool fly; };
struct ThemeDef
{
	const char* id; const char* name; int rule; std::vector<Goal> goals;
	std::vector<std::pair<Foe, double>> foes; bool boss; u32 flame, mote;
};
struct RuleDef { const char* text; };

constexpr int TowerTabs = 6;
constexpr double DashLength = 3.3, DashTime = .24, DashCool = .65;
const ClassDef& classDef(Cls c);
const FoeDef& foeDef(Foe f);
const ThemeDef& themeDef(Theme t);
const RuleDef& ruleDef(Rule r);

/** En bestemt etasje bak en dør. rooms 0 = vanlig planløsning. crowd ganges med antall fiender per rom. */
struct DoorFloor { const char* title; Theme theme; int rule; Goal goal; int rooms; double crowd; };
/** En dør i den trygge etasjen. Ny dør: legg til en linje i Data.cpp. Uten egne etasjer trekkes en tilfeldig runde med planRun(loop). */
struct DoorDef { const char* id; const char* name; const char* text; int grade; const char* needs; Foe boss; int loop; std::vector<DoorFloor> floors; /** Tårnet uten topp (Stair.cpp). Etasjene lages mens man klatrer. */ bool endless = false; };
const std::vector<DoorDef>& doorDefs();

/** Det talentene gir. Mengdene legges sammen. Ability låser opp en evne i stedet. Nye settes inn før Count. */
enum class Stat { Ability, Hearts, FloorHeal, Feast, LastBreath, Third, Reach, Knock, Blood, Whirl, Bolt, Burn, Frost, Bounce, Nova, Speed, Haste, DashCd, Throw, Volley, Pierce, Crit, CritDmg, Execute, Rage, Giant, Greed, Armor, Thorns, Steady, Cooldown, AbilityDmg, Echo, Storm, Contagion, Dash2, DashFar, KillDash, Leech, Soulfire, Wake, Dance, Lifesteal, Count };
enum class Ability { Shield, Harvest, Reap, Slam, Lance, FrostNova, Step, Fan, Rain };
constexpr int AbilityCount = 9, SlotCount = 3, TalentCount = 64;
struct AbilityDef { const char* talent; double cool; };
const AbilityDef& abilityDef(Ability a);
/** x, y er plassen i treet. kind: 0 liten, 1 viktig, 2 evne, 3 nøkkel. */
struct TalentDef { const char* id; const char* name; const char* text; int cost; const char* icon; int branch; double x, y; std::array<int, 2> need; Stat stat; int amount, kind; };
const std::vector<TalentDef>& talentDefs(Cls c);
int talentIndex(Cls c, const std::string& id);
/** Det en ferdighet kostet i treet fra før 0.1.0, 0 for ukjente. Sjelene gis tilbake når lagringen leses. */
int oldSkillCost(const std::string& id);

/** Det én helt har kjøpt, og evnene på tastene (-1 er tom). */
struct Talents
{
	std::array<int, SlotCount> slots{{-1, -1, -1}};
	bool has(int i) const { return paid[static_cast<size_t>(i)] > 0; }
	int stat(Stat s) const { return sum[static_cast<size_t>(s)]; }
	/** Kan kjøpes hvis sjelene strekker til. */
	bool ready(Cls c, int i) const;
	/** Uten price regnes dagens pris. */
	bool add(Cls c, int i, int price = 0);
	/** Det spilleren faktisk har betalt. Det er dette som gis tilbake, også om prisene endres i en ny utgave. */
	int spent() const;

	int price(int i) const { return paid[static_cast<size_t>(i)]; }

private:
	std::array<int, TalentCount> paid{}; std::array<int, static_cast<size_t>(Stat::Count)> sum{};
};

// ---------------------------------------------------------------- gear (Gear.cpp)
/** Alle plassene på kroppen, også de som åpnes i senere utgaver. Lagringen bruker id-ene i spotDef, ikke tallene. */
enum class GearSpot { Weapon, Head, Neck, Shoulders, Cloak, Chest, Belt, Legs, Feet, Wrists, Hands, Ring1, Ring2, Ring3, Ring4, Trinket1, Trinket2, Pet };
constexpr int SpotCount = 18, HeroCount = 3, StatCount = static_cast<int>(Stat::Count);
/** Slaget av gjenstand som passer på en plass. */
enum class Wear { Weapon, Head, Neck, Shoulders, Cloak, Chest, Belt, Legs, Feet, Wrists, Hands, Ring, Trinket, Pet };
struct SpotDef { const char* id; const char* name; Wear wear; bool open; };
const SpotDef& spotDef(GearSpot s);
enum class Rarity { Common, Rare, Epic, Legendary };
struct RarityDef { const char* id; const char* name; const char* icon; u32 color; int lines; };
const RarityDef& rarityDef(Rarity r);
/** Det en gjenstand er. hero er -1 når alle kan bruke den. For våpen er id også våpentypen. */
struct BaseDef { const char* id; const char* name; Wear wear; int hero; const char* icon; /** Eget navn når den er rare, fordi tegningen er en annen ting. */ const char* rare = nullptr; };
const std::vector<BaseDef>& baseDefs();
/** En egenskap gear kan ha. text har %d der tallet står. wears er plassene den kan komme på, og least den laveste sjeldenheten. cap er det meste en helt får av den fra alt hen har på. */
struct PowerDef { const char* id; Stat stat; const char* text; const char* before; const char* after; int lo, hi, cap; Rarity least; std::vector<Wear> wears; };
const std::vector<PowerDef>& powerDefs();
struct Item
{
	int id = 0, base = 0; Rarity rarity = Rarity::Common; /** Plass i powerDefs() og mengde. Den første gir navnet. */ std::vector<std::pair<int, int>> powers;
	/** Funnet i runden som pågår, og ikke trygt ennå. */ bool loose = false; /** Det en nyere utgave har skrevet på gjenstanden. */ std::string extra;
	const BaseDef& def() const { return baseDefs()[static_cast<size_t>(base)]; }
	std::string name() const; std::string icon() const; /** Sjeldenheten og hva det er, som «Epic helm». */ std::string kind() const; int stat(Stat s) const;
	/** Hvor mange ganger den er forsterket i The Forge, og hvor mange ganger en egenskap er byttet. */ int level = 0, turned = 0; static constexpr int MostLevel = 3;
	/** Egenskapene slik de virker, med det The Forge har lagt til. powers er slik den ble funnet. */ std::vector<std::pair<int, int>> lines() const;
	/** Det neste nivået der minst én egenskap blir bedre, eller 0. */ int nextLevel() const; /** Den samme på et annet nivå. */ Item at(int l) const { Item i = *this; i.level = l; return i; }
	/** Prisene i The Forge: gull den selges for, gull og jern til nivå to, og sjeler for å bytte en egenskap. */ int price() const; int goldTo(int to) const; int ironTo(int to) const; int soulsToTurn() const;
};
/** Alt gear, felles for heltene. Hver gjenstand finnes ett sted, og heltene låner den. */
struct Gear
{
	using Worn = std::array<std::array<int, SpotCount>, HeroCount>;
	std::vector<Item> items; int next = 1; /** Id-en til det hver helt har på, 0 er tomt. */ Worn worn{}; /** Så mange solgte ting huskes. Går man over, forsvinner de eldste. */ static constexpr int MostSold = 5000; /** Det oppsettet som ikke er i bruk, har på. Tingene kan også være på i det andre. */ Worn kept{};
	/** Bytter det helten har på med det andre oppsettet. Det en annen helt har tatt på, blir hos den. */ void change(Cls c); /** Tingen er med i et oppsett som ikke er i bruk. */ bool spared(int id) const;
	const Item* find(int id) const;
	int on(Cls c, GearSpot s) const { return worn[static_cast<size_t>(c)][static_cast<size_t>(s)]; }
	/** Hvem som har den på, og hvor. */ bool wearer(int id, Cls& c, GearSpot& s) const;
	static bool fits(const Item& it, Cls c, GearSpot s);
	/** Gir gjenstanden en ny id og svarer med den. */ int add(Item it);
	/** Tar den på. Det som var på plassen, går tilbake i sekken. */ bool wear(Cls c, GearSpot s, int id);
	bool strip(Cls c, GearSpot s);
	/** Runden er over: det som er funnet, blir trygt eller borte. before er det heltene hadde på da den startet. */ void settle(bool keep, const Worn& before);
	/** Det en helt får av gear, etter takene. */ int stat(Cls c, Stat s) const { return capped(s, sum[static_cast<size_t>(c)][static_cast<size_t>(s)]); }
	/** Det hver helt har fra talentene. Save fører det hit når de endres, så sammenligningen vet hva som er på grensen. */ std::array<std::array<int, StatCount>, HeroCount> talents{};
	/** Så mye en egenskap kan bli med talenter og gear til sammen. */ static int most(Stat s);
	/** Det helten har til sammen når gear gir gear_. */ int total(Cls c, Stat s, int gear_) const { return std::min(most(s), talents[static_cast<size_t>(c)][static_cast<size_t>(s)] + capped(s, gear_)); }
	/** Sant når mer gear ikke hjelper helten. */ bool full(Cls c, Stat s, int gear_) const { return total(c, s, gear_) >= total(c, s, gear_ + 1); }
	static int capped(Stat s, int n);
	/** Sant når it gjør minst ett tall bedre og ingen dårligere for helten. */ bool better(Cls c, const Item& it) const;
	/** Det som står når en ting ikke endrer noe for helten. */ const char* same(Cls c, const Item& it) const;
	/** Det som endrer seg for helten om old byttes med it, som plass i powerDefs() og mengde. */ std::vector<std::pair<int, int>> compare(Cls c, const Item& it, const Item* old) const;
	/** Den beste plassen å bytte: en tom, ellers den der helten får mest eller taper minst. */ GearSpot best(Cls c, const Item& it) const;
	/** Det som er solgt siden forrige runde. Det kan kjøpes tilbake for samme pris. */ std::vector<Item> sold;
	/** En egenskap som skal byttes, og de tre man velger mellom. Den lagres, så ingen mister sjeler om spillet lukkes. */ struct Turn { int id = 0, line = 0; std::vector<std::pair<int, int>> to; } turn;
	/** Selger. Det noen har på, og det som venter på et valg, selges ikke. Svarer med prisen, eller 0. */ int sell(int id); /** Legger det solgte tilbake i sekken. */ bool rebuy(size_t i);
	bool raise(int id); /** Finner tre nye egenskaper å bytte med. */ bool offer(int id, int line, Rng& r); /** Bytter med nummer i av de tre, eller beholder den gamle når i er under 0. */ bool choose(int i);
	std::string write() const;
	/** Leser en linje. false når utgaven ikke kjenner den. */ bool read(const std::string& k, int n, const std::string& rest);
	/** Etter siste linje: ting med et nummer som var brukt eller for høyt, får et nytt. */ void finish();
	void count();

private:
	/** Så høyt et nummer kan bli. Høyere tall kommer bare fra en skadet lagring. */ static constexpr int TopId = 1000000000;
	std::array<std::array<int, StatCount>, HeroCount> sum{}; /** Numrene til ting denne utgaven ikke kjenner. */ std::set<int> strange; std::vector<Item> spare;
};
/** Ny gjenstand. tier er hvor langt man er kommet: 0 er den første døren. */
Item rollItem(Rng& r, Cls hero, int tier, Rarity least = Rarity::Common);
/** Egenskapen i ord. Et tall under 0 er det man mister. */ std::string powerText(const PowerDef& d, int n);
struct BranchDef { const char* name; const char* text; u32 color; };
const BranchDef& branchDef(int i);
const char* goalText(Goal g);
u32 hexColor(const char* h);

// ---------------------------------------------------------------- etasjegeneratoren (Gen.cpp)
constexpr int GridN = 96, Pitch = 18;
inline int at(int i, int j) { return i < 0 || j < 0 || i >= GridN || j >= GridN ? -1 : i * GridN + j; }

struct Cell
{
	int i = 0, j = 0; double h = 0; bool used = false, solid = false, keep = false, bare = false; int room = -1; /** Cellen ruten er i, som plass i Floor::cages. */ int cage = -1;
	bool isFree() const { return used && !solid; }
};
/** To utganger: den trygge veien til en kiste med sjeler, eller den farlige til en med gear. */
enum class Road { None, Souls, Gear };
/** Noe som kan knuses: 0 krukke, 1 kasse, 2 tønne, 3 og 4 kiste inntil veggen langs x og z. */
struct Pot { double x, z; int kind; bool gone = false; /** Sjeler i en kiste. */ int loot = 1; /** Skinn på gulvet rundt, 0 er ingen. */ u32 glow = 0; /** Kisten som ble lovet over døren. */ Road road = Road::None; /** Gear fra kisten er minst rare. */ bool rich = false; /** Kan ikke åpnes før tiden er kommet hit. */ double shut = 0; };
/** Hva et rom er til i etasjen. Et rom i Rooms.cpp kan passe til flere. */
enum Job { JobStart = 1, JobFight = 2, JobTreasure = 4, JobRest = 8, JobGoal = 16 };
/** Hvordan et rom kan snus: bare speiles mot høyre og venstre, alle veier, eller bytte om de to bakveggene så det som står inntil dem, fortsatt gjør det. */
enum Turn { TurnMirror = 0, TurnAny = 1, TurnSwap = 2 };
/** Rom som hører sammen: et vaktrom ligger alltid ved en celleblokk. */
enum Kin { KinNone, KinBlock, KinGuard };
/** Et rom som data. grade: laveste vanskelighetsgrad. Tegnene er forklart i Rooms.cpp. */
struct RoomDef { const char* name; Theme theme; int grade, jobs, turn; std::vector<const char*> map, sets; int kin = KinNone; };
const std::vector<RoomDef>& roomDefs();
/** def peker inn i roomDefs(), set er møbleringen, og turn er hvordan det er snudd: 1 speilet i x, 2 i z, 4 x og z byttet. */
struct Room { int id = 0, def = -1, set = 0, turn = 0, job = JobStart, cx = 0, cz = 0; bool low = false; std::vector<int> links; };
struct Wall { int i = 0, j = 0; bool fx = false, fz = false; double h = 0; int dc = -1; };
struct FoeSpawn { Foe type; int cell; };
struct Decor { int cell; double v, a, x, z; };
struct FloorSpec { Theme theme = Theme::Krypt; std::vector<Rule> rules; Goal goal = Goal::Sjeler; int layout = -1; u32 seed = 1; int depth = 0, loop = 0;
	int grade = 1, rooms = 0; double crowd = 1; Foe boss = Foe::Klokkeren; const char* title = nullptr; bool hub = false; /** Forbannelsen Dead Candles: ingen fakler på veggene. */ bool unlit = false; /** Ett av rommene låser seg (Horde.cpp). */ bool horde = false; /** Etasjen ender med to dører å velge mellom. */ bool fork = false; /** Veien som førte hit. */ Road road = Road::None;
	bool has(Rule r) const;
};
/** Fast pynt. x og z flytter den fra midten av ruten. */
struct Fixture { const char* prop; int cell; double x = 0, z = 0; };
/** Dør i en vegg. i, j er veggruten, fx sier at veggen vender mot +x (ellers +z), og front er gulvruten foran. */
struct Doorway { int i = 0, j = 0; bool fx = false; int front = -1; /** Buen til The Endless Stair, uten fløyer. */ bool stair = false; /** Hva som venter bak den ene av to dører. */ Road road = Road::None; double x() const { return fx ? i + .5 : i; } double z() const { return fx ? j : j + .5; } };
/** En dør med gitter, eller en port over en gang. Den åpnes med spaken i ruten lever og stenger rutene i tiles. fx sier at den vender mot +x (ellers +z). */
struct Bars { enum Kind { Cell, Iron, Port } kind = Cell; bool fx = false; double x = 0, z = 0; std::vector<int> tiles; int lever = -1; /** Cellen bak, eller -1. */ int cage = -1; };
/** Den som sitter i cellen. */
enum class Inmate { Friend, Enemy, Treasure };
/** En celle. spot er ruten fangen står i. mute er sant når fangen ikke svarer. */
struct Cage { std::vector<int> cells; int spot = -1, bars = -1, room = -1; Inmate who = Inmate::Treasure; Foe foe = Foe::Skjelett; int line = 0; bool mute = false; };
struct Floor
{
	FloorSpec spec; Layout layout = Layout::Slange; std::vector<Cell> cells; std::vector<Room> rooms; int start = 0, gate = 0, need = 1, blocked = 0;
	std::vector<FoeSpawn> foes; std::vector<int> lights; std::vector<Wall> walls; std::vector<Decor> decor; std::vector<Pot> pots; std::vector<Doorway> doors; std::vector<int> posts; int stone = -1, altar = -1, desk = -1, anvil = -1, runes = -1; std::vector<Fixture> fixtures; std::vector<Bars> bars; std::vector<Cage> cages;
	/** Rommet til The Horde eller -1, portene inn til det, og plassen til kisten. */ int horde = -1; std::vector<Bars> gates; Pot prize{0, 0, 3};
	const char* name() const { return spec.title ? spec.title : theme().name; }
	const ThemeDef& theme() const { return themeDef(spec.theme); }
	Cell* cell(int n) { return n < 0 || !cells[static_cast<size_t>(n)].used ? nullptr : &cells[static_cast<size_t>(n)]; }
	Cell& start_() { return cells[static_cast<size_t>(start)]; }
	Cell& gate_() { return cells[static_cast<size_t>(gate)]; }
};
Floor buildFloor(const FloorSpec& spec);
/** Den trygge etasjen: dørene, de andre heltene (posts) og steinen med rekorder. */
/** pieces er hvor mye gear som er samlet. Hyllene i The Vault fylles etter det. */ Floor buildHub(int pieces = 0, bool legend = false);
/** Hvor fulle hyllene er: 0 er tomme, 1 halvfulle og 2 fulle. */ int shelved(int pieces);
std::vector<int> flood(const std::vector<Cell>& cells, int from);
/** Sjelene i kisten på den trygge veien. depth er etasjen, fra 0. */ int roadSouls(int depth);
/** Rutene slik de er når portene er åpne, og cellene også hvis cells er sant. */
std::vector<Cell> unbarred(const Floor& F, bool cells);
std::vector<FloorSpec> planRun(u32 seed, int loop);
std::vector<FloorSpec> planDoor(const DoorDef& d, u32 seed);
/** Etasje i (fra 0) i tårnet uten topp. Samme frø gir samme etasje, uansett hvor man begynner. */
FloorSpec stairFloor(u32 seed, int i);

// ---------------------------------------------------------------- grafikkdata og pikselmotor (Render.cpp)
struct Frame { int x, y, w, h, ox, oy; };
struct Anim { int first = 0, len = 0, dirs = 1; };
struct Sheet
{
	int W = 0, H = 0; std::vector<Frame> f; std::map<std::string, int> names; std::map<std::string, Anim> a;
	std::map<std::string, std::vector<std::array<float, 4>>> flames; std::vector<u8> r, g, b;
};
struct Glyph { int w = 0, adv = 0, left = 0; std::array<u16, 20> rows{}; };
/** Et ikon til menyene i ferdige farger, side x side piksler. Alfa 0 er tomt. */
struct Icon { int side = 0; std::vector<u32> px; };
struct Picture { int w = 0, h = 0; std::vector<u32> px; };
struct Assets
{
	std::map<std::string, Icon> icons; /** Bilder av stedene i journalen. */ std::map<std::string, Picture> views;
	std::vector<std::string> matNames; std::vector<std::vector<u32>> ramps; std::map<std::string, Sheet> sheets; std::map<int, Glyph> font;
	bool load(const u8* data, size_t size);
	int mat(const char* n) const;
	const std::vector<u32>& ramp(const char* n) const { return ramps[static_cast<size_t>(mat(n))]; }
};
struct Light { double x, y, z, i, r; bool soul; };
struct Prop { int frame; double x, y, z; int cell; };
struct Flame { double x, y, z, s; int cell; };
struct Ink { u32 c = 0; int mode = 0; }; // 0 ingenting, 1 halv, 2 hel, 3 mørk
/** flash er fargen figuren lyser opp mot, og lean er hvor mange piksler hodet kastes til siden. */
struct ActorStyle { u32 flash = 0, half = 0, xray = 0, rim = 0; double dissolve = 0, lean = 0; bool fade = false, ghost = false; /** Bare et mørkt omriss. */ bool dark = false; /** Hvor stor figuren er. */ double size = 1; };

inline u32 mix(u32 a, u32 b) { return (((a & 0xfefefe) >> 1) + ((b & 0xfefefe) >> 1)) | 0xff000000u; }

class Renderer
{
public:
	static constexpr double KY = 29.394, DX = -.612372, DY = -.5;
	const Assets* A = nullptr; int VW = 0, VH = 0; std::vector<u32> FB; std::vector<float> ZB;
	std::vector<Flame> flames; std::vector<char> wallSet; u32 Ink0 = 0, White = 0, Red = 0; std::array<double, 16> bayer{};

	void init(const Assets& assets);
	void size(int w, int h);
	void build(Floor& floor);
	void addLight(const Light& l);

	void begin(double x, double y, double z, double ox = 0, double oy = 0);
	/** Så mye av en piksel kameraet står forbi den første kolonnen og raden. Bildet vises forskjøvet så mye, så rulling blir jevn. */
	double subX = 0, subY = 0;
	/** Helten i sitt eget lag, så hen også flyttes jevnt. x, y er plassen i spillbildet, dx, dy brøkdelen i tillegg. */
	struct Layer { int x = 0, y = 0, w = 0, h = 0; double dx = 0, dy = 0; std::vector<u32> px; } hero;
	void heroBegin() { lifting = true; }
	void heroEnd(double x, double y, double z);
	void lift();
	void project(double x, double y, double z, int& X, int& Y) const { X = rnd((x - z) * 24) - cxp; Y = rnd((x + z) * 12 - y * KY) - cyp; }
	static double depth(double x, double y, double z) { return DX * (x + z) + DY * y; }
	void toWorld(double X, double Y, double y, double& x, double& z) const { const double s = (Y + cyp + y * KY) / 12, d = (X + cxp) / 24; x = (s + d) / 2; z = (s - d) / 2; }
	double dither(int X, int Y) const { return bayer[static_cast<size_t>((Y & 3) * 4 + (X & 3))]; }

	/** Form på gulvet: fn(dx, dz, X, Y) gir fargen i hvert punkt. */
	template <class Fn> void ground(double x, double z, double h, double r, Fn fn, double lift = 0)
	{
		const double y = h + lift;
		const int X0 = std::max(0, fl((x - z) * 24 - cxp - r * 34)), X1 = std::min(VW, cei((x - z) * 24 - cxp + r * 34));
		const int Y0 = std::max(0, fl((x + z) * 12 - y * KY - cyp - r * 17)), Y1 = std::min(VH, cei((x + z) * 12 - y * KY - cyp + r * 17));
		for (int Y = Y0; Y < Y1; Y++)
			for (int X = X0; X < X1; X++)
			{
				const double s = (Y + .5 + cyp + y * KY) / 12, d = (X + .5 + cxp) / 24, zz = DX * s + DY * y;
				const size_t p = static_cast<size_t>(Y * VW + X);
				if (lift != 0 ? zz > ZB[p] : std::fabs(ZB[p] - zz) > .07) continue;
				const Ink q = fn((s + d) / 2 - x, (s - d) / 2 - z, X + cxp, Y + cyp);
				if (q.mode) FB[p] = q.mode == 1 ? mix(FB[p], q.c) : q.mode == 3 ? mix(FB[p], Ink0) : q.c;
			}
	}
	void shadow(double x, double z, double h, double r);
	int frame(const Sheet& s, const char* anim, double dir, int i) const;
	double covered(const Sheet& s, int fi, double x, double y, double z) const;
	void actor(const Sheet& s, int fi, double x, double y, double z, const ActorStyle& o);
	/** Pynt som beveger seg, som en dør. Den tegnes i hvert bilde, før figurene. */
	void moving(const char* name, double x, double y, double z);
	/** Én lys piksel rundt figuren og én mørk utenfor. Hull i figuren regnes med. */
	void outline(const Sheet& s, int fi, double x, double y, double z, u32 c);
	/** Om (X, Y) i spillbildet er på figuren. */
	bool touches(const Sheet& s, int fi, double x, double y, double z, double X, double Y) const;
	void flame(double x, double y, double z, double s, double t, double i, const char* ramp = nullptr);
	/** Døråpningen med fløyer. open 0..1, chains 0..1 er lenkene som faller av. */
	void door(const Doorway& d, double t, double open, double chains);
	void stair(const Doorway& d, double t);
	/** Merket over en av to dører: hva som venter, og hodeskaller når det er farlig. */ void medal(const Doorway& d, double t, bool near_);
	/** Stillestående figur til en meny, ferdig farget i rammens egen størrelse. dark gir bare omrisset. */
	/** Arket er tegnet om, så bildene fra det må lages på nytt. */ void forget(const Sheet& S) { for (auto i = pictures.begin(); i != pictures.end();) i = i->first.first == &S ? pictures.erase(i) : std::next(i); }
	const std::vector<u32>& picture(const Sheet& s, int fi, bool dark);
	void glow(double x, double y, double z, int r, u32 c);
	void orb(double x, double y, double z, int r, const char* ramp);
	void water(double wy, double t);
	void dark();
	/** Et lys i bevegelse, med radius r i ruter og styrke k. Alle lysene tennes samlet av shine(). (Light.cpp) */
	void lamp(double x, double y, double z, double r, u32 c, double k);
	void shine();
	static constexpr size_t MostLamps = 20; bool living = true;
	void dim(int k);
	void eyes();
	void portrait(int cls, int i, int X, int Y, double t);
	void px(int X, int Y, u32 c) { if (X >= 0 && Y >= 0 && X < VW && Y < VH) FB[static_cast<size_t>(Y * VW + X)] = c; }
	void pxz(int X, int Y, u32 c, double z) { if (X >= 0 && Y >= 0 && X < VW && Y < VH) { const size_t p = static_cast<size_t>(Y * VW + X); if (z < ZB[p]) FB[p] = c; } }
	template <class Fn> void line(int x0, int y0, int x1, int y1, double z, Fn color)
	{
		const int n = std::max(std::max(std::abs(x1 - x0), std::abs(y1 - y0)), 1);
		for (int i = 0; i <= n; i++) { const double t = static_cast<double>(i) / n; pxz(rnd(x0 + (x1 - x0) * t), rnd(y0 + (y1 - y0) * t), color(t), z); }
	}
	std::array<int, 4> bakedBounds() const { return {WX, WY, WW, WHt}; }

private:
	std::map<std::pair<const Sheet*, int>, std::vector<u32>> pictures;
	bool lifting = false; std::vector<std::pair<size_t, u32>> under;
	Floor* F = nullptr; std::vector<Light> lights, close; std::vector<Prop> props;
	int WX = 0, WY = 0, WW = 0, WHt = 0, c0 = 0, c1 = 0, r0 = 0, r1 = 0, cxp = 0, cyp = 0; double AMB = 0; int REMAP = -1, themeI = 0, flameRamp = 0, stoneMat = 0; u32 BG = 0;
	std::vector<u32> WC, LUT; /** WZ er dybden i etasjen, WB er dybden uten pynt. */ std::vector<float> WZ, WB; std::vector<u8> WL; std::vector<std::pair<int, u32>> glowing; std::array<u8, 256> EMI{}; std::vector<int> RL;
	struct Dia { int x, y, u, v; double a, b; }; std::vector<Dia> dia; std::array<double, 256> NX{}, NY{}, NZ{}, TV{}; std::array<u8, 256> TW{}; std::array<int, 256> sinT{};
	const Sheet *tex = nullptr, *propSheet = nullptr;

	/** Lyset som legges til akkurat nå. Tomt når hele etasjen tegnes. */
	const Light* fresh = nullptr;
	bool reaches(double x, double y, double z) const { const double a = fresh->x - x, b = fresh->y - y, c = fresh->z - z; return a * a + b * b + c * c < fresh->r * fresh->r; }
	void theme(Theme t);
	void pickLights(double x, double z, double r);
	void put(int X, int Y, double z, int mt, int tn, double x, double y, double zz, double nx, double ny, double nz, double mul, double fade);
	void column(int X, int Y0, int Y1, double s, double x, double z, double nx, double nz, int u, int dc, bool mirror);
	void faceX(double x1, double z0, double z1, double ya, double yb, int dc = -1, int uo = 0);
	void faceZ(double z1, double x0, double x1, double ya, double yb, int dc = -1, int uo = 0);
	void boxTop(double x0, double x1, double z0, double z1, double y);
	void wallBox(const Wall& w, double x0, double x1, double z0, double z1);
	void tile(const Cell& c);
	void wall(const Wall& w);
	void table(double x, double y, double z, double fill);
	u32 pcol(int m, int g, int b) const;
	u32 ecol(int m) const;
	void prop(const Prop& q);
	void bake(double x0, double y0, double x1, double y1);
	void addProp(const std::string& n, double x, double y, double z, int cell);
	static u32 scaled(u32 c, int k) { const u32 e = static_cast<u32>(k); return 0xff000000u | ((((c & 0xff00ff) * e) >> 3) & 0xff00ff) | ((((c >> 8 & 255) * e) >> 3) << 8); }
	void scaleAt(size_t p, int k) { FB[p] = scaled(FB[p], k); }
	int gloom(int X, int Y) const;
	/** Lyset i hver piksel, med rødt, grønt og blått i hver sine 16 biter, og hvor på skjermen det er regnet ut. */
	struct Lamp { double x, y, z, r; u32 c; double k; }; std::vector<Lamp> lamps; std::vector<std::uint64_t> field; std::vector<float> across; int stride = 0; std::array<int, 4> shone{};
	int relief(int X, int Y) const;
};

/** Laget med tekst og knapper. Det har finere piksler enn spillet, så skriften blir lett å lese. Alfa 0 er gjennomsiktig. */
struct Canvas
{
	/** En tekst eller en flate. Flater har ingen tekst. */ struct Drawn { int x, y, w, h; std::string s; };
	const Assets* A = nullptr; int W = 0, H = 0; std::vector<u32> px;
	/** Alt som tegnes, holder seg innenfor dette: venstre, topp, høyre og bunn. */ std::array<int, 4> box{};
	/** Testene fyller denne med plassen til hver tekst, for å se om noe går over i noe annet. */ std::vector<std::array<int, 4>>* notes = nullptr; /** Og denne med alle tekster og flater, i rekkefølgen de tegnes. */ std::vector<Drawn>* drawn = nullptr;
	void size(int w, int h) { W = w; H = h; px.assign(static_cast<size_t>(w * h), 0); clip(); }
	void clip() { box = {0, 0, W, H}; }
	void clip(int x, int y, int w, int h) { box = {std::max(0, x), std::max(0, y), std::min(W, x + w), std::min(H, y + h)}; }
	void clear() { clip(); std::fill(px.begin(), px.end(), 0u); }
	void rect(int x, int y, int w, int h, u32 c);
	/** Bilde med w x h piksler. */
	void image(int x, int y, const std::vector<u32>& a, int w, int h, int scale = 1);
	/** Gjør det som alt er tegnet, mørkere. */
	void shade(int x, int y, int w, int h);
	void text(int x, int y, const std::string& s, u32 c, int scale = 1, bool outline = false, bool title = false);
	int textWidth(const std::string& s, int scale = 1) const;
	std::vector<std::string> wrap(const std::string& s, int width) const;
};

// ---------------------------------------------------------------- lyd (Audio.cpp)
// Ting som knuses: Smash er krukker, Crate er kasser og tønner, Chest er kister.
// The Endless Cells: Lever er spaken, Bars gitterporten, Cage buret som senkes, Friend og Fiend fangen som slippes ut, Alarm vaktrommet.
// Sjefene: Seal når dørene låses, Ringer og Warden når de kommer, Herald når navnet vises, Fallen når sjefen er slått.
// Killing Spree: Spree ved ti, Blaze ved tjuefem, Rampage ved femti, Cooled når rekken slutter.
// The Horde: Wave når en bølge kommer, Cleared når rommet er ryddet. Seal passer når dørene smeller igjen.
// The Drowned Queen: Queen når hun kommer, Rise når vannet stiger ett trinn, Ripple der noe er på vei opp, Dive og Surface når hun synker og stiger, Drowned når en druknet stiger, Lash når ankeret slår i vannet.
// The Choirmaster: Maestro når han kommer, Toll når et angrep slår ut, Hush når en sanger blir borte.
// Gear: Rare, Epic og Legend når noe sjeldent faller, Take når det plukkes opp, Equip når det tas på, Sell, Upgrade (tredje slag etter 0,84 s), Enchant og Gem i The Forge.
// The Named Dead: Named når den dukker opp, Unnamed når den faller. The Grave Robber: Jingle hvert halve sekund mens den er nær, Sack når sekken sprekker, Portal når portalen åpner seg.
// Evnene: Shield, Harvest, Reap, Slam, Lance, Freeze (Winter Grave), Vanish (Shadow Step) og Fan.
// Echoes: Flame, Bones og Souls når en i familien velges, og ...All når alle tre er samlet. Curse er The Bargain.
enum class Sfx { Swing, Heavy, Lunge, Hit, Crush, Stick, Block, Draw, Shot, Magic, Hex, Boom, Dash, Hurt, Bone, Collapse, Slump, Fade, Groan, Rattle, Whisper, Soul, Bell, Candle, Gate, Locked, Unlock, Learn, Death, Roar, Click, Smash, Freeze, Slam, Vanish, Shield, Harvest, Reap, Lance, Fan, Flame, Bones, Souls, FlameAll, BonesAll, SoulsAll, Curse, Crate, Chest, Lever, Bars, Cage, Friend, Fiend, Alarm, Seal, Ringer, Warden, Herald, Fallen, Spree, Blaze, Rampage, Cooled, Wave, Cleared, Queen, Rise, Ripple, Dive, Surface, Drowned, Lash, Maestro, Toll, Hush, Take, Equip, Sell, Upgrade, Enchant, Gem, Rare, Epic, Legend, Named, Unnamed, Jingle, Sack, Portal };
constexpr const char* SfxNames[] = {"swing", "heavy", "lunge", "hit", "crush", "stick", "block", "draw", "shot", "magic", "hex", "boom", "dash", "hurt", "bone", "collapse", "slump", "fade", "groan", "rattle", "whisper", "soul", "bell", "candle", "gate", "locked", "unlock", "learn", "death", "roar", "click", "smash", "freeze", "slam", "vanish", "shield", "harvest", "reap", "lance", "fan", "flame", "bones", "souls", "flameall", "bonesall", "soulsall", "curse", "crate", "chest", "lever", "bars", "cage", "friend", "fiend", "alarm", "seal", "ringer", "warden", "herald", "fallen", "spree", "blaze", "rampage", "cooled", "wave", "cleared", "queen", "rise", "ripple", "dive", "surface", "drowned", "lash", "maestro", "toll", "hush", "take", "equip", "sell", "upgrade", "enchant", "gem", "rare", "epic", "legend", "named", "unnamed", "jingle", "sack", "portal"};
constexpr size_t SfxCount = std::size(SfxNames);
/** Hvor sterkt en lyd høres, og fra hvilken side: -1 er venstre, 1 er høyre. */
struct Spot { double volume = 1, pan = 0; Spot() = default; Spot(double v, double p = 0) : volume(v), pan(p) {} Spot operator*(double k) const { return {volume * k, pan}; } };
/** Et opptak: prøvene ligger kanal for kanal etter hverandre i tid (v h v h), 16 bit. */
struct Clip { int channels = 1; std::vector<std::int16_t> a; size_t frames() const { return a.size() / static_cast<size_t>(channels); } };
/** Et rom av stein: lyden går rundt i åtte ulike lange ganger og dør langsomt ut. */
class Hall
{
public:
	void size(int rate);
	void step(float in, float& l, float& r);

private:
	std::array<std::vector<float>, 8> line; std::array<size_t, 8> pos{}; std::array<float, 8> damp{}, keep{};
};
/** Notene til The Choirmaster. Spillet teller tiden i kampen, slår ut når next() når null, og sender tiden til Audio::setPlace, så musikken følger med. Listene er de samme som CHOIR i tools/sound/music.py. */
struct Choir
{
	/** Gold, Red og Green er sangerne. Master er han selv mens noen av dem lever, og Alone er når han er alene igjen. */
	enum Voice { Gold, Red, Green, Master, Alone, Voices };
	/** Ett slag i sekunder, og slag i en runde. */
	static constexpr double Beat = .6; static constexpr int Round = 48;
	/** Slagene i en runde der stemmen slår ut. */
	static const std::vector<double>& hits(int voice);
	/** Sekunder fra tiden t til stemmen slår ut neste gang, 0 når den slår ut akkurat nå. */
	static double next(int voice, double t);
};
class Audio
{
public:
	static constexpr int Rate = 32000;
	enum Track { Silence = -1, Hearth = 0, Floors = 1, Boss = 2, Stair = 3, Cells = 4, Drowned = 5, Chapel = 6 };
	/** Leser sound.bin (tools/sound/build.py). */
	bool load(const u8* data, size_t size);
	/** Resten er trygt å kalle fra spilltråden mens lydtråden leser. */
	void play(Sfx s, Spot at = {});
	/** Bytter musikk med en myk overgang. Å be om den som alt spiller, gjør ingenting. */
	void setMusic(int track) { std::lock_guard<std::mutex> g(lock); if (track != want) place = -1; want = track; }
	/** 0 er rolig, 1 er full kamp. Legger slag og celloer oppå Floors og Cells. */
	void setTension(double v) { std::lock_guard<std::mutex> g(lock); tension = clampd(v, 0, 1); }
	/** Hvor høyt i The Endless Stair vi er, fra 0 til 1. Legger lag på lag oppå Stair. */
	void setClimb(double v) { std::lock_guard<std::mutex> g(lock); climb = clampd(v, 0, 1); }
	/** Killing Spree: 0 er ingen rekke, 1 er full fart. Legger trommer oppå Floors, Cells og Stair. */
	void setSpree(double v) { std::lock_guard<std::mutex> g(lock); spree = clampd(v, 0, 1); }
	/** Hvor høyt vannet står hos The Drowned Queen, fra 0 til 1. Legger et tyngre lag oppå Drowned. */
	void setWater(double v) { std::lock_guard<std::mutex> g(lock); water = clampd(v, 0, 1); }
	/** Hvem som synger oppå Chapel: én bit per Choir::Voice, 1 << Choir::Gold og så videre. */
	void setVoices(unsigned mask) { std::lock_guard<std::mutex> g(lock); singing = mask; }
	/** Hvor langt ut i låten spillet er, i sekunder. Kalles hvert steg i kampen mot The Choirmaster. Kommer musikken i utakt, hopper den på plass med en kort demping. */
	void setPlace(double seconds) { std::lock_guard<std::mutex> g(lock); place = seconds; }
	/** Lyden av lyset i en åpen dør. Kalles hvert steg med stedet til den nærmeste åpne døren, eller {0, 0} når ingen er åpen. */
	void setDoor(Spot at) { std::lock_guard<std::mutex> g(lock); doorAt = at; }
	/** Alt, musikk, effekter og bakgrunn, alle fra 0 til 1. */
	void setVolume(double all, double tunes, double effects, double ambience) { std::lock_guard<std::mutex> g(lock); all *= all; musicGain = all * tunes * tunes; fxGain = all * effects * effects; ambGain = all * ambience * ambience; }
	void render(float* out, int frames, int channels, int rate);
	size_t variants(const std::string& name) const { const auto i = bank.find(name); return i == bank.end() ? 0 : i->second.size(); }

private:
	struct Voice { const Clip* c; double at, pitch, l, r, send, soft, lowL = 0, lowR = 0; };
	/** En ring som toner inn og ut. */
	struct Loop { const Clip* c = nullptr; double at = 0, gain = 0; };
	const Clip* pick(const std::string& name);
	void distant(double dt);
	std::mutex lock; std::map<std::string, std::vector<Clip>> bank; std::array<const std::vector<Clip>*, SfxCount> clips{}; std::map<std::string, size_t> lastOf; std::array<size_t, SfxCount> last{};
	/** Hvor mye hver lyd er brukt i det siste, og hvor lenge siden den startet. */
	std::array<double, SfxCount> heat{}, since{};
	std::vector<Voice> voices, phrases, fars; std::array<Loop, 18> music; std::array<Loop, 2> amb; Loop door; Spot doorAt{0, 0}; double doorL = 0, doorR = 0; Hall hall; int hallRate = 0;
	double musicGain = 1, fxGain = 1, ambGain = 1, musicNow = 0, fxNow = 0, ambNow = 0, tension = 0, climb = 0, spree = 0, water = 0, /** -1 når ingen styrer hvor i låten vi er. */ place = -1, dip = 1, dense = 0, held = 0, nextPhrase = 5, nextFar = 6, nextDrip = 2; int want = Silence; unsigned singing = 0;
	std::vector<std::array<float, 2>> ahead; size_t aheadAt = 0; double holdCut = 0; int holdFor = 0; Rng rng{77};
};

// ---------------------------------------------------------------- Echoes (Echoes.cpp)
/** Kreftene man velger mellom etter en etasje. Tre og tre hører til samme familie, i denne rekkefølgen. */
enum class Echo { Ember, Pyre, Wildfire, Splinter, Marrow, Choir, Hungry, Step, Toll };
constexpr int EchoCount = 9, FamilyCount = 3;
enum class Family { Flame, Bone, Soul };
struct EchoDef { const char *id, *icon, *name, *first, *again; };
/** Det som våkner når man har alle tre i familien. */
struct FamilyDef { const char *id, *name, *icon, *hel, *text; u32 color, mid, deep; };
const EchoDef& echoDef(Echo e);
const FamilyDef& familyDef(Family k);
inline Family familyOf(Echo e) { return static_cast<Family>(static_cast<int>(e) / 3); }

// ---------------------------------------------------------------- spillet (Game.cpp og Ui.cpp)
/** Styring for ett bilde. Akser og «Down» er holdt inne, resten er sant bare i bildet der knappen trykkes. */
struct Input
{
	double moveX = 0, moveY = 0; // skjermretning, y opp
	bool attack = false, attackByMouse = false, dash = false, pause = false;
	bool up = false, down = false, left = false, right = false, accept = false, back = false, click = false;
	bool mouseMoved = false, usesPad = false; double mouseX = 0, mouseY = 0; // 0..1
	/** Fanene i vinduet, i rekkefølgen i Ui.h. */ std::array<bool, 5> open{}; bool tabLeft = false, tabRight = false, zoom = false, use = false; std::array<bool, SlotCount> cast{}; /** Tasten 1, 2 eller 3. */ std::array<bool, 3> digit{}; /** Falsk før musen har vært over vinduet. */ bool hasMouse = false; /** Tegn som er skrevet, og om det siste skal slettes. Brukes bare når noe får navn. */ std::string typed; bool erase = false;
};
/** Character til og med Settings er faner i det samme vinduet. Forge har sine egne faner i den samme rammen. */
enum class Mode { Menu, News, Character, Skills, Journal, Map, Records, Settings, Forge, Builds, Ask, Echoes, Play, Pause, End };

/** Taket for sjeler og alle tellere. En skadet lagring kan ha hvilket som helst tall, og ingen sum skal gå rundt og bli negativ. */
constexpr int MostCounted = 1000000000;
inline int bounded(long long n) { return static_cast<int>(std::max(0ll, std::min(static_cast<long long>(MostCounted), n))); }
struct Stats { int runs = 0, wins = 0, best = 0; double time = 0; std::map<std::string, int> kills, deaths, byClass; /** Alt annet som telles, på tvers av alle runder. */ std::map<std::string, int> count; std::vector<std::string> log; };
struct Save { bool hasGhost = false; int ghostDepth = 0, ghostDoor = 1; Cls ghostCls = Cls::Warrior; Cls cls = Cls::Warrior; double volume = .8, music = .7, effects = 1, ambience = .8, shake = 1; /** Valg i Settings. */ bool flash = true, fadeBar = true, numbers = false, large = false, /** Telleren til Killing Spree. */ spree = true; /** Sjeler fra runden som pågår. De skrives med, så et avbrudd ikke koster noe. */ int pending = 0; int souls = 0; /** Fra salg, kister og sjefer. Brukes i The Forge. */ int gold = 0, iron = 0; /** Dørene som er klart. */ std::vector<std::string> cleared; bool done(const std::string& id) const { return std::find(cleared.begin(), cleared.end(), id) != cleared.end(); } Stats stats;
	/** Formatet filen kom med, 0 fra før det fantes. Linjer denne utgaven ikke kjenner, tas vare på og skrives tilbake, så en nyere utgave ikke mister noe. */
	int version = SaveVersion; std::vector<std::string> foreign;
	/** Ett tre per helt, felles sjeler. */
	std::array<Talents, 3> trees;
	/** To oppsett per helt. trees og gear.worn er alltid det som er i bruk, og other er talentene i det andre. active er plassen på skjermen, 0 eller 1. */
	struct Builds { static constexpr size_t Longest = 16; bool made = false; int active = 0; std::array<std::string, 2> name; Talents other; std::string title(int i) const { return !name[static_cast<size_t>(i)].empty() ? name[static_cast<size_t>(i)] : i ? "Second Build" : "First Build"; } void rename(int i, const std::string& s); };
	std::array<Builds, 3> builds; Builds& build(Cls c) { return builds[static_cast<size_t>(c)]; } const Builds& build(Cls c) const { return builds[static_cast<size_t>(c)]; }
	/** Sjelene man har igjen etter å ha byttet oppsett. Under 0 når de er brukt på noe annet i mellomtiden. */ long long leftAfter(Cls c) const { return static_cast<long long>(souls) + tree(c).spent() - build(c).other.spent(); }
	/** Lager det andre oppsettet, som en kopi eller tomt. */ bool makeBuild(Cls c, bool copy); bool changeBuild(Cls c);
	Gear gear;
	Talents& tree(Cls c) { return trees[static_cast<size_t>(c)]; }
	const Talents& tree(Cls c) const { return trees[static_cast<size_t>(c)]; }
	bool learn(Cls c, int i);
	void forget(Cls c);
	/** Forteller gear hva talentene gir. Kalles når et tre er endret. */ void counted();
	std::string write() const; void read(const std::string& s); };

/** Styringen til en helt spilleren ikke styrer selv: retning, slag og sikte. dash gjelder ett trykk. */
struct Control { double x = 0, z = 0, dir = 0; bool attack = false, dash = false, aims = false; int cast = -1; };
struct Player
{
	/** Plassen i trinnet før, for myk bevegelse mellom trinnene. */ double ox = 0, oy = 0, oz = 0;
	/** Tiden igjen helten går saktere, etter slag fra venner av en navngitt. */ double mired = 0, numb = 0;
	Control ctl; /** Falt i denne etasjen. */ bool down = false; /** En fange som er satt fri. Den styrer seg selv og blir med ut etasjen. */ bool guest = false;
	Cls cls = Cls::Warrior; double push = 0; double x = 0, y = 0, z = 0, cd = 0, dcd = 0, inv = 0, dash = 0, dir = Tau / 8, last = -9, hit = 0, mv = 0, lx = 0, lz = 0, fx = 0, fz = 0, tx = 0, tz = 0;
	int hp = 6, max = 6, combo = 0, side = 1, soul = 0, safe = 0; bool wet = false;
	/** Slaget: hit går fra 1 til 0 over dur sekunder. land er sant til det treffer. want og wantDash husker trykk som kom litt for tidlig. */
	double face = Tau / 8, dur = .32, vx = 0, vz = 0, stride = 0, want = 0, wantDash = 0; bool land = false, heavy = false, blink = false;
	/** Hvor langt våpenet er trukket, fra 0 (hylstret) til 1. chain er sant når angrepet følger rett etter det forrige, og keep når det kommer et til. */
	double drawn = 1; bool chain = false, keep = false;
	/** Hvor lenge stillingen til Winter Grave eller Rain of Arrows har vart. Under 0 når den ikke vises. */ double pose = -1;
	/** Evnene: ventetid for hver, beinskjoldet, og pilregnet med stedet det faller. */
	std::array<double, AbilityCount> cool{}; double shieldT = 0, rainT = 0, rainX = 0, rainZ = 0; int shield = 0;
	/** second er ventetiden på det andre av to dash, dance tiden etter et dash, og resten teller treff mot neste hjerte. */
	double second = 0, dance = 0; int crits = 0, strikes = 0;
};
/** Kreftene til The Named Dead (Named.cpp). text er det den gjør selv, friends det vennene får. */
enum class Might { Flame, Wall, Mirror, Hook, Winter, Horn };
struct MightDef { const char* first; const char* second; const char* text; const char* friends; u32 color; };
struct NamedDef { const char* id; const char* name; Foe base; Might first, second; };
constexpr int NamedCount = 15;
const MightDef& mightDef(Might q); const NamedDef& namedDef(int i); std::string namedName(int i);
/** Det et slag fra en av vennene setter igjen i helten. */
enum { Mired = 1, Numb = 2 };
/** Ild og is på gulvet, kroken, og de som er på vei opp. t er tiden siden den kom, hero den som henger i kroken. */
struct Blaze { double x, z, t; int who; };
struct Rime { double x, z, t; };
struct Chain { double x, z, dir, len, t; int who, hero; bool gone; };
struct Riser { Foe type; double x, z; };
struct Roster { bool any = false; std::vector<Blaze> trail; std::vector<Rime> rime; std::vector<Chain> chains; std::vector<Riser> risers; };
/** The Grave Robber (Robber.cpp): portalen, veien dit og tidene. Under 0 er det ikke begynt. */
struct Heist { int cell = -1; std::vector<int> way; double run = -1, open = -1, leap = -1, gone = -1, jingle = 0, think = 0, still = 0, wasX = 0, wasZ = 0; };
enum class Trick { None, Shield, Burst, Pack };
enum class St { Idle, Chase, Wind, Leap, Rest, Pile, Rise, Dead };
struct Actor
{
	Foe type; const FoeDef* D; int cls; Move ai, move; const Sheet* sheet; double push = 0; /** Plassen til helten den går etter, og tiden til den vurderer på nytt. */ int prey = 0; double mind = 0; double x, y, z; int hp, max; St st; double t, kx = 0, kz = 0, dir, ph, reach, shot, flash = 0, sz, atk = 0, wl = 1, pileT = 0, stun = 0, jolt = 0, joltX = 0, burn = 0, cold = 0, chill = .6, stride = 0, voice = 0; /** Hvor mange ganger til ilden biter. */ int embers = 0; /** Har brent siden helten sist traff den. Da kan ikke ilden hoppe hit igjen, ellers ville to fiender tent hverandre for alltid. */ bool charred = false; /** Trikset den har lært i The Endless Stair, og hvor mange slag beinskjoldet tåler. */ Trick trick = Trick::None; int ward = 0; int safe, blocks = 0, fire = 1, burnBy = 0; bool walking = false, clear = true, elite = false, met = false; /** Hvor lenge en falsk fange fortsatt forvandler seg. */ double show = 0;
	/** En av flokken i The Horde. */ bool horde = false; /** Stemmen til en sanger i koret (Choir::Voice), ellers -1. */ int part = -1; /** Sjefen er under vannet og kan ikke treffes. */ bool under = false;
	/** Plassen i namedDef, ellers -1. due er ventetiden på kroken, isen og ropet, half at halve livet er brukt, wake der sporet sist ble tent. */ int named = -1, calls = 0; std::array<double, 3> due{}; bool twin = false, half = false; double wakeX = 0, wakeZ = 0;
	/** Reist av en navngitt, så den slipper ingenting. warded: har fått skjoldet sitt. */ bool shade = false, warded = false;
	bool alive() const { return st != St::Dead; }
	bool inReach() const { return alive() && !under; }
};
struct Shot { double x, y, z, dir, vx, vz, life, splash, knock; int dmg, pierce, kind; bool mine; std::string why; std::vector<int> struck; bool gone = false, bounced = false; /** Helten som skjøt. */ int by = 0; /** Sendt av en Echo og ikke av helten selv. */ bool echo = false; /** Mired og Numb. */ int venom = 0; }; // kind 0 bein, 1 kule, 2 pil, 6 note
struct Soul { double x, z, t; bool key, gone; /** Fra noe som ble knust. Teller ikke mot målet. */ bool loose = false; };
/** Gear på gulvet. Den spretter fra (fx, fz) til (x, z) mens t er under Fly. */
struct Drop { static constexpr double Fly = .45; double x, z, fx, fz; Item it; double t = 0; };
struct Candle { double x, z, h, v; bool on; };
/** speed er i ruter per sekund. part er stemmen i koret den kommer fra, eller -1. */
struct Ring { double x, z, r; bool gone; double speed = 4.8; int part = -1; };
struct Bit { double x, y, z, vx, vy, vz, l; u32 c; double s; bool fly; };
/** En evne i bruk, sett fra tegningen: der helten sto, målet, retningen og hvor lenge siden den startet. */
struct Spell { Ability a; int by; double x, z, dir, tx, tz, t; };
/** Noe en fange sier. bad er sant når det er en trussel. */
struct Speech { std::string text; double x, y, z, t; bool bad; };
/** t er tiden siden spaken ble dratt, og freed er sant når den i cellen er sluppet ut. */
/** En fiende som slippes ut, står stille så lenge, i sekunder. Den falske fangen viser seg i den første delen av tiden. */
constexpr double FoeWait = 1.3, ShowTime = .8;
/** The Horde. wave er 0 før man går inn, coming er hvor mange som skal reise seg ennå (-1 er ikke talt opp), still er tiden siden noen døde, og gate tiden siden portene rørte seg. */
struct Horde { static constexpr int Waves = 3, Done = 4; int wave = 0, coming = -1, slain = 0; double wait = 0, time = 0, still = 0, gate = 9; bool shut = false; };
/** Killing Spree. left er tiden igjen til neste drap, burn tiden til ilden svir, og pop, rise og gone er til telleren på skjermen. */
struct Streak { int kills = 0, last = 0; double left = 0, burn = 0, pop = 0, rise = 0, gone = 0; };
/** Et vindu av lys på gulvet: lit er når det tennes og at når det slår ut, i sekunder i sangen. part er stemmen det kommer fra. */
struct Rose { double x, z, lit, at; int part; };
/** Kampen mot The Drowned Queen (Court.cpp). level er trinnet vannet står på, base er høyden på vei dit, called er hvor mange ganger hun har løftet det, og held er hvor mye lenger hun sitter fast. */
constexpr double CourtFloor = -.62;
struct Ice { double x, z, r, t; };
struct Ripple { double x, z, t; bool done; };
/** En bølge på vannet. Den går ikke over steiner og is. */ struct Surge { double x, z, r; };
struct Court
{
	enum Act { Walk, Call, Anchor, Stuck, Sink, Swim, Warn, Up } act = Walk;
	bool on = false; /** blows er slagene siden hun sist dukket, again at hun slår en gang til før ankeret sitter fast. */ bool again = false; int level = 1, called = 0, blows = 0; double t = 0, wait = 0, calling = 12, /** Så lenge til hun kan dukke igjen. */ breath = 0, since = 0, base = -.54, held = 0; std::vector<Ice> ice; std::vector<Ripple> rings; std::vector<Surge> waves;
};
/** Kampen mot The Choirmaster. time er tiden i sangen, done er hvor langt slagene er regnet ut, og alone er når han begynner å synge selv (under 0 mens noen av sangerne lever). */
struct Song { bool on = false; double time = 0, done = -1e-6, alone = -1; std::vector<Rose> roses; };
struct Latch { bool pulled = false, open = false, freed = false; double t = 0; };
/** Det Echoes legger igjen på gulvet: en eksplosjon eller klokke som brer seg, og bakke som brenner. */
struct Blast { double x, z, r, wait; int dmg; double t = 0; };
struct Peal { double x, z, r, t = 0; };
struct Scorch { double x, z, t; };
/** Beinhånd som slår, kopien etter et dash, og en død som kjemper for deg. */
struct Claw { double x, z, dir, t = 0; };
struct Double { Cls cls; int by; double x, z, dir, left, next = .15, hit = 0; };
struct Thrall { double x, z, dir, left, ph = 0, cd = 0, hit = 0; bool walking = false; };
struct Effect { bool boom; double x, y, z, dir; int side; bool heavy; double t; };
enum class Curse { Swift, Heart, Dark };
constexpr int CurseCount = 3;
struct CurseDef { const char* id; const char* icon; const char* name; const char* text; };
const CurseDef& curseDef(Curse c);
/** Det man får mellom to etasjer: én av tre Echoes, alle tre etter en sjef, eller en forbannelse med to Echoes. */
enum class Gift { One, Three, Bargain };
/** En fiende som eksploderer litt etter at den falt. */
struct Fuse { double x, z, t; };
struct Run { Cls cls = Cls::Warrior; bool paid = false; bool lab = false; /** Rørt av utviklerpanelet. */ bool dev = false; int door = -1; bool moved = false, struck = false, dashed = false; u32 seed = 1; bool saved = false; int loop = 0, i = 0, dealt = 0, blood = 0, souls = 0; double time = 0; std::map<std::string, int> kills; std::vector<FloorSpec> plan;
	/** Runden gir en Echo etter hver etasje. */ bool echoes = false; /** Hvor mange ganger hver er valgt. Resten teller mot neste gang de virker. */ std::array<int, EchoCount> echo{}; int marrow = 0, grown = 0, tolls = 0, raised = 0;
	/** Det heltene hadde på da runden startet, og hvor mye gear som ble funnet. */ Gear::Worn wore{}; int found = 0; /** Kister åpnet på The Dangerous Way. */ int vowed = 0;
	/** The Endless Stair: rekorden da runden startet, det hardeste treffet, og forbannelsene man har tatt. */ bool endless = false; int best = 0, top = 0; std::array<int, CurseCount> curse{};
	int level(Echo e) const { return echo[static_cast<size_t>(e)]; }
	int cursed(Curse c) const { return curse[static_cast<size_t>(c)]; }
	bool hel(Family k) const { const size_t n = static_cast<size_t>(k) * 3; return echo[n] && echo[n + 1] && echo[n + 2]; } };

struct Button { int id, x, y, w, h; std::string label; int scale; double value = -1; };

class Game
{
public:
	Assets assets; Renderer R; Canvas U; Audio audio; Save save; Mode mode = Mode::Menu; Floor F;
	/** Heltene i runden. Den første er alltid den spilleren styrer, og kamera og menyer følger den. */
	std::array<Player, 5> party; int heroes = 1; Player& p = party[0];
	Run run; std::deque<Actor> foes;
	bool quit = false, saveDirty = false; /** Settes av laget rundt: om spillet dekker skjermen. flipFull ber om et bytte. */ bool full = false, flipFull = false; bool useBot = false; double botX = 0, botZ = 0; /** Veien til hver helt, som avstand fra hver rute. */ std::array<std::vector<int>, 5> paths;
	/** Dørene og portene i F.bars. */ std::vector<Latch> latches; /** Robotspilleren drar bare i spakene til portene, med mindre denne er sann. */ bool botOpens = false;
	Horde horde; Streak spree; Song song; Court court; Roster roster; Heist heist;
	/** Et skudd kan sende nye mens listen gås gjennom, så plassene må stå fast. */ std::deque<Shot> shots; std::vector<Ring> rings; std::vector<Candle> candles; std::vector<Pot> pots; std::vector<Soul> souls; std::vector<Drop> drops; int got = 0; std::string cause; bool won = false, open = false; double over = 0;

	bool init(const u8* data, size_t size, u32 seed);
	/** Gear på figuren (gear.bin). Uten den ser heltene ut som før. */ bool loadLook(const u8* data, size_t size);
	void resize(int screenW, int screenH);
	/** Skjermpiksler per piksel i spillbildet og i grensesnittet. */
	int scale() const { return pixelScale; }
	int uiScale() const { return textScale; }
	void tick(double dt, const Input& in);
	void step(double dt);
	void draw(double dt);

	void startRun(int door);
	/** En ny runde bak en dør, før den begynner. */
	Run runFor(int door, u32 seed) const;
	void enterHub();
	/** Utviklerpanelet gjør helten udødelig. */
	bool cheat = false;
	/** Når kampen mot sjefen begynte, og hvor lenge den varte når den er over. */
	double fight = 0;
	bool unlocked(int door) const { const char* n = doorDefs()[static_cast<size_t>(door)].needs; return !n || save.done(n); }
	void begin(const Run& r);
	void showMenu();
	void attack() { attack(p); }
	void dash() { dash(p); }
	Player& join(Cls c);
	int who(const Player& h) const { return static_cast<int>(&h - party.data()); }
	bool target(double& x, double& z);
	bool goal(double& x, double& z);
	void loadFloor(const FloorSpec& spec, bool realRun);
	int spawn(Foe type, double x, double z, bool rise = false);
	/** Reiser en av de navngitte (Named.cpp). Svarer med plassen i foes. */ int rouse(int which, double x, double z);
	Cell* cellAt(double x, double z) { return F.cell(at(rnd(x), rnd(z))); }
	bool wallAt(double x, double z);
	void pause(bool on);

private:
	Rng rng{1}; Input in_; int pixelScale = 1, textScale = 1; std::vector<Bit> bits; std::vector<Effect> fx; /** Evnene som tegnes nå (AbilityFx.h). */ std::vector<Spell> spells; std::vector<std::array<double, 3>> motes;
	double t = 0, stop = 0, shake = 0, lookX = 0, lookY = 0, lookZ = 0, ft = 0, win = 0, water = -9, fieldT = 0, red = 0, cardT = 0, laterT = 0, uiT = 0; int tideN = 0; bool mouseUsed = false, padUsed = false; double mouseX = .5, mouseY = .5;
	std::string cardA, cardB, cardC, laterA, laterB; std::vector<Button> buttons; int focus = 0; std::vector<char> seen; bool hasMouse = false; double endT = 0; std::string opened;
	std::vector<double> swing, chains; std::vector<int> way; double wayT = 0, leaveT = 0, fade = 0, unlockT = 0; int leaving = -1, lastRoom = 0, drag = 0; double viewW = 1, viewH = 1, pointerX = 0, pointerY = 0;

	/** Et fast trinn i kampen, i sekunder. */
	static constexpr double Beat = 1 / 120.;
	double slack = 0; Input pressed; Rng sparks{5};
	/** Tilfeldigheter som avgjør kampen. */
	double rand() { return rng.next(); }
	/** Tilfeldigheter som bare vises: gnister, støv og risting. */
	double spark() { return sparks.next(); }
	void passOn();
	/** I The Hearth er våpenet hylstret, unntatt i øvingsrommet. */
	bool peaceful() const { return F.spec.hub && !training; }
	bool training = false;
	/** Knappen for å bruke noe, på det spilleren holder i. */
	std::string useKey() const { return padUsed ? "Y" : "E"; }
	/** Noe som kan brukes i The Hearth. i er døren eller helten, og lock er grunnen til at den er stengt. */
	struct Thing { enum Kind { Door, Hero, Altar, Stone, Lever, Vault, Forge, Runes } kind; int i; const Sheet* s; int fi; double x, y, z; int cell; double reach; std::string name, verb, lock; };
	static constexpr int AskW = 372, AskH = 150, PauseW = 260, PauseH = 196;
	/** Plassen i things() til det helten står ved og det musen peker på, og døren det spørres om. */
	int close = -1, hover = -1, asking = 0; /** Musen er over en fiende. */ bool aimed = false; /** Når helten sist var i hvert rom. */ std::array<double, 5> roomT{};
	/** Der skiltet og helten står i grensesnittet: x, y, bredde og høyde. */ std::array<int, 4> signBox{}, heroBox{};
	std::vector<Thing> things() const;
	void outlines();
	/** Finner det helten står ved. */
	void reachFor(const std::vector<Thing>& l);
	void hearth(); /** To utganger (Ways.cpp). */ void takeRoad(Road r); int nearWay() const; void waySign(); /** Kartet øverst til høyre med teksten under: venstre kant, topp, høyre kant og bunn. */ std::array<int, 4> mapBox();
	void sign(const Thing& a, bool near_);
	void ask();
	int keycap(int x, int y, const std::string& s, bool show = true);
	bool stand(double x, double z, double r = .26);
	bool has(Rule r) const { return F.spec.has(r); }
	double groundH(double x, double z) { const Cell* c = cellAt(x, z); return !c ? 0 : court.ice.empty() || !iced(x, z) ? c->h : std::max(c->h, water); }
	bool lit(const Actor& f) const;
	Actor* boss();
	void field();
	void burst(double x, double y, double z, u32 c, int n = 10, double sp = 3.5);
	void kick(double s, double h) { shake = std::max(shake, s * save.shake); stop = std::max(stop, quiet ? 0 : h); }
	std::vector<Player*> standing();
	Player& nearest(double x, double z);
	Player& prey(Actor& f, double dt);
	void place(Player& h);
	void attack(Player& h);
	void dash(Player& h);
	void hitFoe(Actor& f, Player& h, int dmg, double dx, double dz, double knock);
	void kill(Actor& f, Player* h = nullptr);
	void dropped(Actor& f);
	bool hurt(Player& h, int n, const std::string& why);
	double aim(const Player& h);
	void release(Player& h);
	/** Øvingsrommet, The Hearth og runder utviklerpanelet har rørt, telles ikke. */
	bool counts() const { return !run.lab && !run.dev && !cheat; }
	void tally(const std::string& what, int n = 1) { if (counts()) save.stats.count[what] += n; }
	/** Tallene til oppslagsverket heter «hva.slag.id», med de faste id-ene fra Data.cpp. */
	void tallyFirst(const std::string& what);
	void tallyTop(const std::string& what, int n);
	void meet(Actor& f);
	void wound(Actor& f, int n);
	/** Det runden etterlater seg, enten den vinnes, tapes eller forlates. */
	void keep();
	/** Hvordan noe på etasjen høres fra der helten står. Høyre på skjermen er +x og -z. */
	Spot openDoor() const;
	Spot near(double x, double z) const { return {clampd(1.15 - hyp(x - p.x, z - p.z) / 11, 0, 1), clampd((x - p.x - z + p.z) / 14, -.75, .75)}; }
	void score();
	void shoot(double x, double z, double dir, double sp, Shot s);
	void moveDir(const Player& h, double& x, double& z) const;
	void player(Player& h, double dt);
	void foe(Actor& f, double dt);
	void strike(Actor& f, Player& h, double d, double face);
	void bossPick(Actor& f, const Player& h);
	void world(double dt);
	void hub(); std::pair<std::string, std::string> roomLabel() const;
	// The Endless Cells (Cells.cpp)
	std::vector<Speech> speech;
	/** Alarmen i vaktrommet har gått. */
	bool alarmed = false;
	void cells(double dt);
	void pull(int bars);
	void release(int cage);
	void ally(Player& h);
	void drawBars();
	void drawInmates();
	void murmurs();
	// Gear på gulvet (Loot.cpp)
	/** Egne tilfeldigheter, så kampen er lik enten det faller gear eller ikke. */
	Rng luck{7}; /** Plassen i drops til det helten står ved. */ int atDrop = -1;
	/** Det helten nettopp fikk. */ struct Gain { Item it; double t = 0; }; std::vector<Gain> gains; /** Gull og jern fra kister og sjefer. */ struct Purse { int gold = 0, iron = 0; double t = 9; } purse; void earn(int gold, int iron); void purseSign(int y);
	int tier() const { return run.endless ? 1 + run.i / 5 : std::max(0, run.door) + run.loop; }
	/** The Endless Stair er lang, og alt man finner der beholdes. Derfor blir det færre funn jo flere man har. En kiste fra The Dangerous Way teller som tre. */ double scarce() const { const double k = 2. / (2 + run.found + 2 * run.vowed); return run.endless ? k * k * .5 : 1; }
	void drop(double x, double z, Rarity least = Rarity::Common); void take(Item it); void loot(double dt); void drawDropFloor(); void drawDrops(); void dropSigns();
	// Killing Spree (Spree.cpp)
	int spreeTier() const; int spreeSpeed(const Player& h) const; int spreeSouls() const; int spreeDmg() const; void streak(); void spreeing(double dt); void drawSpree(); void spreeSign();
	// The Grave Robber (Robber.cpp)
	void burgle(); bool portalFor(const Actor& f, const Player& h); void sneak(Actor& f, Player& h, double dt); void spill(Actor& f); void burstSack(Actor& f); int robberFrame(const Actor& f) const; void drawPortal();
	// The Named Dead (Named.cpp)
	std::string called(const Actor& f) const; bool owns(const Actor& f, Might q) const; bool gifted(const Actor& f, Might q) const; int venom(const Actor& f) const; void sting(Player& h, int what); double dragged(const Player& h) const; bool slippery(double x, double z) const;
	void christen(); bool invoke(Actor& f, double d, double face); void unleash(Actor& f); void haul(Chain& q, double dt); void named(double dt); void ablaze(double x, double z, int by); bool laid(Actor& f); int bearer(const Actor& f, Might q) const;
	int namedFrame(const Actor& f) const; void drawNamedFloor(); void drawNamed(); void drawLink(double x0, double y0, double z0, double x1, double y1, double z1); void namedSign();
	// The Drowned Queen (Court.cpp)
	void tide(double dt); void queen(Actor& f, Player& h, double dt); void call(int n); void freeze(double x, double z, double r, double time); void splash(double x, double z, int n);
	bool iced(double x, double z) const; double wading(const Player& h) const; int queenFrame(const Actor& f) const; void drawCourt();
	// The Choirmaster (Choirmaster.cpp)
	void sing(double dt); void chorus(Actor& f, Player& h, double dt); void light(int part, double at, const Actor& from, int n); void notes(Actor& f, int n); void wave(Actor& f); void blow(Actor& f); void raise(Actor& f, Move how);
	Actor* singer(int part); bool solo() const; void hushed(const Actor& f); int songFrame(const Actor& f) const; void drawSong();
	// The Horde (Horde.cpp)
	void hordes(double dt); void bolt(bool shut); void thinned(const Actor& f); bool queued(const Actor& f) const; void drawHorde(); void drawGlow(); void hordeSign();
	/** Sjefens entré (Entrance.cpp). arriveT er tiden i entréen: under 0 venter den, og ved slutten er den over. */
	double arriveT = 2, arriveFrom = 0, arriveWait = 0, slowT = 0;
	bool arriving() const { return arriveT >= 0 && arriveT < 2; }
	void expectBoss(); bool arrive(double dt); void greet(Actor& b); void skipArrival(); double pace(double dt); void slowDown();
	int arrivalFrame(const Actor& f) const; double arrivalBack(const Actor& f) const; void drawShock(); void drawArrival();
	std::string whisper(const Cage& c) const;
	Cls guise(const Cage& c) const;
	const Sheet& figure(const Player& h) const;
	/** Arket til en helt med det hen har på. Det lages på nytt bare når noe er byttet. */ const Sheet& dressed(Cls c) const;
	struct Outfit { std::vector<std::string> worn; bool plain = true, fresh = false, tall = false; Sheet s, big, huge; }; mutable std::array<Outfit, HeroCount> outfits; std::vector<u8> lookData; std::shared_ptr<class GearLook> look_;
	/** Noen står helt oppå helten. Da starter skudd i helten selv, ellers ville de begynt bak fienden. */
	bool hugged(const Player& h) const { return std::any_of(foes.begin(), foes.end(), [&](const Actor& f) { return f.alive() && hyp(f.x - h.x, f.z - h.z) < .45; }); }
	/** Et stengt gitter eller en port står mellom de to stedene. */
	bool barred(double x0, double z0, double x1, double z1) const;
	/** Ruten er i en celle som er stengt. */
	bool caged(double x, double z) { const Cell* c = cellAt(x, z); return c && c->cage >= 0 && !latches[static_cast<size_t>(F.cages[static_cast<size_t>(c->cage)].bars)].open; }
	void doorways(double dt);
	/** Går inn i en dør. Rommet blir mørkt, og så skifter etasjen. */
	void leave(int door);
	bool atDoor(const Doorway& d) const;
	void blast(Player& h, double r, int dmg);
	void heal(Player& h, int n);
	/** Hvor mange treff det går mellom hvert hjerte Lifesteal gir. */ int lifeEvery(const Player& h) const;
	/** Evnen på en av tastene. Sann hvis den ble brukt. */
	bool cast(Player& h, int slot);
	void rain(Player& h, double dt);
	// Echoes (Echoes.cpp)
	std::vector<Blast> blasts; std::vector<Peal> peals; std::vector<Scorch> scorched; std::vector<Claw> claws; std::vector<Double> doubles; std::vector<Thrall> thralls, risen;
	/** Over 0 mens en Echo gjør skade. Da stopper ikke bildet, og treffet teller ikke mot nye. */ int quiet = 0; double jumpT = 0, chooseT = 0;
	/** De tre man velger mellom nå. */ std::array<Echo, 3> offers{};
	int level(Echo e) const { return run.level(e); }
	void ignite(Actor& f, Player& h);
	void echoHit(Actor& f, Player& h);
	void echoKill(Actor& f, Player& h);
	void echoStrike(Player& h);
	void echoDash(Player& h);
	void echoSoul(Player& h, double x, double z);
	void echoes(double dt);
	/** Skade fra en Echo. */
	void echoDamage(Actor& f, Player& h, int dmg, double x, double z, double knock);
	void drawEchoFloor();
	void drawEchoes();
	void clearEchoes() { blasts.clear(); peals.clear(); scorched.clear(); claws.clear(); doubles.clear(); thralls.clear(); risen.clear(); fuses.clear(); quiet = 0; jumpT = 0; }
	/** Om en Echo gjør noe med det helten har fra før. */
	bool useful(Echo e) const;
	void offer(Gift g = Gift::One);
	// The Endless Stair (Stair.cpp)
	Gift gift = Gift::One; Curse curse_ = Curse::Swift; std::vector<Fuse> fuses;
	/** Etter en etasje i tårnet uten topp. */ void reward();
	/** Når man har tatt imot gaven, eller gått fra handelen. */ void taken(bool struck);
	void suffer(Curse c);
	Curse nextCurse(u32 seed) const;
	/** Gir fienden et triks. Hvilke som finnes, avhenger av hvor høyt man er. */ void teach(Actor& f, Rng& r);
	void pack(const Actor& f);
	void burnFuses(double dt);
	void drawFuses();
	void drawWard(const Actor& f);
	int stairLife(Foe type) const;
	std::string ahead(int& bossIn) const;
	void giftScreen();
	void curseCard(int x, int y, int w, int h);
	void curseIcon(Curse c, int x, int y);
	void tower(int x, int y, int h);
	void stairEnd();
	/** Knappene på gaveskjermene. */ void giftButtons();
	void frameButton(const Button& b, bool hot);
	/** Rammen, bildet og navnet på et kort. Svarer med hvor teksten under kan stå. */
	int cardTop(const char* icon, const char* name, u32 c, u32 mid, u32 deep, int x, int y, int w, int h, bool on);
	void gain(Echo e);
	void climb();
	void choosing();
	void echoScreen();
	struct Cards { int w, h, gap, x, y; }; Cards cards() const;
	void echoCard(Echo e, int x, int y, int w, int h, bool on, int key);
	void echoIcon(Echo e, int x, int y);
	void echoRow(int cx, int y);
	int echoStrip(int x, int y);
	double coolOf(const Player& h, Ability a) const { return abilityDef(a).cool * (1 - std::min(60, stat(h, Stat::Cooldown)) / 100.); }
	/** Fiender innenfor r, og foran helten hvis half er mindre enn Pi. */
	std::vector<size_t> around(const Player& h, double r, double half = 9) const;
	void extras(Player& h, bool third);
	int stat(const Player& h, Stat s) const { return h.guest ? 0 : worth(h.cls, s); }
	/** Talenter og gear sammen, med tak der for mye ville gjort helten udødelig. */ int worth(Cls c, Stat s) const; // fangene har ingen talenter
	bool skill(const Player& h, Stat s) const { return stat(h, s) > 0; }
	bool chance(int percent) { return percent > 0 && rand() * 100 < percent; }
	double reach(const Player& h) const { return 1 + stat(h, Stat::Reach) / 100. + (h.guest ? 0 : std::min(.6, run.grown * .05)); }
	double dashCool(const Player& h) const { return DashCool * (1 - std::min(60, stat(h, Stat::DashCd)) / 100.); }
	void learn(int i);
	void volumes() { audio.setVolume(save.volume, save.music, save.effects, save.ambience); }
	void enter();
	void finish(bool boss); void beaten();
	void bank(); void record(bool w);
	void die();
	void endScreen(bool w);
	void setHero(Cls c);
	void say(const std::string& a, const std::string& b, const std::string& c = "") { cardA = a; cardB = b; cardC = c; cardT = b.empty() ? 1.5 : 3.6; }
	int foeFrame(const Actor& f) const;
	ActorStyle foeStyle(const Actor& f) const;
	int heroFrame(const Player& h) const;
	void smash(Pot& q, double dx, double dz, bool mine = true);
	/** Knuser alt innenfor r. half er halve buen rundt dir. */
	void smashAll(double x, double z, double r, double dir = 0, double half = 9);
	/** Skyver noen utenom det som står på gulvet. Svarer med det som var i veien. */
	Pot* aside(double& x, double& z, double r); /** patience er tiden før den tråkker ned en krukke. */ void pass(Actor& f, double tx, double tz, double v, double dt, double patience = .4);
	void lightUp();
	void drawEffect(Effect& e, double dt);
	void drawMotes(double dt);
	// grensesnitt
	void layout();
	/** Den synlige delen av grensesnittet. */
	int shownW() const { return fl(viewW * pixelScale / textScale); }
	int shownH() const { return fl(viewH * pixelScale / textScale); }
	int mouseAtX() const { return fl(mouseX * viewW * pixelScale / textScale); }
	int mouseAtY() const { return fl(mouseY * viewH * pixelScale / textScale); }
	void plate(int w, int h);
	// vinduet med faner (Window.cpp)
	/** Det som ligger under vinduet: menyen, spillet eller pausen. */ Mode behind = Mode::Menu;
	bool windowed() const { return mode >= Mode::Character && mode <= Mode::Builds; }
	/** Menybildet vises, ikke et spill som står på vent. */
	bool atMenu() const { return mode == Mode::Menu || mode == Mode::News || (windowed() && behind == Mode::Menu); }
	bool held() const { return mode == Mode::Pause || mode == Mode::Ask || mode == Mode::Echoes || (windowed() && behind != Mode::Menu); }
	void openWindow(Mode m);
	void shutWindow();
	bool tabFits(Mode m) const { return m != Mode::Map || behind != Mode::Menu; }
	/** Talenter kjøpes bare i The Hearth. */
	bool mayLearn() const { return F.spec.hub && behind != Mode::Menu; }
	/** small: teksten er stor i forhold til skjermen, så innholdet må være tettere. */
	struct Pane { int x = 0, y = 0, w = 0, h = 0, X = 0, Y = 0, W = 0, H = 0; bool small = false; } pane;
	bool tight() const { return shownW() < 846 || shownH() < 476; }
	/** Skriften på det store skiltet. Lange navn blir mindre, så de ikke går over kartet. */ int titleSize(const std::string& s) const;
	bool roomForLarge = false;
	/** Knappen som er valgt nå, talentet som er valgt og det musen er over, underfanen i hver fane, og fienden i Bestiary. */
	int pick = 0, node = 0, nodeOver = -1; /** Det som er valgt på hver side i journalen, og om siden til en fiende er åpen. */ std::array<int, 4> leaf{}; bool reading = false; std::array<int, TowerTabs> page{};
	double panX = 0, panY = 0, goalX = 0, goalY = 0, panT = 0; bool whole = false, grab = false; int grabX = 0, grabY = 0;
	/** En fiende er våken i nærheten. */ bool danger = false;
	struct Number { double x, y, z, t; int n; }; std::vector<Number> hits;
	void steer();
	void window();
	bool hit(int id, int x, int y, int w, int h, const std::string& label = "", double value = -1);
	int side(std::initializer_list<const char*> names);
	void bigButton(int id, int x, int y, int w, const std::string& label, bool on);
	void box(int x, int y, int w, int h, u32 edge, u32 fill);
	void pic(const std::string& name, int x, int y, int scale = 1, int tone = 0);
	void figure(const Sheet& s, int fi, int x, int feet, int scale, bool dark);
	int para(int x, int y, int w, const std::string& s, u32 c, int step);
	void right(int x, int y, const std::string& s, u32 c, int scale = 1);
	void middle(int x, int y, const std::string& s, u32 c, int scale = 1);
	// Helten, det hen har på og sekken (Wardrobe.cpp)
	/** Vinduet er åpnet ved disken i The Vault. Der kan man kle på alle heltene. */ bool vault = false; Cls looked = Cls::Warrior; /** Helten som vises i Character. */ Cls shown() const { return vault ? looked : save.cls; }
	void character(); /** Id-ene i sekken: det helten kan bruke først, og så det nyeste. */ std::vector<int> bag() const; void pickPiece(int id); void equip(); void gearPress(int id);
	void wornMark(int x, int y, Cls c); void arrow(int x, int y, bool up); void itemCell(int x, int y, int side, const Item* it, u32 edge, bool grey = true); void totals(int x, int y, int w, int step);
	/** Gjenstanden som er valgt, plassen den byttes inn på, og siden i sekken. */ int gearId = 0, bagPage = 0; GearSpot into = GearSpot::Weapon;
	// The Forge (Forge.cpp)
	/** Fanen, tingen som er valgt, egenskapen som skal byttes, siden i listen og det som er merket for salg. */ int forgeTab = 0, forgeId = 0, forgeLine = 0, forgePage = 0; /** Siden i listen over det som kan kjøpes tilbake, og hvor mange som får plass på den. */ int soldPage = 0, soldRows = 1; std::set<int> basket; /** Listen over det som kan kjøpes tilbake, vises. */ bool buying = false;
	void openForge(int tab); void forge(); void forgeHead(int x, int y, int w, int h); void forgePress(int id); void forgePick(int id); std::vector<int> pieces() const; void ingot(int x, int y, bool on = true);
	void selling(); void raising(); void turning(); void turnCards(); void shelf(int w); int titled(const Item& it, int x, int y, int w); /** Heltens liv etter at gear har endret seg. was er det gear og talenter ga før. */ void refit(int was);
	// Two Builds (Builds.cpp)
	/** Oppsettet som får navn, eller -1, og det som er skrevet. */ int naming = -1; std::string draft; struct Card { std::string key; Sheet s; }; std::array<Card, 2> cards_;
	void builds(); void buildHead(int x, int y, int w, int h); void buildCard(int i, int x, int y, int w, int h); void buildPress(int id); bool writing(); void buildMark(int right_, int y, int room);
	void talents();
	void journal(); void bestiary(); void foePage(); void foundEchoes(); void places(); void namedPage(); void turn(int by); void choose(int i); bool met(int i) const; int counted(const std::string& what) const; void statRow(int x, int y, int w, const std::string& what, const std::string& n, int row, u32 c);
	void mapTab();
	void records();
	void settings();
	/** Etasjen sett ovenfra, som ruter med tykkelse. Tegnes på nytt når helten ser noe nytt. */
	struct Chart { std::vector<u32> px; int w = 0, h = 0, s = 0, a = 0, b = 0; u32 key = 0; }; std::array<Chart, 2> charts; int floorNo = 0;
	const Chart& chart(size_t n, int s);
	void pin(int x, int y, int r, u32 c);
	void plan(int x, int y, int w, int h, int s, bool follow);
	std::array<int, 3> barAt(int i) const;
	int barOver() const;
	void microbar();
	std::string goalLine() const;
	void pointer();
	void look();
	void ui(double dt);
	void press(int id);
	void navigate();
	void drawButton(const Button& b, bool hot);
	void hud();
	void abilities();
	void slide(int id, double v);
	void again();
};
}
