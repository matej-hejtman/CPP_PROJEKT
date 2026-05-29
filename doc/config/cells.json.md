# cells.json - Preset: Buňky a tkaniny

## Přehled
Preset demonstrující vytváření **buňkovitých struktur** - organické chování podobné biologickým buňkám nebo tkáním.

---

## Charakteristika

- **2 druhy částic** - dvě "tkáně" které se formují
- **Atraktivní interakce** - částice se sdružují
- **Střední velikost** - 50,000 částic
- **Organické struktury** - růstící patterns

---

## Typický obsah

```json
{
  "windowWidth": 1600,
  "windowHeight": 900,
  "particleCount": 50000,
  "speciesCount": 2,
  "worldRadius": 60.0,
  "forceScale": 12.0,
  "damping": 0.98,
  "interactions": [
    // self-attraction (0) a (1)
    // cross-attraction
  ]
}
```

---

## Chování

1. **Fáze 1 (0-5s):** Částice se rozprostírají náhodně
2. **Fáze 2 (5-15s):** Začínají se seskupovat
3. **Fáze 3 (15+s):** Stabilní buňkovité struktury

---

## Vizuální efekt

```
Výsledek: Různobarevné "bubliny" - tkáně
         které se pohybují a deformují
```

---

## Jak experimentovat

### Zvýšit agilitu
```json
"forceScale": 20.0    // Víc síly = dynamičtější
```

### Pevnější struktury
```json
"forceScale": 5.0     // Méně síly = klidnější
```

### Více druhů
```json
"speciesCount": 4     // Více barev, složitější patterns
```
