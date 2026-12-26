// To navngitte på samme etasje. Bruk tower.bin og -fno-access-control som i tests/kjor.sh.
#include "TowerCore.h"
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace tower;

int main()
{
    std::ifstream file("unreal/Content/Tower/tower.bin", std::ios::binary);
    const std::string data(std::istreambuf_iterator<char>(file), {});
    Game g;
    if (data.empty() || !g.init(reinterpret_cast<const u8*>(data.data()), data.size(), 1)) {
        std::puts("FEIL frø 1: tower.bin");
        return 1;
    }
    int cases = 0, errors = 0;
    for (u32 seed = 1; seed <= 120; ++seed) {
        g.save = Save();
        Run r = g.runFor(3, seed);
        r.i = 30;
        g.begin(r);
        Actor *owner = nullptr, *other = nullptr;
        for (Actor& f : g.foes) if (f.named >= 0) {
            if (g.owns(f, Might::Hook) && g.owns(f, Might::Flame)) owner = &f;
            else other = &f;
        }
        if (!owner || !other) continue;
        ++cases;
        auto check = [&](bool ok, const char* what) {
            if (!ok) {
                std::printf("FEIL frø %u, etasjefrø %u, %s og %s: %s\n", seed, g.F.spec.seed,
                            namedName(owner->named).c_str(), namedName(other->named).c_str(), what);
                ++errors;
            }
        };
        // Isoler dødsøyeblikket. Ingen tid går mellom angrepet og kontrollen.
        owner->st = other->st = St::Rest;
        owner->move = Move::Kast;
        g.unleash(*owner);
        g.ablaze(owner->x, owner->z, owner->named);
        auto hook = [&] { return g.roster.chains.size() == 1 && g.roster.chains.front().who == owner->named; };
        auto flame = [&] { return g.roster.trail.size() == 1 && g.roster.trail.front().who == owner->named; };
        check(hook() && flame(), "mangler krok eller ild før første dødsfall");
        const auto before = g.pots.size();
        g.kill(*other, &g.p);
        check(owner->alive() && g.pots.size() == before + 1, "én overlevende og én ny kiste");
        check(hook(), "den overlevendes krok forsvant");
        check(flame(), "den overlevendes ildspor forsvant");
        g.kill(*owner, &g.p);
        check(g.roster.chains.empty() && g.roster.trail.empty(), "krok og ild etter eierens død");
        Save copy;
        copy.read(g.save.write());
        check(g.pots.size() == before + 2 && copy.stats.count["named"] == 2,
              "forventer to kister og to registrerte seire");
    }
    std::printf("Frø 1–120, %d par med Bram, %d feil\n", cases, errors);
    return errors || !cases ? 1 : 0;
}
