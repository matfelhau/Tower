# Gear på figuren

`unreal/Content/Tower/gear.bin` har våpen, hode, bryst, føtter, skuldre, kappe, hansker, belte, bein og håndledd til Warrior, Wizard og Hunter i fire sjeldenheter, i alle bevegelsene heltene har i dag og åtte retninger. `Core/Look.h` leser filen og lager et vanlig `Sheet`, så resten av spillet tegner helten som før.

## Slik brukes det

```cpp
GearLook look;                       // én gang. gear.bin må ligge i minnet så lenge den brukes
look.load(data, size);
Sheet s;                             // på nytt når helten bytter gear, ikke hvert bilde
look.dress("warrior", assets.sheets.at("warrior"), {"warrior_helm_epic", "warrior_boots_rare"}, s);
```

- Navnet på et lag er det samme som `Item::icon()`: `<helt>_<weapon|helm|chest|boots>_<common|rare|epic|legend>`. Ta med alt helten har på. Navn som ikke synes på figuren, som amuletter og ringer, blir oversett.
- Skuldre, kappe, hansker, belte, bein og håndledd er like for alle heltene, og heter `alle_<shoulder|cape|gloves|belt|legs|wrist>_<sjeldenhet>`.
- Våpen, hode, bryst og føtter uten gear får `common`, altså klærne helten har i dag. De andre plassene er tomme.
- Skuldrene og kappen som hører til brystplaten, er egne lag (`own_shoulder`, `own_cape`). Spillet bytter dem ut når helten har egne skuldre eller egen kappe på.
- Arket har de samme bildene i samme rekkefølge som `assets/<helt>.js`, så `heroFrame()` og alle bevegelsene virker uendret. Størrelsen på arket kan variere.
- Har helten ikke gear som synes, kan spillet bruke det vanlige arket og hoppe over `dress`.
- `look.portrait("warrior", worn, s)` lager det store bildet i Character på samme måte. Arket får seks bilder, i samme rekkefølge som heltens seks i arket `portrett`. Velg størrelsen på skjermen etter det vanlige bildet, ellers kan helten hoppe i størrelse når et høyt våpen tas på. Med `true` til slutt får du samme bilde halvannen gang så stort.
- Er noe galt med filen, svarer `load` eller `dress` false. Da kan spillet tegne det vanlige arket.

## Formatet

Tall er little endian. Filen har ni deler etter hverandre: først én per helt, så én per helt til det store bildet (navnene på lagene begynner med `portrait_`), og til slutt den store utgaven av det (`large_`). Hver del ser slik ut:

| Felt | Type |
|---|---|
| `GEAR` | 4 byte |
| antall lag, antall bilder | 2 × u16 |
| per lag: lengden på navnet, navnet | u8, tekst |
| per lag, per bilde: bredde, høyde, venstre kant, topp | u8, u8, i16, i16 |
| per lag: størrelse utpakket, størrelse pakket, data | u32, u32, deflate uten hode |

Utpakket er dataene fire plan etter hverandre: materiale, tone, retning (som i de vanlige arkene) og dybde. Hvert plan har alle bildene etter hverandre. Dybden er lagret som forskjellen fra pikselen til venstre.

Lagene legges sammen piksel for piksel: minst dybde vinner, og konturen (materiale 250) får 2 lagt til dybden. Ved likhet vinner det første laget i rekkefølgen kropp, våpen, hode, bryst, føtter, skuldre og kappe fra brystplaten, og så de seks andre plassene.

## Når noe endres

- Er en helt eller en bevegelse endret i `tools/pixel/`, må både `export.py` og `gear.py` kjøres. `gear.py portrett`, `gear.py warrior` og så videre lager bare den delen på nytt. `tests/look.cpp` feiler hvis antall bilder ikke stemmer, eller hvis en helt uten gear ikke lenger ligner det vanlige arket.
- Nye våpentyper (#105) er nye lag. De seks plassene som er like for alle, tegnes i `gear_more.py`. Flere plasser må også inn i `More` i `Look.cpp`.
- `gear_check.py` sammenligner lagene med figurer tegnet i ett stykke.
