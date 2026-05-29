# Simulation.hpp - Jádro fyzikální simulace

## Přehled
Třída `Simulation` je **komplexní engine** pro simulaci částic. Spravuje:
- Fyziku (síly, pohyb) na GPU compute shaderech
- Vykreslování částic
- Post-processing efekty (bloom, trail, vignette)
- Prostorové hledání sousedů (spatial hashing grid)

---

## Třída Simulation

### Konstruktor
```cpp
Simulation(const Config& config, const std::filesystem::path& shaderDir);
```
- Načte shadery z `shaderDir`
- Alokuje GPU buffery pro částice
- Inicializuje FBO pro post-processing

### Destruktor
```cpp
~Simulation();
```
- Uvolní všechny GPU zdroje korektně

---

## Veřejné metody

### `void reset(const Config& config)`
Resetuje simulaci na nový počáteční stav
- Vygeneruje random pozice a velocitu
- Nastaví species podle config

### `void markInteractionsDirty()`
Signalizuje, že matice interakcí se změnila
- Vynutí reupload do GPU na příštím update

### `void markSpeciesStyleDirty()`
Signalizuje, že barvy nebo viditelnost se změnily

### `void update(float dt, const Config& config)`
Aktualizuje fyziku pro jeden frame
- Spustí compute shaders pro simulaci
- Implementuje fixed timestep s akumulátorem
- Limituje max počet kroků

### `void render(const float* viewProjection, const Config& config, int width, int height)`
Vykreslí částice a post-processing
- Renderuje částice do textury (s trail FBO)
- Spustí bloom efekt
- Aplikuje post-processing

### `void randomize(Config& config)`
Vygeneruje random interakční matici

### `void clearAccelerations()`
Vynuluje všechny akcelerace (reset pro nový frame)

### `[[nodiscard]] std::vector<float> particleData() const`
Stáhne data všech částic z GPU
- Vrátí vector pozic a velocit (CPU kopie)

### `void restoreParticleData(const Config& config, const std::vector<float>& particleData)`
Nahraje data částic (obnovení z session)

### `[[nodiscard]] float lastGpuMilliseconds() const`
Vrátí čas GPU šifrování z posledního framu

---

## Privátní struktura Particle

```cpp
struct Particle {
    float px, py, pz;    // Pozice
    float type;          // Index druhu (0-15)
    float vx, vy, vz;    // Rychlost
    float pad;           // Padding pro alignment
};  // Celkem 32 bytů
```

---

## Privátní Uniform struktury

Cachují lokace uniformů pro rychlejší přístup:

```cpp
struct BuildGridUniforms { ... }     // pro build_grid.comp
struct ClearTouchedUniforms { ... }  // pro clear_touched_cells.comp
struct SimUniforms { ... }           // pro simulate_*.comp
struct RenderUniforms { ... }        // pro particles.vert/frag
struct TrailUniforms { ... }         // pro trail_blit.frag
struct BloomUniforms { ... }         // pro bloom_*.frag
struct PostProcessUniforms { ... }   // pro post-processing
```

---

## Privátní GPU buffery

```cpp
std::array<GlBuffer, 2> m_positionTypes;    // Double-buffer pozice+druh
std::array<GlBuffer, 2> m_velocities;       // Double-buffer velocita
std::array<GlBuffer, 2> m_accelerations;    // Double-buffer akcelerace
GlBuffer m_cellHeads;                       // Spatial grid heads
GlBuffer m_particleNext;                    // Linked list next pointers
GlBuffer m_touchedCells;                    // Které buňky were modified
GlBuffer m_touchedCount;                    // Počet modif buněk
GlBuffer m_interactions;                    // Interakční matice
GlBuffer m_speciesStyle;                    // Barvy a viditelnost druhů
```

---

## Privátní shader programy

```cpp
ShaderProgram m_buildGrid;                  // Spatial grid construction
ShaderProgram m_clearTouchedCells;          // Clear touched flag buffer
std::array<ShaderProgram, 8> m_simulateBounded;  // Sim se 8 variantami
std::array<ShaderProgram, 8> m_simulateWrap;    // Wrap world varianty
ShaderProgram m_render;                     // Vykreslení částic
ShaderProgram m_trailBlit;                  // Trail visualization
ShaderProgram m_trailFade;                  // Trail fade efekt
ShaderProgram m_bloomExtract;               // Bloom extraction
ShaderProgram m_bloomBlur;                  // Bloom blur
ShaderProgram m_bloomComposite;             // Bloom composite
```

---

## Privátní metody

### `void uploadInteractions(const Config& config)`
Nahraje interakční matici na GPU

### `void uploadSpeciesStyle(const Config& config)`
Nahraje barvy a viditelnost na GPU

### `void createTimer()`
Inicializuje GPU timer query

### `void cacheUniforms()`
Cachuje všechny uniform lokace (pro rychlost)

### `void initTrailFbo(int width, int height)`
Vytvoří FBO pro trail efekt

### `void destroyTrailFbo()`
Uvolní trail FBO

### `void initBloomFbos(int width, int height)`
Vytvoří FBO pro bloom efekt

### `void destroyBloomFbos()`
Uvolní bloom FBO

### `void drawParticles(...)`
Vykresli částice

### `GLuint renderSceneToTexture(...)`
Vrátí texturu se scénou

### `void runBloom(GLuint sceneTexture, ...)`
Spustí bloom post-processing

---

## Architektura simulace

```
GPU Buffer Layout:

m_positionTypes[0]     ← pozice a druh (current frame)
m_positionTypes[1]     ← pozice a druh (next frame - write)
m_velocities[0]        ← velocity (current)
m_velocities[1]        ← velocity (next - write)
m_accelerations[0]     ← akcelerace (current)
m_accelerations[1]     ← akcelerace (next - write)
m_cellHeads            ← grid head pointers
m_particleNext         ← linked list nexts
m_touchedCells         ← modified buňky flag
m_interactions         ← 16×16 matice sil
m_speciesStyle         ← 16 barev RGBA
```

---

## Simulační pipeline (per frame)

```
1. clearAccelerations()
   └─ Nuluj m_accelerations

2. buildGrid()
   └─ Sestav prostorový grid z pozic

3. clearTouchedCells()
   └─ Nuluj "touched" flag

4. simulate_bounded/wrap()
   └─ Compute shader:
      ├─ Najdi sousedy v gridu
      ├─ Vypočítej síly mezi sousedy
      ├─ Integruj pozici a velocitu
      └─ Ulož do double-bufferu

5. Swap buffers
   └─ m_readBuffer = 1 - m_readBuffer

6. render()
   └─ Vykresli částice (se trail FBO)
      └─ Aplikuj bloom
      └─ Aplikuj vignette/chromatická aberace
```

---

## Post-processing efekty

### Trail (zanechání stopy)
- Částice zanechávají stopu za sebou
- Fade - stopa se postupně zaniká

### Bloom (svícení)
1. Extract jasné pixely (> threshold)
2. Blur vertikálně
3. Blur horizontálně
4. Composite zpět do scény

### Vignette (otmavení okrajů)
- Tmavé kolem okrajů, jasné uprostřed
- Efekt "zaměření pohledu"

### Chromatická aberace
- Rozdělení RGB kanálů
- Sci-fi efekt

---

## Optimalizace

1. **Double buffering:** Compute shader čte z bufferu N, píše do N+1
2. **Spatial hashing:** Efektivní hledání sousedů (O(1) vs O(n²))
3. **Shader variants:** 8 variant podle nastavení (leapfrog, pressure, atd.)
4. **GPU timing:** Měření výkonu na GPU (debug)
5. **Stride rendering:** Vykreslovat jen každou N-tou částici

---

## Typické parametry

```
particleCount:       100,000 (lze až 1,000,000)
gridResolution:      64 (64³ = 262k buněk)
minRadius:           0.65
maxRadius:           3.0
damping:             0.985
forceScale:          15.0
```

---

## Paměťové nároky

```
Pozice+druh:    100k × 32 bytes = 3.2 MB
Velocita:       100k × 32 bytes = 3.2 MB
Akcelerace:     100k × 32 bytes = 3.2 MB
Grid heads:     262k × 4 bytes  = 1 MB
Particle next:  100k × 4 bytes  = 400 KB
─────────────────────────────────────
Celkem:         ~11.5 MB GPU paměti
```
