// Tilbakekjøp etter innlasting. Kjør fra roten med tower.bin og -fno-access-control.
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
    auto click = [&](int id) {
        for (const Button& b : g.buttons) if (b.id == id) {
            Input in;
            in.hasMouse = in.mouseMoved = in.click = in.attackByMouse = true;
            in.mouseX = (b.x + b.w / 2.) / g.shownW();
            in.mouseY = (b.y + b.h / 2.) / g.shownH();
            g.tick(1. / 60, in);
            g.tick(1. / 60, {});
            return true;
        }
        return false;
    };
    for (int width : {1920, 1280}) {
        g.save = Save();
        g.resize(width, width * 9 / 16);
        g.enterHub();
        g.openWindow(Mode::Forge);
        g.openForge(0);
        Gear& gear = g.save.gear;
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
        const auto saved = g.save.write();
        g.save = Save();
        g.save.read(saved);
        check(g.save.gold == 18 && g.save.iron == 0 && gear.sold.size() == 10, "188 gull minus 2 x 85");
        g.openForge(0);
        for (int i = 0; i < 12; ++i) g.tick(1. / 60, {});
        check(click(ForgeSwap) && g.buying, "åpne tilbakekjøp");
        check(click(ForgeOlder) && g.soldPage == 1, "eldre salg");
        check(click(ForgeNewer) && g.soldPage == 0, "nyere salg");
        check(click(ForgeOlder) && g.soldPage == 1, "tilbake til den billige ringen");
        const int row = 9 - g.soldPage * g.soldRows;
        check(row >= 0 && row < g.soldRows && click(ForgeSold + row), "klikk på eldste salg");
        Save after;
        after.read(g.save.write());
        std::printf("%d: %d gull, %zu salg igjen\n", width, after.gold, after.gear.sold.size());
        check(after.gold == 10 && after.stats.count["gold"] == 180 &&
              after.gear.sold.size() == 9 && after.gear.items.size() == 3 &&
              after.gear.items.back().stat(Stat::Crit) == 3, "bare ringen til 8 gull kjøpes tilbake");
    }
    // Kontroller begge sider av den gamle grensen og hva som fjernes ved den nye.
    Save s;
    for (int i = 1; i <= Gear::MostSold + 1; ++i) {
        s.gear.read("gear", i, "ring common haste:1");
        s.gold += s.gear.sell(i);
        if (i != 500 && i != 501 && i < Gear::MostSold) continue;
        Save copy;
        copy.read(s.write());
        const auto& sold = copy.gear.sold;
        std::printf("%d solgt, %zu beholdt\n", i, sold.size());
        check(int(sold.size()) == std::min(i, Gear::MostSold) &&
              sold.front().id == std::max(1, i - Gear::MostSold + 1) &&
              sold.back().id == i && copy.gold == 8 * i && copy.write() == s.write(),
              "salgsliste i riktig rekkefølge etter innlasting");
    }
    return errors ? 1 : 0;
}
