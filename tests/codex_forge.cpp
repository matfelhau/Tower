// Kjør fra roten av repoet med tower.bin og -fno-access-control som i tests/kjor.sh.
#include "Ui.h"
#include <fstream>
#include <iterator>
using namespace tower;

int main()
{
    constexpr u32 seed = 169021;
    int errors = 0;
    auto check = [&](bool ok, const char* what) {
        if (!ok) { std::printf("FEIL frø %u: %s\n", seed, what); ++errors; }
    };
    std::ifstream file("unreal/Content/Tower/tower.bin", std::ios::binary);
    const std::string data(std::istreambuf_iterator<char>(file), {});
    Game g;
    check(!data.empty() && g.init(reinterpret_cast<const u8*>(data.data()), data.size(), seed), "tower.bin");
    if (errors) return 1;
    auto wait = [&] { for (int i = 0; i < 12; ++i) g.tick(1. / 60, {}); };
    g.save = Save();
    g.resize(1920, 1080);
    g.enterHub();
    wait();
    g.openWindow(Mode::Forge);
    g.openForge(0);
    Gear& gear = g.save.gear;
    for (int n : {500, 501}) {
        g.save = Save();
        for (int i = 1; i <= n; ++i)
            gear.read("gear", i, i == n ? "ring common crit:3" : "ring common haste:1");
        g.press(ForgeAll);
        g.press(ForgeDo);
        check(gear.items.empty() && int(gear.sold.size()) == n && g.save.gold == 8 * n, "massesalg");
        Save copy;
        copy.read(g.save.write());
        std::printf("Solgt %d, etter innlasting %zu, gull %d\n", n, copy.gear.sold.size(), copy.gold);
        check(copy.gold == 8 * n && int(copy.gear.sold.size()) == n &&
              copy.gear.sold.back().id == n, "siste salg må fortsatt kunne kjøpes tilbake");
    }

    // Bare det første salget er billig nok etter to oppgraderinger per ring.
    g.save = Save();
    gear.read("gear", 1, "ring common crit:3");
    for (int i = 2; i <= 10; ++i) gear.read("gear", i, "ring rare haste:1 crit:1");
    for (int i = 11; i <= 12; ++i) gear.read("gear", i, "ring common haste:1");
    g.save.iron = 6;
    g.basket = {1};
    g.press(ForgeDo);
    for (int i = 2; i <= 10; ++i) g.basket.insert(i);
    g.press(ForgeDo);
    g.openForge(1);
    for (int id : {11, 12}) {
        g.forgeId = id;
        g.press(ForgeDo);
        g.press(ForgeDo);
    }
    check(g.save.gold == 18 && g.save.iron == 0 && gear.sold.size() == 10, "188 gull minus 2 x 85");
    g.openForge(0);
    wait();
    g.press(ForgeSwap);
    wait();
    int rows = 0, affordable = 0;
    for (const auto& b : g.buttons) {
        const int index = b.id - ForgeSold;
        if (index < 0 || index >= int(gear.sold.size())) continue;
        ++rows;
        if (gear.sold[gear.sold.size() - 1 - index].price() <= g.save.gold) ++affordable;
    }
    std::printf("Gull %d, synlige salg %d, innenfor saldo %d\n", g.save.gold, rows, affordable);
    check(g.buying && rows > 0, "listen for tilbakekjøp er åpen");
    check(affordable > 0 || std::any_of(g.buttons.begin(), g.buttons.end(),
          [](const auto& b) { return b.id == ForgeOn; }), "må kunne nå ringen til 8 gull");
    return errors ? 1 : 0;
}
