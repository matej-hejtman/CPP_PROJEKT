# Config Presets - Různé konfigurace

## Přehled
Projekt obsahuje několik presetů (přednastavení) simulace, které demonstrují různé chování.

---

## cells.json - Buňky a tkaniny

```json
{
  "speciesCount": 2,
  "particleCount": 50000,
  "interactions": [
    // interactions[0] = druh 0→0 (self)
    // interactions[1] = druh 0→1 (cross)
    // interactions[4] = druh 1→0
    // interactions[5] = druh 1→1
  ]
}
```

**Chování:** Dvě barvy částic se seskupují do "tkání" jako biologické buňky.

---

## galaxy.json - Galaxie

Zvýšená:
- `worldRadius`: větší prostor
- `forceScale`: silnější gravitace
- `damping`: 0.99 (delší "memory" částic)

**Chování:** Částice se seskupují do spirální struktury jako galaxie.

---

## slime.json - Slizovací plísně

Specifická interakční matice s:
- Atraktivními silami (0.5 až 0.8)
- Podobné chování jako slizovací plísně
- Organické růstící struktury

**Chování:** Vláknité, organické sítě.

---

## Jak vytvořit vlastní preset

1. Zkopíruj `default.json`:
   ```bash
   cp config/default.json config/mypreset.json
   ```

2. Edituj parametry v textu editoru

3. V aplikaci:
   - Combo box "Preset" → mypreset
   - Nebo načti pomocí funkcí z Config.cpp

4. Experimentuj a ulož

---

## Zajímavé kombinace

### Chaotické chování
```json
"forceScale": 50.0,
"damping": 0.95,
"interactions": [random -1 až 1]
```

### Stálé struktury
```json
"forceScale": 5.0,
"damping": 0.99,
"interactions": [specific pattern - všechny atraktivní]
```

### Fluidní dynamika
```json
"pressureStrength": 0.1,
"damping": 0.95,
"interactions": [mixed]
```

---

## Klávesy pro experimenty

V aplikaci:
- **R** - Randomize interactions (nový random preset)
- **HOME** - Reset simulace s aktuálním prestem
- **SPACE** - Pause/unpause

---

## Ulož svůj experiment

V UI:
1. Název pod "Save Preset"
2. Klikni "Save"
3. Uloženo v `config/<jméno>.json`

Nebo programově:
```cpp
saveConfig(config, "config/myexperiment.json");
```

---

## Tipů pro zajímavé pattery

1. **Jitter interactions:** Přidej malý random noise
2. **Time-varying:** Použij animované křivky (v UI edituj body)
3. **Per-species radius:** Zkus různé poloměry na druh
4. **Pressure:** Aktivuj pro tekutinové efekty
5. **Combo efekty:** Bloom + trail + vignette = umělecký efekt
