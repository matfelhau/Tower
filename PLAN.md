# Plan for forbedring

Forslag til rekkefølge. Ikke noe her er låst.

## 0. Nytt uttrykk: detaljert pixel art (ferdig)
Klasser, fiender, Klokkeren, fem etasjer, effekter og menyer er tegnet om. Neste løft her er flere animasjonsbilder per slag og flere varianter av pynt.

## 1. Spillet i Unreal (pågår)
- Kamp, etasjegenerator, pikselmotor, lyd og menyer er skrevet om til C++ i `unreal/`, med større rom.
- Unreal viser bildet og tar imot styringen. Kjernen er uavhengig av Unreal og kan testes for seg.

**Ferdig når** det er bygget og spilt på PC-en i Unreal.

## 2. Finn ut om det er gøy
- Spill 5 til 10 runder med hver klasse, og noter hva som er kjedelig, urettferdig eller uklart.
- Juster tallene i `unreal/Source/Tower/Core/Data.cpp`.
- Avgjør hvilke etasjelover som beholdes.

**Ferdig når** du har lyst til å ta en runde til uten å måtte.

## 3. Trygg etasje og dører
Bygget i Unreal-versjonen. Når en runde er over, våkner helten i en trygg etasje i bunnen av tårnet, ikke i hovedmenyen.
- The Hearth har en hall med tre dører i veggen, de to andre heltene (E for å bytte) og steinen med rekorder. Østover ligger alteret med skill-treet, sørover øvingsrommet med dukker. Låste dører har lenker og hengelås. «Try again» går rett inn igjen.
- **Første dør, The First Steps, er en tutorial-bane** med tre korte etasjer og Key Warden som sjef. Deretter The Bell Tower (den opprinnelige runden) og The Restless Tower (samme tårn med blandede regler).
- Rom og fiender er merket med vanskelighetsgrad (`grade`), og en dør er bare data: navn, grad, etasjer og sjef. En ny dør er en linje i `doorDefs()` i `Data.cpp`, og en plass i `buildHub()`.
- En ny dør åpnes når sjefen bak den forrige er slått. Kommer: den siste døren blir endeløs, og vanskeligere dører får nye fiender og regler, ikke bare mer liv.

### Statistikk på tvers av alle runder
- Telles allerede: fiender drept per type, sverdslag, piler, kuler, dash, skritt, skade gjort og tatt, sjeler, nøkler, lys, fiender dyttet utfor, dødsårsaker, tid, runder og seire per klasse.
- Kommer: sjeler brukt, sjefer felt per dør, lengste rekke uten skade og raskeste runde.
- Vises som en vegg med tall i den trygge etasjen. Kan bli Steam-prestasjoner senere.

## 4. Skill-tre og abilities

- Sjeler samles i rundene, beholdes når du dør, og brukes ved alteret. Mestere (gullkant) gir tre, sjefene 12 og 25. «Forget all» gir alle sjelene tilbake.
- Fire grener med fem ferdigheter: Vigor (overleve), Wrath (slå hardere), Spirit (magi for alle) og Shadow (fart og kast). Alle helter deler treet, så blandingen blir din egen klasse. Alt står i `Data.cpp`.
- Kommer: aktive abilities på egne taster, og grener som bare finnes for én helt.

## 5. Mer variasjon
- Flere romtyper, planløsninger og spesialrom.
- Necromancer som fjerde klasse.
- Biomer per etasje, historie og musikk.
- Innstillinger for skjerm og taster (lydstyrke er på plass).

## 6. Steam
- Butikkside tidlig, så folk kan ønskeliste spillet. Deretter demo, testing på ulike PC-er og lansering.
