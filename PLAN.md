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
Besluttet av Mathias: når en runde er over, våkner helten i en trygg etasje i bunnen av tårnet, ikke i hovedmenyen.
- Rommet har døren inn i tårnet, klassevalg og plass til skill-treet. «Try again» går rett inn igjen.
- **Første dør: en tutorial-bane** med noen få, enkle etasjer. Senere åpnes flere dører til vanskeligere baner.
- Rom, fiender og etasjer merkes med vanskelighetsgrad, og en dør er bare data: navn, grad, etasjer og sjef. Da kan nye dører legges til uten omskriving.
- En ny dør åpnes når sjefen bak den forrige er slått. Den siste døren er endeløs. Vanskeligere dører får nye fiender og regler, ikke bare mer liv.

### Statistikk på tvers av alle runder
- Telles allerede: fiender drept per type, sverdslag, piler, kuler, dash, skritt, skade gjort og tatt, sjeler, nøkler, lys, fiender dyttet utfor, dødsårsaker, tid, runder og seire per klasse.
- Kommer: gull tjent og brukt, sjefer felt per dør, lengste rekke uten skade og raskeste runde.
- Vises som en vegg med tall i den trygge etasjen. Kan bli Steam-prestasjoner senere.

## 4. Skill-tre og abilities
- Én gren per klasse og én felles. Det betales med gull (Gold) fra rundene, og ligger i den trygge etasjen.
- Det låser opp nye angrep og valg, ikke bare mer skade. Hvert valg skal kunne merkes i spillestilen.
- UI: evner får plass ved siden av livet nede til venstre, og treet får sin egen side med samme enkle liste.
- Senere: bland grener og lag din egen klasse.
- Et hvilerom etter hver sjef, med en kraft som varer ut runden.

## 5. Mer variasjon
- Flere romtyper, planløsninger og spesialrom.
- Necromancer som fjerde klasse.
- Biomer per etasje, historie og musikk.
- Innstillinger for lydstyrke, skjerm og taster.

## 6. Steam
- Butikkside tidlig, så folk kan ønskeliste spillet. Deretter demo, testing på ulike PC-er og lansering.
