// Kjøres fra repoets rot med -fno-access-control som i tests/kjor.sh.
#include "TowerCore.h"
#include <cstdio>
using namespace tower;

int main()
{
    constexpr unsigned seed = 623388;
    constexpr Cls c = Cls::Wizard;
    Game g;
    g.rng = Rng(seed);
    g.save.read("souls=5000\ngear=1 shoes common dash:6\ngear=2 shoes common dash:7\n"
                "gear=3 shoes common dash:12\ngear=4 ring common haste:3\n"
                "gear=5 ring common haste:1\ngear=6 ring common haste:2\n");
    Gear& bag = g.save.gear;
    int errors = 0;
    auto check = [&](bool ok, const char* what) {
        if (!ok) { std::printf("FEIL frø %u: %s\n", seed, what); ++errors; }
    };
    for (int id = 1; id <= 6; ++id) check(bag.find(id) != nullptr, "mangler testutstyr");
    if (errors) return 1;
    g.save.cls = c;
    g.setHero(c);
    g.vault = true;
    g.behind = Mode::Play;
    g.looked = c;
    auto equip = [&](GearSpot slot, int id) {
        g.into = slot;
        g.gearId = id;
        g.equip();
        check(bag.on(g.looked, slot) == id, "feil gjenstand etter bytte");
    };
    auto shoes = [&](int id) {
        const double before = g.dashCool(g.p);
        const bool arrow = bag.better(c, *bag.find(id));
        equip(GearSpot::Feet, id);
        const double after = g.dashCool(g.p);
        std::printf("Sko %d: %.4f -> %.4f s, pil %d\n", id, before, after, arrow);
        check(arrow == (after < before), "pilen skal følge faktisk kortere ventetid på dash");
    };
    equip(GearSpot::Feet, 2);
    shoes(3);
    for (const char* id : {"foot", "drift", "hands", "fleet", "throw", "thread"})
        check(g.save.learn(c, talentIndex(c, id)), id);
    check(g.save.tree(c).stat(Stat::DashCd) == 53, "forventer 53 % fra talenter");
    equip(GearSpot::Feet, 1);
    shoes(2);
    shoes(3);

    // Samme to ringer i motsatt rekkefølge. Bare den svakeste bør byttes.
    for (int first : {4, 5}) {
        equip(GearSpot::Ring1, first);
        equip(GearSpot::Ring2, first == 4 ? 5 : 4);
        const Item& ring = *bag.find(6);
        const GearSpot slot = bag.best(c, ring);
        const int before = bag.stat(c, Stat::Haste);
        check(bag.better(c, ring), "mangler pil for bedre ring");
        equip(slot, 6);
        const int after = bag.stat(c, Stat::Haste);
        std::printf("Første ring %d: haste %d -> %d\n", first, before, after);
        check(before == 4 && after == 5, "foreslått ringbytte skal gi 3 + 2");
        if (first == 4) {
            bag.strip(c, GearSpot::Ring1);
            bag.strip(c, GearSpot::Ring2);
        }
    }
    g.looked = Cls::Warrior;
    equip(GearSpot::Ring1, 6);
    Save copy;
    copy.read(g.save.write());
    check(copy.gear.on(Cls::Warrior, GearSpot::Ring1) == 6 &&
          copy.gear.stat(c, Stat::Haste) == 3 && copy.gear.items.size() == 6,
          "overføring mellom helter og ny innlasting");
    return errors ? 1 : 0;
}
