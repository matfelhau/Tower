# Plan for Hollow Spire

Oppdatert 26. desember 2026. Hver versjon under er noe Mathias kan spille. Vi går ikke videre før den forrige er spilt og kommentert.

- **[Bestemt]**: Mathias har bedt om det eller sagt ja.
- **[Forslag]**: ikke avgjort. Bygges ikke som noe fast før Mathias har valgt.

Rekkefølgen og inndelingen i versjoner er i seg selv et forslag.
Hvem som gjør hva, står i [docs/ARBEIDSMATE.md](docs/ARBEIDSMATE.md) og i [sakene](https://github.com/matfelhau/Tower/issues).

## Kort oversikt

| Versjon | Det nye du kan prøve | Må være klart først |
|---|---|---|
| v4 (ferdig) | The Hearth, tre dører, 20 ferdigheter for sjeler | |
| **v5** Bedre å spille | Ny lyd og musikk, feilrettinger, ting å knuse | Lydgrenen |
| **v6** Din egen klasse | Aktive evner, stort talenttre, Echoes i en evig modus, ny UI | Godkjente UI-skisser |
| **v7** Gear | Inventory, karakterpanel, utstyr som droppes | v6 og nytt lagringsformat |
| **v8** Quests | Tracker, journal, legendary gear | v7 |
| **v9** Nye steder | Ny dør, første nye biom, ny sjef | v6. Bør komme etter v8 |
| **v10** Hele spillet | Flere dører og biomer, slutt, historie, balanse | v7, v8 og v9 |
| **v11** Demo | En avgrenset utgave for fremmede spillere | Navn, Steam-side, ytelse |
| **v12** Lansering | Hollow Spire på Steam | Det demoen lærte oss |

```
skisser ─> v6 evner og talenttre ─> v7 gear ─> v8 quests og legendary ─┐
                     └────────────> v9 dører og biomer ────────────────┴─> v10 ─> v11 demo ─> v12
```

## v5: Bedre å spille
- [Bestemt] Ny lyd og bakgrunnsmusikk, uten steglyd.
- [Bestemt] Strekene som viser angrep fjernes. Fiendene viser det med kroppen.
- [Bestemt] Hunter i menyen, bueanimasjon, Stone of Deeds inntil veggen, størrelser i øvingsrommet, portal og dør hver for seg, låst kamera ved alteret.
- [Forslag] Krukker, kasser og bein som kan knuses. Mathias luftet ideen, og vi starter enkelt.

**Ferdig når** Mathias kan spille i en halvtime uten å få vondt i hodet, og dødsfall føles rettferdige uten strekene.

## v6: Din egen klasse
- [Bestemt] Talenter som gir aktive evner på egne taster.
- [Bestemt] Et mye større talenttre som forgrener seg, betalt med sjeler. Det skal synes hva som er låst og hva det koster.
- [Bestemt] Ny UI for statistikk, settings, kart og talenttre, etter skisser Mathias har godkjent. Microbar som kan utvides.
- [Bestemt] Echoes: krefter du velger underveis, som varer ut runden og kan kombineres.
- [Bestemt] En egen, evig modus for moro skyld, der du blir så sterk som mulig.
- [Forslag] Echoes bygges én gang og prøves i den evige modusen først. Etter spilling avgjør Mathias om de også skal være i de vanlige dørene.
- [Forslag] Etter hver etasje velger du én av tre Echoes.
- [Forslag] Den evige modusen bruker etasjene som finnes. Nye biomer kommer inn etter hvert. Den må tåle svært mange fiender og effekter uten å hakke.
- [Forslag] Start med seks evner på to taster. Det er nok til å teste om blandingene er gøy.
- [Forslag] Lagringen får et versjonsnummer her, så v7 og v8 ikke ødelegger fremgangen.

**Ferdig når** to runder med samme helt og ulike talenter spilles tydelig forskjellig, og du får lyst til å ta en runde til i den evige modusen.

## v7: Gear
- [Bestemt] Inventory og gear i retning Diablo og Path of Exile, med et karakterpanel.
- [Bestemt] Plasser til våpen, hode, hals (amulett), skuldre, kappe, bryst, belte, bein, føtter, håndledd, ringer og trinkets. Mathias tenker kanskje fire ringer, og kanskje en plass til pet.
- [Forslag] Plassene åpnes i puljer, så hver ny plass merkes:
  1. Våpen, hode, bryst, føtter, amulett og to ringer
  2. Skuldre, kappe, belte, bein, håndledd, to ringer til og to trinkets
  3. Pet
- [Forslag] Lagringen og karakterpanelet lages for alle plassene fra starten, så senere puljer ikke krever ombygging.
- [Bestemt] Alt gear samles i et felles lager i basen, The Hearth. Der kan det selges, oppgraderes, enchantes og gis til en hvilken som helst helt.
- [Forslag] Hver gjenstand får sin egen id og tilhører lageret. Helten låner den bare. Da kan en party-modus bruke det samme lageret senere.
- [Forslag] Først lager, bytte og salg. Så oppgradering og enchanting når det er nok gear å velge mellom.
- [Forslag] Få gjenstander som endrer hvordan du spiller, heller enn mange med litt høyere tall.
- [Forslag] Gear beholdes når du dør, slik sjelene gjør.
- [Forslag] Salg gir gull, og gull betaler oppgradering og enchanting. Sjeler brukes bare på talenter. Gull teller i statistikken, men har ingen bruk ennå.

**Ferdig når** du bytter utstyr fordi du vil spille annerledes, ikke bare fordi pilen er grønn.

## v8: Quests og legendary gear
- [Bestemt] Quests, med tracker under kartet til høyre og en journal.
- [Bestemt] Quests kan gi bra gear og legendary gear.
- [Forslag] Maks tre quests i trackeren.
- [Forslag] Quests gis av figurer i The Hearth, slik at de også forteller historien.
- [Forslag] Hver legendary endrer en evne. Derfor må evnene i v6 sitte først.

**Ferdig når** en quest får deg til å velge en annen dør eller vei enn du ellers ville gjort.

## v9: Nye steder
- [Bestemt] Flere og vanskeligere dører, og biomer. Første nye dør får ett helt nytt biom, egne fiender og egen sjef.
- [Bestemt, senere] Necromancer med ljå som fjerde klasse. [Forslag] Den kommer her.

**Ferdig når** den nye døren føles som et nytt sted, ikke The Bell Tower i nye farger. Da vet vi også hvor mye arbeid ett biom er.

## Party-modus (ikke plassert i en versjon ennå)
- [Bestemt] En modus der du går inn som et party, og kan gi gear fra basen til alle.
- [Åpent] Er de andre AI-helter eller venner på nett? Ingenting bygges før Mathias har svart.

**Hva dagens spill tåler** (lest i koden 26. desember 2026, ikke prøvd):
- Spillet er laget for én helt. Kamera, fiender, døråpning og død spør alle etter den samme helten, flere hundre steder i kampkoden.
- Tiden går i ujevne steg som følger bildefarten, og tilfeldighetene i regler og effekter kommer fra samme kilde. To PC-er vil derfor ikke få samme resultat av de samme knappetrykkene.
- Kampen er skilt fra Unreal. Det gjør den lett å teste, men Unreals ferdige nettspill virker ikke av seg selv.

| Valg | Hva det krever |
|---|---|
| AI-helter | Flere helter samtidig, og en AI som slåss fornuftig. Ingen nettkode. |
| Venner på samme skjerm | Flere helter, flere kontrollere og et felles kamera. Kan spilles over nett gjennom [Steam Remote Play Together](https://partner.steamgames.com/doc/features/remoteplay). |
| Venner på hver sin PC | Alt over, pluss at én PC styrer kampen og sender den til de andre, invitasjoner, forsinkelse, frakobling og regler for hvem som eier gear. Klart dyrest. |

[Forslag] Gjør kampen klar for flere helter rett etter v5, før evner og gear bygges oppå. Alle tre valgene trenger det. Lag AI-helter først, og avgjør nettspill når det er prøvd.

## v10: Hele spillet
- [Bestemt] Flere biomer og dører, og historien om tårnet.
- [Forslag] Fem dører med hvert sitt preg og en siste sjef som gir spillet en slutt. Den evige modusen er målet for den som vil komme lengst mulig.
- [Forslag] Statistikken på tvers av runder brukes til Steam-prestasjoner.
- Balanse, håndkontroll, fullskjerm, skjermvalg og egne taster. Håndkontroll og fullskjerm er ikke prøvd ennå.

**Ferdig når** innholdet er låst. Etter dette retter vi bare feil og balanse.

## v11: Demo
- [Forslag] The First Steps og The Bell Tower, med et lite talenttre.
- Test på flere PC-er og med folk som ikke har sett spillet før.
- Bli med på Steam Next Fest. Et spill kan bare delta én gang, så demoen må være god.

## v12: Lansering
- [Bestemt] Steam på PC.
- Pris, lanseringsdato og Early Access eller ferdig spill avgjøres etter demoen.

## Steam: det som må gjøres utenfor spillet

Sjekket 26. desember 2026.

| Hva | Når | Krav |
|---|---|---|
| Endelig navn | Før Steam-siden | Se under |
| Steamworks-konto | Rundt v8 | [100 dollar per spill](https://partner.steamgames.com/doc/gettingstarted/appfee), pluss avtaler, bank og skatt. [Minst 30 dager](https://partner.steamgames.com/doc/gettingstarted/onboarding) fra betaling til lansering. Mathias må gjøre dette selv. |
| Steam-side | Rundt v9, når grafikk og UI er slik de blir | [Offentlig i minst to uker](https://partner.steamgames.com/doc/store/releasing) før lansering. Jo tidligere, desto flere ønskelister. |
| Next Fest | Med v11 | [14. til 21. juni 2027](https://partner.steamgames.com/doc/marketing/upcoming_events/nextfest/june_2027): påmelding innen 25. april, demo til godkjenning innen 17. mai for å være med i pressevisningen. Neste er i oktober 2027. [Februar er avlyst](https://www.keengamer.com/articles/news/valve-cancels-the-february-2027-steam-next-fest/). |
| Opplysning om AI | Med Steam-siden | Steam ber om at [grafikk, kode og lyd laget med AI-hjelp oppgis](https://partner.steamgames.com/doc/gettingstarted/contentsurvey). Det gjelder dette spillet. |
| Unreal | Etter lansering | [5 % av omsetningen over 1 million dollar](https://www.gamingonlinux.com/2026/12/epic-games-get-more-generous-with-the-new-unreal-engine-5-9-eula/page=1/). |
| Lisenser | Før v11 | Gå gjennom alle lyder, musikk og skrifttyper. Lydene i v4 er CC0 ifølge kildelisten. |

[Forslag] Velg juni eller oktober når v8 er spilt, og senest i midten av april. Er ikke v9 god da, tar vi oktober.

## Åpne valg for Mathias

Ingen av dem stopper v5.

1. **Navnet (før Steam-siden).** «Hollow Spire» er arbeidsnavnet, men [«Hollowspire»](https://store.steampowered.com/app/2739970) av MONKE ligger alt på Steam som kommende spill. Anbefaling: behold navnet internt, og velg et annet før siden lages.
2. **Åpne plassene til gear i puljer (før v7)?** Anbefaling: ja, med sju plasser først.
3. **Beholder du gear når du dør (før v7)?** Anbefaling: ja.
4. **Skal Echoes også være i de vanlige dørene?** Anbefaling: prøv dem i den evige modusen i v6, og avgjør etterpå.
5. **Skal tårnet ha en siste sjef i tillegg til den evige modusen (før v10)?** Anbefaling: ja.
6. **Party med AI-helter eller venner på nett (før v6 bygges)?** Anbefaling: AI-helter først, med kampen klargjort for flere helter.
7. **Åpent eller privat repo.** Koden ligger åpent på GitHub nå. Anbefaling: gjør repoet privat, siden spillet skal selges.

## Ikke i planen ennå
Ideer kommer fra tråden «Finn ideer til Hollow Spire». De flyttes inn her når Mathias har valgt dem.

## Største risikoer
- **For mange systemer på en gang.** Talenter, gear og quests påvirker hverandre. Derfor kommer de én om gangen.
- **Biomer tar tid.** Alt er håndlaget pixel art. v9 viser hva ett biom koster før vi lover flere.
- **Bare én har spilt det.** La gjerne en venn prøve allerede etter v6.
