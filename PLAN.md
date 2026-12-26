# Plan for Hollow Spire

Oppdatert 26. desember 2026. Hver versjon under er noe Mathias kan spille. Vi går ikke videre før den forrige er spilt og kommentert.

- **[Bestemt]**: Mathias har bedt om det eller sagt ja.
- **[Forslag]**: ikke avgjort. Bygges ikke som noe fast før Mathias har valgt.

Mathias sa samlet ja til forslagene i prosjektchatten 26. desember 2026, og det omfatter rekkefølgen, gear, Echoes og party. Enkeltpunkter kan endres når som helst. Innholdet i en utgave kan fortsatt ha punkter som bare er forslag.
Hvem som gjør hva, står i [docs/ARBEIDSMATE.md](docs/ARBEIDSMATE.md) og i [sakene](https://github.com/matfelhau/Tower/issues).

## Versjonsnumre
[Bestemt] Versjoner skrives med tre tall. Små utgaver øker det siste (0.0.5, 0.0.6), store øker det midterste (0.1.0, 0.2.0). v4 heter nå 0.0.4. Spillet viser hvilken versjon det er, og en enkel liste over hva som er nytt.

[Forslag] Hvilket nummer hver store utgave får. 1.0.0 er lanseringen.

[Forslag] De store utgavene deles i små, så det kommer noe nytt å prøve ofte. 0.1.0 kommer for eksempel som 0.1.0, 0.1.1 og 0.1.2.

## Kort oversikt

| Versjon | Det nye du kan prøve | Må være klart først |
|---|---|---|
| 0.0.4 (ferdig, het v4) | The Hearth, tre dører, 20 ferdigheter for sjeler | |
| **0.0.5** (ferdig) Bedre å spille | Ny lyd og musikk, feilrettinger, ting å knuse, «hva er nytt» | Lydgrenen |
| **0.0.6** (ferdig) Grunnmur | Ny Hunter, dørknapp og ny innredning i The Hearth, tydeligere treff og jevnere bilde. Under panseret: kampen tåler flere helter, og utviklerpanelet er på plass | 0.0.5 |
| **0.0.7** (ferdig) Lettere nærkamp | Warrior får avbryte slag, heltene trekker våpenet, og rettelser etter at 0.0.6 er prøvd | 0.0.6 |
| **0.0.8** (ferdig) Modulære etasjer | Etasjene du kjenner, satt sammen av flere rom med varianter | 0.0.6. Kan lages samtidig med 0.0.7 |
| **0.0.9** (ferdig) The Endless Cells | Første helt nye etasjetype: et fengsel der du velger hvilke celler du åpner | 0.0.8. Kan lages samtidig med 0.1.0 |
| **0.1.0** (klar til å bygges) Din egen klasse | Aktive evner, eget talenttre per helt, ny UI, og sjefene får egne entréer | 0.0.6 |
| **0.1.1** (klar til å bygges) The Endless Stair | Den evige modusen, med Echoes og The Bargain | 0.1.0 |
| **0.1.2** (klar til å bygges) Oppslagsverket | Bestiary, Tower notes og Records, Living Light, The Horde og Killing Spree | 0.1.0 |
| **0.1.3** (klar til å bygges) To nye sjefer | The Drowned Queen i The Drowned Hall og The Choirmaster i The Unlit Chapel | 0.1.0 |
| **0.2.0** (klar til å bygges) Gear | Inventory, karakterpanel og The Vault | 0.1.0 |
| **0.2.1** (klar til å bygges) The Forge | Selg, oppgrader og enchant. To oppsett per helt | 0.2.0 |
| **0.2.2** Farlige veier | To utganger, The Named Dead og The Grave Robber | 0.2.0 |
| **0.2.3** Weapon Types | Tre slags våpen til hver helt, som slår helt forskjellig | 0.2.0 |
| **0.3.0** Quests | Korte oppdrag fra tre som sitter ved bålet, med tracker og journal | 0.2.0 |
| **0.3.1** Legendary gear | Én legendary til hver av de åtte evnene | 0.1.0 og 0.3.0 |
| **0.3.2** Soul Gems | Steiner som gir gear egne krefter | 0.2.1 |
| **0.4.0** Nye steder | The Frozen War: ny dør og nytt biom, med The Twin Widows | 0.0.8 og 0.1.0. Bør komme etter 0.3.0 |
| **0.4.1** The Endless Ball | En ny etasjetype der de døde danser | 0.0.8 |
| **0.4.2** Farer og hemmeligheter | The Butcher, skjulte rom bak veggene og uvær utenfor tårnet | 0.0.8, 0.1.2 og 0.2.0 |
| **0.5.0** Party | Helter spillet styrer, med gear fra basen. Get Up! når en venn faller | 0.0.6 og 0.2.0 |
| **0.5.1** Team Strikes | Felles angrep for hvert par | 0.5.0 |
| **0.6.0** Fusions | Smelt to evner sammen til én ny | 0.1.0 |
| **0.6.1** The Necromancer | Den fjerde helten | 0.2.3 og 0.5.0 |
| **0.6.2** The Singing Mine | Ny etasjetype, med sjefen The Bone Wyrm | 0.4.0 |
| **0.6.3** The Bone Foundry | Ny etasjetype | 0.4.0 |
| **0.6.4** The Relay | Egen modus der hver helt tar én etasje alene, og alle tre møter sjefen sammen | 0.1.1 og 0.5.0 |
| **0.7.0** Historien | The King Below og Last Memories | 0.3.0 |
| **0.7.1** The Templar | Den femte helten | 0.6.1 |
| **0.8.0** Slutten | Den siste sjefen, The Hollow King, og en ekstra del av The Endless Stair | 0.7.0 |
| **0.8.1** Beyond the Tree | Nivåer uten noe siste, og balanse av hele spillet | 0.8.0 |
| **0.9.0** Demo | En avgrenset utgave for fremmede spillere | Navn, Steam-side, ytelse |
| **1.0.0** Lansering | Hollow Spire på Steam | Det demoen lærte oss |

**Byggegrener:** 0.1.0 til 0.2.1 bygges fra hver sin gren, `bygg-0.1.0` til `bygg-0.2.1`, og ikke fra toppen av `unreal`. Hver gren er den testede utgaven pluss rettelsen av utgangen (#219). Ikke slett grenene, og ikke slå dem inn i `unreal`.

## 0.0.5: Bedre å spille
- [Bestemt] Ny lyd og bakgrunnsmusikk, uten steglyd.
- [Bestemt] Strekene som viser angrep fjernes. Fiendene viser det med kroppen.
- [Bestemt] Hunter i menyen, bueanimasjon, Stone of Deeds inntil veggen, størrelser i øvingsrommet, portal og dør hver for seg, låst kamera ved alteret.
- [Bestemt] Versjonsnummer og «What's new» i spillet.
- [Forslag] Krukker, kasser og bein som kan knuses. Mathias luftet ideen, og vi starter enkelt.

**Ferdig når** Mathias kan spille i en halvtime uten å få vondt i hodet, og dødsfall føles rettferdige uten strekene.

## 0.0.6: Grunnmur
- [Bestemt] Kampen gjøres klar for flere helter samtidig, fordi Mathias vil ha et party.
- Utviklerpanel for raske tester.
- Tydeligere treff, og ingen hakk når et lys tennes.
- Ellers skal spillet kjennes likt ut som 0.0.5.

**Ferdig når** testene viser at en runde går som før, og en testkamp med to helter fungerer.

## 0.0.7: Lettere nærkamp
- [Bestemt] Nærkamp skal være like overkommelig som avstand. Første grep: et sverdslag kan avbryte slaget til vanlige fiender.
- Rettelser etter 0.0.6: skiltet som dekker helten, og helten som blir hvit foran en åpen dør.
- Tallene til oppslagsverket i 0.1.0 samles inn fra denne utgaven, så historikken finnes når sidene bygges ([sak 70](https://github.com/matfelhau/Tower/issues/70)).
- Det Mathias sier etter å ha prøvd 0.0.6, går foran resten.

**Ferdig når** Mathias synes Warrior er like morsom å spille som de andre.

## 0.0.8: Modulære etasjer
- [Bestemt] Hver etasje genereres av moduler med varianter, som slås sammen så det ser bra ut og gir mening.
- [Forslag] Grunnarbeidet kommer før 0.1.0 og prøves på de fire etasjetypene som finnes. The Endless Stair trenger variasjonen mest.
- [Bestemt] Nye etasjetyper bygges først når Mathias har godkjent dem i idépanelet. Den første kommer i 0.0.9.

**Hva dagens system har** (lest i koden 26. desember 2026): tema, fire planløsninger, åtte romformer, mål og en regel per etasje. Testene sjekker at alt kan nås.

**Hva som mangler:**
- Alle rom er like store og står i et fast rutenett. Gangene er alltid rette.
- Et rom er bare en form. Krukker, kasser og tønner står i klynger langs veggene, men resten av pynten strøs tilfeldig, og bare kapellet har benker som står i system.
- Rom har ingen oppgave. Fiender fordeles likt, og det finnes ikke skattkammer, hvilerom eller et rom som bygger opp mot målet.
- Samme rom kan komme flere ganger på rad.

**Slik løses det:**
1. Rom tegnes som små kart i data, med merker for fiender, pynt, skatter og utganger. Flere størrelser kommer som eget steg etterpå, fordi gangene, veggene og kartet regner med dagens størrelse.
2. Hvert rom har flere møbleringer og kan snus og speilvendes, slik at ett rom gir mange utgaver.
3. Hvert rom får en oppgave: start, kamp, skatt, ro eller mål. Etasjen settes sammen etter en oppskrift.
4. Hver etasjetype har egne rom i tillegg til felles rom, og egne overganger mellom dem.

**Ferdig når** ti runder på samme etasjetype ser ulike ut, hvert rom ser ut som det hører hjemme der, og en ny etasjetype kan legges til som data.

## 0.0.9: The Endless Cells
- [Bestemt] Et fengsel uten slutt. Spakene åpner celler, og den som sitter der, kan være venn, skatt eller fiende.
- [Forslag] Den kommer først av de fire nye etasjetypene, fordi den bruker fiendene som finnes og viser om modulene fra 0.0.8 holder. Da får Mathias et nytt sted å prøve før de store systemene i 0.1.0.
- Godkjente etasjetyper bygges én om gangen: The Endless Cells (0.0.9), The Endless Ball (0.4.1), The Singing Mine (0.6.2) og The Bone Foundry (0.6.3). Hver får en regel, egne rom og et bindeledd. Detaljene står i sakene.

**Ferdig når** ti runder på rad ser ulike ut, og Mathias forstår regelen uten forklaring.

## 0.1.0 til 0.1.3: Din egen klasse
Først evner, talenttre, ny UI og Boss Entrances (0.1.0). Så Echoes, The Endless Stair og The Bargain (0.1.1). Så oppslagsverket, Living Light, The Horde og Killing Spree (0.1.2). Til slutt to nye sjefer på stedene som finnes (0.1.3).

- [Bestemt] Talenter som gir aktive evner på egne taster.
- [Bestemt] Boss Entrances (0.1.0): hver sjef får sin egen entré på to sekunder. Kameraet glir inn, dørene låses og navnet fyller skjermen. Den kan hoppes over, og er kortere andre gang.
- [Bestemt] Et mye større talenttre som forgrener seg, betalt med sjeler. Det skal synes hva som er låst og hva det koster.
- [Bestemt] Ny UI for statistikk, settings, kart og talenttre, etter skisser Mathias har godkjent. Microbar som kan utvides.
- [Bestemt] Living Light: magi og eksplosjoner lyser opp rommet, og hver evne har sin farge. Lyset må først bli mye raskere, så spillet ikke hakker midt i kampen.
- [Bestemt] Et oppslagsverk i spillet med statistikk: Bestiary (hver fiende og sjef, hvor mange du har drept, og hvor ofte de har drept deg), Tower notes (sidene med historie du finner) og Records (tall på tvers av alt). Det du ikke har møtt, er skjult.
- [Forslag] Steder du har vært og Echoes du har funnet, får egne sider i Journal. Gear kommer til i 0.2.0 og oppskriftene til Fusions i 0.6.0.
- [Bestemt] Echoes: krefter du velger underveis, som varer ut runden og kan kombineres.
- [Bestemt] En egen, evig modus for moro skyld, der du blir så sterk som mulig.
- [Bestemt] Echoes bygges én gang og prøves i den evige modusen først. Etter spilling avgjør Mathias om en mildere utgave også skal være i de vanlige dørene.
- [Bestemt] Den evige modusen har egen dør i The Hearth og egne rekorder. Echoes stables uten grense, og fiendene blir stadig flere.
- [Bestemt] Etter hver etasje velger du én av tre Echoes.
- [Bestemt] Ni Echoes i tre familier (Flame, Bone, Soul). Samme en gang til blir villere, og alle tre i en familie vekker noe stort.
- [Bestemt] Modusen heter The Endless Stair. Hver femte etasje har en sjef som gir tre Echoes. Man mister ikke gear der.
- [Bestemt] The Bargain: hver tredje etasje kan du ta en forbannelse og få to Echoes for den.
- [Bestemt] Den nye UI-en er godkjent, med 64 talenter der 8 gir evner.
- [Bestemt] Hver helt får sitt eget talenttre, fordi heltene senere skal gå sammen i et party. Sjelene er felles.
- [Bestemt] Nærkamp skal kunne balanseres med talenter og gear, ikke bare med tall på fiendene. Warrior får for eksempel lifesteal: treff gir litt liv tilbake.
- Utkastet til treet er laget for ett felles tre og må gjøres om til ett per helt. Fremgangen fra tidligere utgaver skal overføres uten tap.
- Den nye UI-en er ikke tegnet for 1280 x 720 ennå. Designteamet gjør det før den bygges ferdig.
- [Bestemt] Killing Spree: dreper du mange uten pause, blir du raskere og får mer gull. Telleren vises stort og kan slås av i Settings.
- [Bestemt] The Drowned Queen: vannet stiger i tre trinn, og de druknede kommer opp av det. The Choirmaster: et kor av gjenferd, der angrepene følger musikken og også vises med lys. [Forslag] De kommer tidlig, fordi nesten alle runder i dag ender mot The Bell Ringer.
- [Bestemt] The Horde: dørene smeller igjen, og rommet fylles med svake fiender i tre bølger. Jo raskere du rydder, jo bedre blir kisten. [Forslag] Den kommer også i The Endless Stair.
- [Forslag] Den evige modusen bruker etasjene som finnes. Nye biomer kommer inn etter hvert. Den må tåle svært mange fiender og effekter uten å hakke.

**Ferdig når** to runder med samme helt og ulike talenter spilles tydelig forskjellig, og du får lyst til å ta en runde til i den evige modusen.

## 0.2.0 til 0.2.3: Gear
- [Bestemt] Inventory og gear i retning Diablo og Path of Exile, med et karakterpanel.
- [Bestemt] Plasser til våpen, hode, hals (amulett), skuldre, kappe, bryst, belte, bein, føtter, håndledd, hansker, fire ringer, to trinkets og pet.
- [Bestemt] Plassene åpnes i puljer, så hver ny plass merkes:
  1. Våpen, hode, bryst, føtter, amulett og to ringer
  2. Skuldre, kappe, belte, bein, håndledd, hansker, to ringer til og to trinkets
  3. Pet
- [Bestemt] Karakterpanelet viser alle plassene fra starten. Hjelm, skuldre, kappe, bryst og våpen synes på figuren.
- [Forslag] Lagringen lages også for alle plassene, så senere puljer ikke krever ombygging.
- [Bestemt] Alt gear samles i et felles lager i basen, The Hearth. Der kan det selges, oppgraderes, enchantes og gis til en hvilken som helst helt.
- [Forslag] Hver gjenstand får sin egen id og tilhører lageret. Helten låner den bare. Da kan en party-modus bruke det samme lageret senere.
- [Bestemt] The Vault: lageret i The Hearth, der hyllene fylles mens samlingen vokser.
- [Bestemt] The Forge: selg for gull, oppgrader med gull og materialer, og enchant med sjeler. Da byttes én egenskap ut, og du velger mellom tre nye.
- [Bestemt] To utganger: dørene viser hva som venter, en trygg vei med sjeler eller en farlig med gear.
- [Bestemt] Two Builds: hver helt får to oppsett med egne talenter, evner og gear. De byttes gratis ved Stone of Deeds, og sjelene gjelder for begge.
- [Bestemt] Weapon Types: Warrior får sverd og skjold, stor øks eller spyd. Hunter får langbue, armbrøst eller kastekniver. Wizard får stav, tryllestav eller bok. Øks og spyd når lenger, og hjelper nærkamp.
- [Bestemt] The Named Dead: noen fiender har navn, dobbel størrelse og to tilfeldige krefter, og slipper alltid noe bra.
- [Bestemt] The Grave Robber: en tyv med sekk som bare løper. Ta den før den når portalen.
- [Forslag] Først lager og bytte (0.2.0). Så smia og Two Builds (0.2.1). Så farligere veier med bedre gear (0.2.2), og til slutt våpentypene (0.2.3).
- [Bestemt] Gear kan også gi lifesteal og andre egenskaper som gjør nærkamp tryggere. [Forslag] Samlet lifesteal fra talenter og gear får en øvre grense, så ingen blir udødelig.
- [Forslag] Få gjenstander som endrer hvordan du spiller, heller enn mange med litt høyere tall.
- [Bestemt] Når du dør, mister du bare det du fant i den runden. Alt i basen er trygt.

**Ferdig når** du bytter utstyr fordi du vil spille annerledes, ikke bare fordi pilen er grønn.

## 0.3.0 til 0.3.2: Quests og legendary gear
- [Bestemt] Quests, med tracker under kartet til høyre og en journal.
- [Bestemt] Quests kan gi bra gear og legendary gear.
- [Bestemt] Korte oppdrag: velg opptil tre i The Hearth. Du ser belønningen først, og den faller foran deg når du er ferdig. Tre typer: slå noen, klar en etasje på en bestemt måte, eller finn noe. De tar en runde eller to, og du beholder det du har rukket hvis du dør.
- [Bestemt] Åtte legendaries, én til hver evne. Hver av dem forandrer hvordan evnen virker. Alle helter kan bruke dem.
- [Bestemt] Soul Gems: steiner i gear som gir hver sin kraft. To like i samme gear gir noe ekstra, og tre like smeltes til én sterkere i The Forge.
- [Bestemt] Faces by the Fire: The Old Knight, The Quiet Sister og The Gravedigger sitter ved bålet og gir oppdragene. De vet hva som skjedde i forrige runde, og alt de sier kan hoppes over.
- Evnene i 0.1.0 må sitte før legendaries lages.

**Ferdig når** en quest får deg til å velge en annen dør eller vei enn du ellers ville gjort.

## 0.4.0 til 0.4.2: Nye steder
- [Bestemt] The Twin Widows: to sjefer samtidig. Når den ene dør, arver den andre angrepene hennes. [Forslag] De er sjefene i The Frozen War.
- [Bestemt] The Frozen War er den nye døren og det nye biomet: et slag frosset i tid. Det du går nær, våkner og fortsetter der det slapp, også pilene i luften. Lok en fiende foran en pil, så treffer den ham. Du velger selv hvor mye av slaget du vekker.
- [Forslag] Rommene lages med de modulære etasjene fra 0.0.8, og «frosset» er en egenskap ved fiender og prosjektiler, ikke en egen utgave av hver.
- [Bestemt] The Endless Ball: de døde danser videre og bryr seg ikke om deg før du slår først. [Forslag] Den kommer rett etter The Frozen War, som 0.4.1.
- Må prøves tidlig i The Frozen War: hvor nær du må gå før noe våkner, og at det alltid synes hva som er i ferd med å våkne.
- [Bestemt] Flere og vanskeligere dører, og biomer. Første nye dør får ett helt nytt biom, egne fiender og egen sjef.
- [Bestemt] The Butcher: en enorm slakter som sjelden og plutselig bryter inn. Løp eller slåss. Når du utgangen, gir han seg.
- [Bestemt] Behind the Wall: vegger med sprekker kan slås ned, og skjuler hemmelige rom.
- [Bestemt] The Storm Outside: noen runder er det uvær ute, og lynet lyser opp rommet. Bygger på Living Light. Glimtene kan dempes i Settings.
- [Forslag] De tre kommer sammen som 0.4.2.

**Ferdig når** den nye døren føles som et nytt sted, ikke The Bell Tower i nye farger. Da vet vi også hvor mye arbeid ett biom er.

## 0.5.0 og 0.5.1: Party
- [Bestemt] En modus der du går inn som et party, og kan gi gear fra basen til alle.
- [Bestemt] Først helter som spillet styrer. De har hvert sitt utstyr, nivå og talenttre.
- [Bestemt] Du velger to helter som blir med, og bytter hvem du styrer med én tast. Flere helter gir flere fiender. Går du alene, får du flere sjeler.
- [Bestemt] Team Strikes: hvert par helter har sitt eget felles angrep.
- [Bestemt] Get Up!: en venn som faller, blir liggende på kne. Stå ved siden av i tre sekunder, så reiser vennen seg med ett hjerte. Runden er over først når alle ligger.
- [Bestemt] Deretter venner på samme skjerm, som kan bli med over nett gjennom Steam. Eget nettspill er ikke med i planen.
- [Forslag] Partyet kommer som 0.5.0, etter gear og første nye sted.

**Hva dagens spill tåler** (lest i koden 26. desember 2026, ikke prøvd):
- Spillet er laget for én helt. Kamera, fiender, døråpning og død spør alle etter den samme helten, flere hundre steder i kampkoden.
- Tiden går i ujevne steg som følger bildefarten, og tilfeldighetene i regler og effekter kommer fra samme kilde. To PC-er vil derfor ikke få samme resultat av de samme knappetrykkene.
- Kampen er skilt fra Unreal. Det gjør den lett å teste, men Unreals ferdige nettspill virker ikke av seg selv.

| Valg | Hva det krever |
|---|---|
| AI-helter | Flere helter samtidig, og en AI som slåss fornuftig. Ingen nettkode. |
| Venner på samme skjerm | Flere helter, flere kontrollere og et felles kamera. Kan spilles over nett gjennom [Steam Remote Play Together](https://partner.steamgames.com/doc/features/remoteplay). |
| Venner på hver sin PC | Alt over, pluss at én PC styrer kampen og sender den til de andre, invitasjoner, forsinkelse, frakobling og regler for hvem som eier gear. Klart dyrest. |

Derfor kommer 0.0.6 før evner og gear.

## 0.6.0 til 0.8.0: Hele spillet
- [Bestemt] Flere biomer og dører.
- [Bestemt] The King Below: tårnet er bygget oppå en konge som ikke ville dø. Klokken holder ham i søvn, og sjefene var vokterne hans. Når siste vokter faller, åpner en dør seg ned. Du kan slå kongen eller ta plassen som den nye som ringer. Historien fortelles kort, uten lange scener.
- [Bestemt] Last Memories: et glimt på ti sekunder av hvem en sjef var, første gang den faller.
- [Bestemt] The Hollow King er den siste sjefen, i tre deler. Han låner ett angrep fra hver sjef du har slått. Etterpå åpnes en ekstra del av The Endless Stair.
- [Forslag] Historien er ferdig i 0.7.0, men Tower notes i 0.1.2 og figurene i 0.3.0 skrives slik at de peker mot den.
- [Bestemt] The Bone Wyrm: en drage av bein som graver seg gjennom gulvet. Sjef i The Singing Mine.
- [Bestemt] The Relay: tre etasjer, én helt på hver, og en Echo til neste helt. Alle tre møter sjefen sammen.
- [Bestemt] Fusions: smelt to evner sammen til én ny ved alteret. Du oppdager oppskriftene selv, og en bok i The Hearth husker dem. De åtte evnene gir 28 par, og vi starter med de seks villeste.
- [Bestemt] To nye etasjetyper: The Singing Mine (skudd spretter fra krystaller som kan sprenge) og The Bone Foundry (glødende metall renner i pulser).
- [Bestemt] The Necromancer: den fjerde helten, med ljå, bein og kraft fra dem du alt har drept. Låses opp ved å slå en sjef. [Forslag] Kommer som 0.6.1.
- [Bestemt] The Templar: den femte helten, med skjold og hellig lys. [Forslag] Kommer som 0.7.1.
- [Bestemt] Beyond the Tree: når talenttreet er fullt, gir sjelene små nivåer uten noe siste. De vanlige dørene har en grense, The Endless Stair har ingen. [Forslag] Kommer som 0.8.1.
- [Forslag] Fusions kommer som 0.6.0. Derfor bør evnene i 0.1.0 lages slik at en ny evne kan legges til som data.
- [Forslag] Fem dører med hvert sitt preg. Den evige modusen er målet for den som vil komme lengst mulig.
- [Forslag] Statistikken på tvers av runder brukes til Steam-prestasjoner.
- Balanse, håndkontroll, fullskjerm, skjermvalg og egne taster. Håndkontroll og fullskjerm er ikke prøvd ennå.

**Ferdig når** innholdet er låst. Etter dette retter vi bare feil og balanse.

## 0.9.0: Demo
- [Forslag] The First Steps og The Bell Tower, med et lite talenttre.
- Test på flere PC-er og med folk som ikke har sett spillet før.
- Bli med på Steam Next Fest. Et spill kan bare delta én gang, så demoen må være god.

## 1.0.0: Lansering
- [Bestemt] Steam på PC.
- Pris, lanseringsdato og Early Access eller ferdig spill avgjøres etter demoen.

## Steam: det som må gjøres utenfor spillet

Sjekket 26. desember 2026.

| Hva | Når | Krav |
|---|---|---|
| Endelig navn | Før Steam-siden | Se under |
| Steamworks-konto | Rundt 0.3.0 | [100 dollar per spill](https://partner.steamgames.com/doc/gettingstarted/appfee), pluss avtaler, bank og skatt. [Minst 30 dager](https://partner.steamgames.com/doc/gettingstarted/onboarding) fra betaling til lansering. Mathias må gjøre dette selv. |
| Steam-side | Rundt 0.4.0, når grafikk og UI er slik de blir | [Offentlig i minst to uker](https://partner.steamgames.com/doc/store/releasing) før lansering. Jo tidligere, desto flere ønskelister. |
| Next Fest | Med 0.9.0 | [14. til 21. juni 2027](https://partner.steamgames.com/doc/marketing/upcoming_events/nextfest/june_2027): påmelding innen 25. april, demo til godkjenning innen 17. mai for å være med i pressevisningen. Neste er i oktober 2027. [Februar er avlyst](https://www.keengamer.com/articles/news/valve-cancels-the-february-2027-steam-next-fest/). |
| Opplysning om AI | Med Steam-siden | Steam ber om at [grafikk, kode og lyd laget med AI-hjelp oppgis](https://partner.steamgames.com/doc/gettingstarted/contentsurvey). Det gjelder dette spillet. |
| Unreal | Etter lansering | [5 % av omsetningen over 1 million dollar](https://www.gamingonlinux.com/2026/12/epic-games-get-more-generous-with-the-new-unreal-engine-5-9-eula/page=1/). |
| Lisenser | Før 0.9.0 | Gå gjennom alle lyder, musikk og skrifttyper. Lydene er CC0, og forfatter og kilde står i `tools/sound/src/CREDITS.md`. 13 kildesider lot seg ikke lese automatisk og må åpnes i en nettleser. Listen kommer i CREDITS.md med #63. |

[Forslag] Velg juni eller oktober når 0.3.0 er spilt, og senest i midten av april. Er ikke 0.4.0 god da, tar vi oktober.

## Åpne valg for Mathias

Ingen av dem stopper 0.0.5.

1. **Navnet (før Steam-siden).** «Hollow Spire» er arbeidsnavnet, men [«Hollowspire»](https://store.steampowered.com/app/2739970) av MONKE ligger alt på Steam som kommende spill. Anbefaling: behold navnet internt, og velg et annet før siden lages.
2. **Åpent eller privat repo.** Koden ligger åpent på GitHub nå. Anbefaling: gjør repoet privat, siden spillet skal selges.
3. **Echoes i de vanlige dørene?** Avgjøres etter at 0.1.0 er spilt.

## Ikke i planen ennå
Ideer kommer fra tråden «Finn ideer til Hollow Spire». De flyttes inn her når Mathias har godkjent dem i [idépanelet](https://claude.ai/artifact/6gVwhscM57cTn3PsGYKpxa).

## Største risikoer
- **For mange systemer på en gang.** Talenter, gear og quests påvirker hverandre. Derfor kommer de én om gangen.
- **Biomer tar tid.** Alt er håndlaget pixel art. 0.4.0 viser hva ett biom koster før vi lover flere.
- **Bare én har spilt det.** La gjerne en venn prøve allerede etter 0.1.0.
