# galaxy.json - Preset: Galaxie

## Přehled
Preset demonstrující **gravitační shlukování** - částice se formují do spirální struktury jako galaxie.

---

## Charakteristika

- **Velký prostor** - větší worldRadius
- **Silné přitahování** - gravity-like efekt
- **Mnoho částic** - 100,000+
- **Spirální formace** - beautiful patterns

---

## Typický obsah

```json
{
  "particleCount": 100000,
  "speciesCount": 4,
  "worldRadius": 100.0,
  "forceScale": 25.0,
  "damping": 0.99,
  "interactions": [
    // Všechny atraktivní (přitahují si)
    // Málo self-repulsion
  ]
}
```

---

## Chování

1. **Start:** Náhodné rozptýlení v celém prostoru
2. **Gravitace:** Seskupování do centra
3. **Rotace:** Spirální vírka
4. **Stabilita:** Dlouhodobá struktura

---

## Fyzika

```
Všechny částice se přitahují
→ Gravitační síla je inverze vzdálenosti
→ Tvary se dynamicky mění
→ Spirály a orbity se formují
```

---

## Tipů

### Více spin
```json
"forceScale": 35.0    // Vyšší síla = více rotace
```

### Měkčí hvězdy
```json
"damping": 0.985      // Nižší damping = volnější pohyb
```

### Více detailů
```json
"speciesCount": 8     // Více barev = lépe vidět struktura
```
