# 3D Particle Life - KOMPLETNÍ MANUÁL & DOKUMENTACE

**Verze:** 1.0  
**Aktualizováno:** 29.5.2026  
**Obsah:** Úplný průvodce - od instalace až po pokročilé nastavení

---

# 📋 OBSAH

1. [Co je 3D Particle Life](#co-je-3d-particle-life)
2. [Instalace a Setup](#instalace-a-setup)
3. [Spuštění Aplikace](#spuštění-aplikace)
4. [Ovládání v Aplikaci](#ovládání-v-aplikaci)
5. [Presets a Konfigurace](#presets-a-konfigurace)
6. [Vytváření Vlastního Presetu](#vytváření-vlastního-presetu)
7. [Vysvětlení Všech Nastavení](#vysvětlení-všech-nastavení)
8. [Architektura Projektu](#architektura-projektu)
9. [Fyzika a Algoritmy](#fyzika-a-algoritmy)
10. [Optimalizace a Performance](#optimalizace-a-performance)
11. [Troubleshooting](#troubleshooting)
12. [FAQ](#faq)

---

## Co je 3D Particle Life

**3D Particle Life** je GPU-akcelerovaná simulace **emergentního chování částic**.

Základní idea:
- Máš N částic (up to 100,000+)
- Každá částice má typ (druh)
- Částice silami interagují (přitahují/odpuzují)
- Z jednoduchých pravidel vznikají složité **organické struktury**

**Příklady vzorů:**
- **Cells**: Buňkovité struktury jako skutečné tkáně
- **Galaxy**: Spirální formace jako galaxie
- **Slime**: Sítě podobné plísním

Všechno se děje na **GPU** (Compute Shader) - 100× rychlejší než CPU.

---

## Instalace a Setup

### Předpoklady

```
OS:       Linux / Windows / macOS
GPU:      OpenGL 4.3 kompatibilní
Compiler: C++17 (g++, clang, MSVC)
Build:    CMake 3.10+
```

### Krok 1: Klonuj projekt

```bash
git clone https://github.com/matej-hejtman/CPP_PROJEKT
cd 3DParticleLife-main
```

### Krok 2: Příprava závislostí

```bash
# Linux (Ubuntu/Debian)
sudo apt-get install libglfw3-dev libglew-dev

# macOS (Homebrew)
brew install glfw3 glew

# Windows
# Stáhni prebuilt binaries pro GLFW a GLEW
```

### Krok 3: Build

```bash
mkdir build
cd build
cmake ..
make -j$(nproc)
```

### Krok 4: Ověření

```bash
ls -la bin/ParticleLife
# Měl by existovat executable
```

---

## Spuštění Aplikace

### Spuštění s výchozím presem

```bash
./bin/ParticleLife
```

Aplikace se otevře s **default.json** - 100k částic, 8 druhů, všechny efekty.

### Spuštění s konkrétním presem

```bash
./bin/ParticleLife config/cells.json
./bin/ParticleLife config/galaxy.json
./bin/ParticleLife config/slime.json
```

### Spuštění s vlastní konfigurací

```bash
./bin/ParticleLife my_custom_preset.json
```

(Viz sekce "Vytváření Vlastního Presetu")

---

## Ovládání v Aplikaci

### Klávesnice

| Klávesa | Funkce |
|---------|--------|
| **W/A/S/D** | Pohyb kamery (dopředu/doleva/dozadu/doprava) |
| **SPACE** | Nahoru |
| **CTRL** | Dolů |
| **Mouse Move** | Rotace kamery (pohled) |
| **ESC** | Zavření aplikace |

### Myš

| Akce | Efekt |
|------|-------|
| **Pohyb myši** | Otáčení kamery (yaw/pitch) |
| **Scroll UP** | Přiblížit (zoom in) |
| **Scroll DOWN** | Oddálit (zoom out) |

### ImGui Menu (pravý panel)

Všechna nastavení jsou v **real-time ImGui** panelu na pravé straně:

```
┌─────────────────────┐
│  Simulation         │
│  ┌───────────────┐  │
│  │ Mode          │  │ (Play/Pause)
│  │ Reset         │  │
│  │ Speed: 1.0x   │  │
│  └───────────────┘  │
│                     │
│  Rendering          │
│  ┌───────────────┐  │
│  │ Bloom         │  │ (On/Off)
│  │ Trail         │  │ (On/Off)
│  │ Particle Size │  │
│  └───────────────┘  │
│                     │
│  Config             │
│  ┌───────────────┐  │
│  │ Load Config   │  │
│  │ Save Config   │  │
│  └───────────────┘  │
└─────────────────────┘
```

### Interakce s ImGui

- **Klik** na tlačítko = akce
- **Drag slider** = změna hodnoty
- **Checkbox** = toggle (zapnout/vypnout)
- **Textbox** = zadej text

---

## Presets a Konfigurace

### Standardní Presety

Všechny presety jsou v `config/` adresáři.

#### 1. **default.json** - Vyvážená simulace

```
Částic:       100,000
Druhy:        8
Světa:        70 jednotek
Síla:         15.0
Tlumení:      0.98
Efekty:       Bloom + Trail
```

Ideální pro zjištění jak věci fungují.

#### 2. **cells.json** - Buňky a tkaniny

```
Částic:       50,000
Druhy:        2
Síla:         12.0
Efekt:        Organické bubliny
```

Vidíš jak se částice seskupují do struktur.

#### 3. **galaxy.json** - Galaxie

```
Částic:       100,000
Druhy:        4
Světa:        100.0 (VĚTŠÍ!)
Síla:         25.0 (SILNĚJŠÍ!)
Efekt:        Spirální vírky
```

Gravitační chování - vše se táhne k centru.

#### 4. **slime.json** - Slizovací plísně

```
Částic:       75,000
Druhy:        3
Síla:         18.0
Efekt:        Organické sítě
```

Smíšené atraktivní i odpudivé síly → zajímavé vzory.

### Jak Přepínat Presety

**Metoda 1: Command line**
```bash
./bin/ParticleLife config/galaxy.json
```

**Metoda 2: V aplikaci (ImGui)**
1. Klikni na "Load Config"
2. Vyber soubor z dialogu
3. Konfigurace se znovu načte

**Metoda 3: Ruční editace**
1. Otevři `config/default.json` v editoru
2. Změň parametry
3. Ulož
4. Reloaduj v aplikaci

---

## Vytváření Vlastního Presetu

### Krok 1: Duplikuj Existující Preset

```bash
cp config/default.json config/my_experiment.json
```

### Krok 2: Edituj v Textovém Editoru

Otevři `config/my_experiment.json`:

```json
{
  "windowWidth": 1600,
  "windowHeight": 900,
  "particleCount": 100000,
  "speciesCount": 8,
  "worldRadius": 70.0,
  "forceScale": 15.0,
  "damping": 0.98,
  "vignette": true,
  "chromaticAberration": false,
  "bloomEnabled": true,
  "trailEnabled": true,
  "interactions": [
    // 8x8 matice - vysvětleno dole
  ]
}
```

### Krok 3: Vysvětlení Klíčových Parametrů

#### `particleCount`
```json
"particleCount": 100000  // Kolik částic?
```
- Vyšší = složitější vzory, pomalejší
- Doporučeno: 10,000 - 1,000,000
- Pro laptop: max 100,000

#### `speciesCount`
```json
"speciesCount": 8  // Kolik druhů/barev?
```
- Každý druh má svou barvu
- Interakce mezi druhy → zajímavost
- Doporučeno: 2-16

#### `worldRadius`
```json
"worldRadius": 70.0  // Jak velký prostor?
```
- Menší = těsnější struktury
- Větší = volnější, rozprostřeněji
- Doporučeno: 30-150

#### `forceScale`
```json
"forceScale": 15.0  // Jak silné síly?
```
- Nižší (5.0) = klidné, pomalé
- Vyšší (40.0) = dynamické, chaotické
- Doporučeno: 5-50

#### `damping`
```json
"damping": 0.98  // Jak moc zpomalit pohyb?
```
- 0.90 = více tlumení (hmotný pocit)
- 0.99 = méně tlumení (lehký)
- Musí být: 0.5 - 0.999

#### `interactions`
```json
"interactions": [
  [0.5, -0.3, ...],  // Druh 0 na 0,1,2,...
  [...],             // Druh 1 na 0,1,2,...
  ...
]
```

Matice 8×8 - каждá buňka = síla interakce:
- **Kladná** (0.5) = přitahuje
- **Záporná** (-0.3) = odpuzuje
- **Nula** (0.0) = bez interakce

**Příklad:**
```
interactions[0][0] = 0.2  // Typ 0 sám sebe přitahuje mírně
interactions[0][1] = -0.5 // Typ 0 odpuzuje Typ 1
interactions[1][0] = 0.8  // Typ 1 přitahuje Typ 0 silně
```

### Krok 4: Speciální Efekty

```json
"bloomEnabled": true,      // Svícení jasných pixelů
"trailEnabled": true,      // Stopy pohybu
"vignette": true,          // Ztmavení okrajů
"chromaticAberration": false  // Rozpad barev (retro efekt)
```

### Krok 5: Spuštění Vlastního Presetu

```bash
./bin/ParticleLife config/my_experiment.json
```

Pokud se nepodaří načíst:
- Zkontroluj JSON syntax (musí být validní!)
- Podívej se do konzole na chybu
- Viz oddíl "Troubleshooting"

---

## Vysvětlení Všech Nastavení

### Geometrie & Prostor

| Nastavení | Rozsah | Efekt |
|-----------|--------|-------|
| `windowWidth` | 800-4000 | Šířka okna |
| `windowHeight` | 600-2400 | Výška okna |
| `worldRadius` | 10-200 | Velikost simulačního světa |

### Fyzika Částic

| Nastavení | Rozsah | Efekt |
|-----------|--------|-------|
| `particleCount` | 100-1,000,000 | Počet částic |
| `speciesCount` | 1-16 | Druhy (barvy) |
| `forceScale` | 1-100 | Síla interakcí |
| `damping` | 0.5-0.999 | Tlumení pohybu |

### GPU Optimalizace

| Nastavení | Popis |
|-----------|-------|
| `gridResolution` | Prostorová mřížka (64-256) |
| `usePerSpeciesRadius` | Každý druh jiný dosah (true/false) |
| `useLeapfrog` | Vyšší přesnost (true/false) |
| `usePressure` | Fluidní dynamika (true/false) |

### Rendering & Efekty

| Nastavení | Efekt |
|-----------|-------|
| `bloomEnabled` | Rozmazaný lesk |
| `bloomThreshold` | Od kolika jasnosti se svítí |
| `bloomStrength` | Intenzita svícení |
| `trailEnabled` | Stopy za částicemi |
| `trailDecay` | Jak rychle zmizí stopy |
| `vignette` | Ztmavení okrajů |
| `chromaticAberration` | Rozpad RGB |

### Animace & Čas

| Nastavění | Efekt |
|-----------|-------|
| `simulationSpeed` | Rychlost fyziky (0.1x - 5.0x) |
| `animationEnabled` | Čas-závislé síly |

---

## Architektura Projektu

```
┌────────────────────────────────────────────┐
│           APLIKACE (App.cpp)               │
│  - GLFW okno, ImGui, event loop            │
└────────────────┬──────────────────────────┘
                 │
┌────────────────▼──────────────────────────┐
│         SIMULACE (Simulation.cpp)          │
│  - GPU compute shaders                     │
│  - Prostorová mřížka (grid)               │
│  - Double buffering                        │
└────────────────┬──────────────────────────┘
                 │
         ┌───────┴────────┐
         │                │
    ┌────▼─────┐    ┌────▼─────┐
    │ Compute  │    │ Graphics │
    │ Shaders  │    │ Shaders  │
    │          │    │          │
    │Simulate  │    │Particles │
    │Build Grid│    │Bloom     │
    │Trails    │    │Vignette  │
    └──────────┘    └──────────┘
         │                │
         └────────┬───────┘
                  │
         ┌────────▼────────┐
         │  GPU Buffers    │
         │  - Particles    │
         │  - Grid         │
         │  - Textures     │
         └─────────────────┘
```

### Hlavní Třídy

**App**
- GLFW okno, input handling
- ImGui UI
- Main loop

**Simulation**
- GPU pipeline orchestration
- Compute shader dispatch
- Buffer management

**Camera**
- 3D view matrix
- Pohyb a rotace

**Config**
- JSON load/save
- Validace parametrů

**GlBuffer**
- GPU memory allocation
- SSBO, texture handling

**ShaderProgram**
- Shader compilation
- Program linking
- Uniform management

**Math**
- Vector/matrix operations
- Transformace

---

## Fyzika a Algoritmy

### Základní Fyzika

Každá částice má:
```
Position: vec3 (xyz)
Velocity: vec3 (dx, dy, dz)
Type:     int (0-15)
Mass:     implied (normálně 1.0)
```

Každý frame (Compute Shader):

1. **Hledání sousedů (Build Grid)**
   ```
   Normalizuj pozici na [0,1]
   Linearizuj na 1D grid index
   Ulož odkaz v linked listu
   → O(n) místo O(n²)
   ```

2. **Výpočet Sil**
   ```
   Pro každou částici:
     Pro každého souseda v grid:
       Vzdálenost = |particle - neighbor|
       Síla = interactions[type_i][type_j]
       Síla *= kernel(distance)  // Smooth falloff
       Aplikuj sílu
   ```

3. **Integrace (Leapfrog)**
   ```
   velocity = (velocity + force * dt) * damping
   position += velocity * dt
   ```

4. **Boundary (Wrap vs Bounded)**
   ```
   Wrap:     if (x > radius) x -= 2*radius
   Bounded:  clamp(x, -radius, radius)
   ```

### Spatial Grid (Mřížka)

Grid **výrazně zrychluje** nalezení sousedů.

**Bez gridu (O(n²)):**
```cpp
for (int i = 0; i < n; i++)
  for (int j = 0; j < n; j++)  // 10B * 10B = 100B operací!
    distance = length(pos[i] - pos[j]);
```

**S gridem (O(n)):**
```cpp
for (int i = 0; i < n; i++) {
  gridCell = hashPosition(pos[i]);
  // Jenom 27 buněk kolem - max ~27*C částic
  for (int neighbor : grid[gridCell])  // 27*C << 10B
    distance = length(pos[i] - pos[neighbor]);
}
```

**Výsledek:** 100,000 částic:
- Bez gridu: **10 miliard** operací/frame
- S gridem: **~2.7 miliony** operací/frame
- **Speedup: 3,700×**

### Double Buffering

GPU race condition problém:
```
Frame N:   Read buffer_A, Write buffer_B
Frame N+1: Read buffer_B, Write buffer_A
           (ne Read buffer_A!)
```

Tím se vyhneš čtení částečně-zapsaných dat.

---

## Optimalizace a Performance

### Cílové Výkony

Na **RTX 4090** (high-end GPU):

| Konfigurace | FPS | Čas GPU |
|------------|-----|---------|
| 10k částic | 60+ | <1ms |
| 50k částic | 60+ | 5-8ms |
| 100k částic | 60 | 15-20ms |
| 500k částic | 15-20 | 50ms+ |

### Jak Optimalizovat

#### Pokud máš **nízký FPS** (< 30):

1. **Snižuj počet částic**
   ```json
   "particleCount": 50000  // místo 100000
   ```

2. **Snižuj gridResolution**
   ```json
   "gridResolution": 32  // místo 64
   ```

3. **Vypni bloomu**
   ```json
   "bloomEnabled": false
   ```

4. **Snižuj speciesCount**
   ```json
   "speciesCount": 4  // místo 8
   ```

#### Pokud máš **vysoký FPS** (> 120):

1. **Zvyš particleCount**
   ```json
   "particleCount": 250000
   ```

2. **Zvyš forceScale pro dinamičnost**
   ```json
   "forceScale": 30.0
   ```

3. **Zapni všechny efekty**
   ```json
   "bloomEnabled": true,
   "trailEnabled": true,
   "vignette": true
   ```

### GPU vs CPU

- **Compute Shader** (GPU): 100× rychlejší
- **Rendering** (GPU): 50× rychlejší

Důvod: GPU má tisíce jader, CPU max 64.

---

## Troubleshooting

### Aplikace se nespustí

**Chyba: `GLFW_NOT_INITIALIZED`**
```
Problém:  GLFW se nepodařil inicializovat
Řešení:   1. Zkontroluj grafickou kartu
          2. Aktualizuj ovladače GPU
          3. Zkus Linux (lepší OpenGL support)
```

**Chyba: `Shader compilation failed`**
```
Problém:  Shader se nekompiloval
Řešení:   1. Zkontroluj verzi OpenGL (4.3+)
          2. Podívej se do stderr na chybu
          3. Zkontroluj paths ke shader souborům
```

### Aplikace je pomalá

**Pokud FPS < 30:**
1. Snižuj `particleCount`
2. Vypni efekty (bloom, trail)
3. Aktualizuj GPU ovladače

**Pokud se GPU přehřívá:**
1. Sniž `particleCount`
2. Zvyš `damping`
3. Sniž `windowWidth/Height`

### JSON config se nenačte

**Chyba: `Cannot parse JSON`**
```json
{
  "particleCount": 100000  // ✓ Správně
  "speciesCount": 8,       // ✓ Čárka na konci řádku
}  // ✗ CHYBA: poslední řádka sem nesmí mít čárku!
```

**Oprava:**
```json
{
  "particleCount": 100000,
  "speciesCount": 8  // ✓ Žádná čárka na konci!
}
```

### Vzory nejsou zajímavé

**Problém: Všechny částice se jen rozprostirají**

Řešení:
```json
// Zvyš atraktivní interakce
"interactions": [
  [0.5, 0.3, ...],  // ← Zvýšit kladné hodnoty
  [0.3, 0.5, ...],
  ...
]
```

**Problém: Vše se shlukuje do jedné koule**

Řešení:
```json
// Přidej repulzi (záporné hodnoty)
"interactions": [
  [0.1, -0.3, ...],  // ← Přidat záporné
  [-0.3, 0.1, ...],
  ...
]
```

---

## FAQ

### P: Kolik CPU potřebuji?
**O:** Fyzika běží na GPU. CPU jen koordinuje. Postačí i starší procesor.

### P: Jaký GPU?
**O:** OpenGL 4.3+. Ideálně:
- RTX 4090: 100k+ částic @ 60 FPS
- RTX 3080: 80k částic @ 60 FPS
- RTX 2070: 50k částic @ 60 FPS
- Integrovaná GPU: 10k částic

### P: Jak se změní vzory?
**O:** Změň `interactions` matici:
- Kladné = atraktivní
- Záporné = odpudivé
- Kombinace = zajímavé chování

### P: Mohu mít 1 milion částic?
**O:** Teoreticky ano, prakticky:
- Paměť: ~40 MB na GPU
- Výkon: Potřebuješ RTX 4090
- Výsledek: 5-10 FPS

### P: Proč se věci zpomaluji?
**O:** Příčiny (v pořadí):
1. Moc částic
2. Moc druhů
3. Bloom efekt
4. Nový shader

### P: Jak se vrátit k výchozímu?
**O:**
```bash
./bin/ParticleLife config/default.json
```

### P: Mohu to spustit bez okna?
**O:** Ne - aplikace potřebuje OpenGL kontext (okno).

### P: Mohu si stáhnout a změnit kód?
**O:** Ano! Projekt je open-source.
```bash
git clone https://github.com/matej-hejtman/CPP_PROJEKT
# Měj se na vodu...
```

### P: Jaké je to UI?
**O:** ImGui - c++ UI framework, můžeš měnit všechno za chodu (real-time).

### P: Jak se jmenují barevné skupiny?
**O:** Každá skupina = "Species" (druh). Nemají jména, jen čísla 0-15.

### P: Proč je to **3D**?
**O:** Částice se pohybují v 3D prostoru, ale právě sleduješ z kamer úhlu.

---

## Cheat Sheet

### Nejlepší Kombinace

**Za atraktivními vzory:**
```json
{
  "particleCount": 100000,
  "speciesCount": 4,
  "forceScale": 20.0,
  "damping": 0.97,
  "bloomEnabled": true,
  "trailEnabled": true
}
```

**Za chaosem (psychedelické):**
```json
{
  "particleCount": 50000,
  "speciesCount": 8,
  "forceScale": 50.0,
  "damping": 0.85
}
```

**Za klidem (meditativní):**
```json
{
  "particleCount": 20000,
  "speciesCount": 2,
  "forceScale": 5.0,
  "damping": 0.99,
  "bloomEnabled": true
}
```

---

## Detailní Nastavení pro Advanced Uživatele

### Shader Varianty

V `config.json`:
```json
{
  "useLeapfrog": true,        // Vyšší přesnost
  "usePerSpeciesRadius": true, // Různé dosáhy
  "usePressure": true         // Fluidní síly
}
```

Kombinace 2³ = 8 variant shaderů.

### Interakční Matice - Pokročilé

Vzor **Concentric Rings** (soustředné kruhy):

```json
"interactions": [
  [ 0.5, -0.1],  // Typ 0: přitahuje sám sebe, odpuzuje Typ 1
  [-0.1,  0.5]   // Typ 1: odpuzuje Typ 0, přitahuje sám sebe
]
```

Vzor **Predator-Prey** (dravec-kořist):

```json
"interactions": [
  [ 0.2, -0.8],  // Typ 0: slabě sám sebe, silně odpuzuje Typ 1
  [ 0.8, -0.2]   // Typ 1: silně přitahuje Typ 0
]
```

---

## Závěrečné Tipy

1. **Experimentuj!** Není to těžké - jenom měňuj JSON a vidíš změnu.

2. **Začni od presetu** - nepiš vše od nuly.

3. **Malé změny dávají velké efekty** - např. změna damping z 0.98 na 0.95 je VELKÝ rozdíl.

4. **Monitoruj FPS** - v ImGui vidíš jak si stojí.

5. **Učiň si zálohu** - pokud se ti líbí vzor, zkopíruj si config.

---

## Kontakt & Support

- **Repository:** https://github.com/matej-hejtman/CPP_PROJEKT
- **Issues:** Hlásit na GitHub
- **Dokumentace:** Tady v `/doc/`

---

**Užij si 3D Particle Life! 🎉**

---

*Verze 1.0 - Květen 2026*  
*Dokumentace vytvořena s láskou 💙*

