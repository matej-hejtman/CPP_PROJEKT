# slime.json - Preset: Slizovací plísně

## Přehled
Preset demonstrující **organické síťové struktury** podobné **slizovacím plísním** (slime molds).

Slizovací plísně jsou living organisms které se chují podle fascinujících principů:
- Jednotlivé buňky se chují jednoduše
- Kolektivně vytváří inteligentní struktury
- Hledají optimální cesty bez mozku

---

## Charakteristika

- **Speciální interakční matice** - atraktivní i odpudivé síly
- **Středně Dynamické** - pomalý, pozoruhodný vývoj
- **Vláknité struktury** - sítě a vlákna
- **Organické chování** - připomíná skutečný живот

---

## Typický obsah

```json
{
  "particleCount": 75000,
  "speciesCount": 3,
  "worldRadius": 50.0,
  "forceScale": 18.0,
  "damping": 0.97,
  "interactions": [
    // Mix atraktivní a odpudivé
    // Specifická matice pro "slime behavior"
  ],
  "minRadius": 0.5,
  "maxRadius": 2.5
}
```

---

## Chování

1. **Explorační fáze:** Částice se rozprostírají
2. **Signalizace:** Hledají optimální cesty
3. **Agregace:** Formují se vlákna
4. **Konsolidace:** Stabilní síťová struktura

---

## Vizuální efekt

```
Výsledek: Organické, živoucí-vypadající sítě
         Podobné korálům, houbám nebo myceliu
```

---

## Biologická inspirace

Ve skutečné přírodě slizovací plísně:
- Nejsou živočichy ani rostlinami
- Bez nervové soustavy
- Přesto řeší Optimální problémy
- Zde simulujeme jejich principy

---

## Experimenty

### Toxické interakce (repulze)
```json
"interactions": [silné odpuzování]
// Rezultat: rozpouzené struktvry, méně vazeb
```

### Kooperativní (přitahování)
```json
"interactions": [silné přitahování]
// Rezultat: husté clumpy struktury
```

### Pesticidy (damping)
```json
"damping": 0.95      // Vyšší tlumení = méně pohybu
```

---

## Pokročilé nastavení

### Per-species chování
```json
"usePerSpeciesRadius": true
// Každý druh má své poloměry
```

### Tlak mezi částicemi
```json
"pressureStrength": 0.05
// Fluidní dynamika efekt
```
