# Prøving i det ferdige spillet

Testteamet går gjennom denne listen på PC-en for hver utgave. De automatiske testene (`tests/kjor.sh`) dekker spillkjernen. Denne listen dekker det bare den pakkede utgaven kan vise.

## Før vi starter
- Mathias bruker ikke PC-en. Kommer Mathias tilbake, stopper vi.
- Start alltid med `-TowerTest`, så testene får sin egen lagring. Kopier Mathias sin `tower-save.txt` når en gammel lagring skal prøves. Originalen røres aldri.
- Noter tidsstempelet på `tower-save.txt` før og etter. Det skal være likt.
- Lukk bare vinduer vi selv har startet.

## Liste

| # | Hva | Slik prøver vi | Bestått når |
|---|---|---|---|
| 1 | Oppstart | Start den pakkede utgaven | Menyen vises, riktig versjonsnummer, ingen feil i loggen |
| 2 | Forrige utgave | Start den også | Den virker fortsatt |
| 3 | Gammel lagring | Kopi av lagringen fra forrige utgave | Sjeler, ferdigheter, dører og statistikk er like |
| 4 | Hele The First Steps | Spill de fire etasjene med tastatur og mus | Seier, og The Bell Tower låses opp i The Hearth |
| 5 | De fire nye fiendene | Ghoul, Grave Caller, Tomb Guard og Burning Skull, én om gangen | Man ser hva de gjør før de slår, og de ser riktige ut |
| 6 | Utgangen | Én av hver etasjetype | Lenkene faller, døren åpnes, helten går inn uten hakk |
| 7 | Sjefene | Key Warden og The Bell Ringer | Alle angrepene kan ses og unngås |
| 8 | Neste dør | Slå Key Warden, så The Bell Ringer | Hengelåsen faller på riktig dør |
| 9 | Fullskjerm | Alt+Enter fram og tilbake, i meny og midt i kamp | Bildet fyller skjermen, er skarpt, og musen treffer riktig |
| 10 | Bytte vindu | Alt+Tab midt i kamp | Spillet tar pause og kommer tilbake |
| 11 | Håndkontroll | Bare kontroller: meny, alter, dør, kamp, pause | Alt kan gjøres uten mus og tastatur |
| 12 | Kontroller kobles fra | Trekk den ut midt i kamp | Tastatur og mus virker med en gang |
| 13 | Lyd | Hver slider på 0 og 100, ti minutter spilling | Ingen klikk eller skarpe lyder. Om det er behagelig, må Mathias svare på |
| 14 | Ytelse | Ti minutter i The Bell Tower og en sjef | Jevn bildefart, og minnebruken vokser ikke |
| 15 | Avslutning | Lukk vinduet i menyen, i The Hearth og midt i en runde | Fremgangen er med neste gang |

Punkt 11 og 12 krever en fysisk kontroller. Finnes den ikke, står punktene som ikke prøvd.

## Resultat
Hver utgave får en kommentar i sin GitHub-sak: bestått, feilet (med saksnummer) eller **ikke prøvd**, og bilder av 1, 5, 6, 7 og 9.
