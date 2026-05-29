# Config.hpp - Konfigurace simulace

## Přehled
Soubor `Config.hpp` obsahuje všechny **konfigurovatelné parametry simulace**. Definuje:
1. `Config` - struktura všech nastavení simulace
2. `SessionState` - uložený stav simulace (config + particle data)
3. Funkce pro načítání, ukládání a manipulaci s konfigurací
4. Enum pro animační křivky

---

## Globální konstanty

```cpp
constexpr std::size_t maxSpecies = 16;                              // Maximálně 16 typů částic
constexpr std::size_t interactionMatrixSize = maxSpecies * maxSpecies;  // 16×16 = 256 interakcí
constexpr std::size_t interactionCurvePointCapacity = 16;           // Max 16 bodů na křivku
```

---

## Enum: InteractionCurveEase

```cpp
enum class InteractionCurveEase : std::uint8_t {
    Sharp = 0,        // Okamžité změny (skoky)
    Linear = 1,       // Lineární interpolace
    EaseIn = 2,       // Povolí se pomalu, pak rychle (cubic in)
    EaseOut = 3,      // Zpomalení na konci (cubic out)
    EaseInOut = 4,    // Kombinace - povolí se a zpomalí (cubic inout)
};
```

**Účel:** Definuje, jak se animují interakční síly v čase

**Příklady:**
- **Sharp:** Skoková funkce (step function)
- **Linear:** Lineární přechod (line)
- **EaseInOut:** Smooth animace na obou koncích

---

## Struktura Config

```cpp
struct Config {
    // ===== OKNO A VÝSTUP =====
    int windowWidth = 1600;         // Šířka okna v pixelech
    int windowHeight = 900;         // Výška okna v pixelech
    
    // ===== FYZIKA SIMULACE =====
    std::uint32_t particleCount = 100000;   // Počet částic (fyzických objektů)
    std::uint32_t speciesCount = 8;         // Počet druhů/typů částic
    float worldRadius = 60.0f;              // Poloměr světa (kde se částice pohybují)
    
    // ===== INTERAKČNÍ SÍLY =====
    float minRadius = 0.65f;        // Minimální vzdálenost pro interakci (kde začíná)
    float maxRadius = 3.0f;         // Maximální vzdálenost pro interakci (kde končí)
    float repulsionStrength = 1.8f; // Síla repulze na krátké vzdálenosti
    float forceScale = 15.0f;       // Globální zesílení všech sil
    
    // ===== DYNAMIKA =====
    float damping = 0.985f;         // Tlumení (součinitel 0-1, nižší = více brzdění)
    float timeScale = 1.0f;         // Urychlovací faktor (2.0 = 2× rychlejší simulace)
    float fixedTimeStep = 1.0f / 60.0f;  // Timestep pro fyziku (1/60 = 16.67ms)
    float maxFrameTime = 0.05f;     // Maximální čas jednoho frame (anti-lag)
    int maxSimulationStepsPerFrame = 3;  // Max kroků fyziky za frame
    float maxVelocity = 80.0f;      // Maximální rychlost částice
    bool enableVelocityClamp = true;  // Limitovat rychlost?
    
    // ===== VYKRESLOVÁNÍ ČÁSTIC =====
    float particleSize = 2.0f;      // Velikost vykreslovné částice (pixely)
    int renderParticleStride = 1;   // Vykresli každou N-tou částici (1 = všechny)
    float particleAlpha = 0.82f;    // Průhlednost (0-1)
    
    // ===== INICIALIZACE =====
    float initialSpeed = 0.03f;     // Počáteční rychlost nových částic
    float spawnRadiusScale = 1.0f;  // Poloměr spawnu (1.0 = world radius)
    std::uint32_t seed = 1337;      // Seed pro náhodný generátor
    
    // ===== HRANICE SVĚTA =====
    float boundaryBounce = 0.55f;   // Koeficient odskoky u hranice (0-1)
    bool wrapWorld = false;         // Wraparound okraje? (torus world)
    
    // ===== POKROČILÁ FYZIKA =====
    bool enableLeapfrog = false;    // Leapfrog integrator (přesnější)?
    bool usePerSpeciesRadius = false;  // Odlišné poloměry pro druh?
    float pressureStrength = 0.0f;  // Tlak mezi částicemi (0 = vypnuto)
    
    // ===== OPTIMALIZACE =====
    std::uint32_t gridResolution = 64;  // Velikost prostorové mřížky (64×64×64)
    int neighborReachLimit = 0;     // Limit na sousedy (0 = bez limitu)
    bool enableGpuTiming = false;   // Měření času na GPU?
    
    // ===== EFEKTY =====
    float trailDecay = 0.0f;        // Fade trail efekt (0 = vypnuto)
    float bloomStrength = 0.0f;     // Bloom (svícení) (0 = vypnuto)
    float bloomThreshold = 0.6f;    // Práh pro bloom (0-1)
    float chromaticAberration = 0.0f;  // Chromatická aberace (0 = vypnuto)
    float vignetteStrength = 0.0f;     // Vignette (otmavení okrajů) (0 = vypnuto)
    float vignetteRadius = 0.75f;      // Poloměr vignette
    
    // ===== INTERAKČNÍ MATICE =====
    std::array<float, interactionMatrixSize> interactions{};
    // interactions[i*16 + j] = síla druhu i na druh j (-1 až 1)
    // -1 = odpuzování, 0 = neutrální, +1 = přitahování
    
    std::array<float, interactionMatrixSize> interactionRadii{};
    // interactionRadii[i*16 + j] = efektivní poloměr pro tuto interakci
    
    // ===== ANIMOVANÉ KŘIVKY =====
    std::array<std::uint8_t, interactionMatrixSize> interactionCurvePointCounts{};
    // Počet bodů v interpolační křivce pro každou interakci (1-16)
    
    std::array<float, interactionMatrixSize * 16> interactionCurveTimesMs{};
    // Časy bodů křivky (ms od startu animace)
    
    std::array<float, interactionMatrixSize * 16> interactionCurveValues{};
    // Hodnoty v těchto bodech (-1 až 1)
    
    std::array<float, interactionMatrixSize> interactionCurveDurationsMs{};
    // Jak dlouho trvá jeden cyklus animace (ms)
    
    std::array<std::uint8_t, interactionMatrixSize> interactionCurveEase{};
    // Typ easingu pro každou interakci (Sharp, Linear, EaseIn, ...)
    
    // ===== BARVY A VIDITELNOST =====
    std::array<float, 64> speciesColors{};
    // 64 float hodnot = 16 barev RGBA (4 floaty na barvu)
    
    std::array<int, maxSpecies> speciesVisible{};
    // Viditelný daný druh? (1 = ano, 0 = ne)
    
    std::array<std::uint32_t, maxSpecies> speciesParticleCounts{};
    // Kolik částic je každého druhu
};
```

### Vysvetlení klíčových parametrů

#### Fyzika
- **worldRadius:** Částice se obchodí uvnitř kulové oblasti s tímto poloměrem
- **minRadius/maxRadius:** Interakce se počítá pouze mezi částicemi v tomto rozsahu
- **damping:** 0.985 znamená, že každý frame zůstane 98.5% původní rychlosti
- **forceScale:** Globální multiplikátor - zvýšením se všechny interakce zesílí

#### Optimalizace
- **gridResolution:** Prostorová mřížka pro efektivní hledání sousedů
  - 64³ = 262,144 buněk
  - Každá buňka přicházet pointers na částice
- **neighborReachLimit:** Omezení počtu sousedů k prozkoumání (0 = all)

#### Interakční matice
```
interactions[druh_A * 16 + druh_B] = síla druh_A→druh_B

Příklad:
interactions[0*16 + 1] = 0.5  // druh 0 přitahuje druh 1 středně silně
interactions[1*16 + 0] = -0.8 // druh 1 odpuzuje druh 0 silně
```

#### Animované křivky
- Umožňují změnu interakčních sil v čase
- Např. "v prvních 5 sekundách se odpuzují, pak se přitahují"
- Definují se Body (čas, hodnota) a easingem mezi nimi

---

## Struktura SessionState

```cpp
struct SessionState {
    Config config;                      // Konfigurace v čase uložení
    std::vector<float> particleData;    // Pozice a velocita všech částic
};
```

**Účel:** Umožňuje uložit a znovunačíst úplný stav simulace

---

## Veřejné funkce

### Načítání a ukládání

```cpp
[[nodiscard]] Config loadConfig(const std::filesystem::path& path);
```
- **Popis:** Načte JSON konfiguraci ze souboru
- **Vrátí:** Naloženou `Config` strukturu
- **Chyba:** Vyhodí `std::runtime_error` při selhání

```cpp
void saveConfig(const Config& config, const std::filesystem::path& path);
```
- **Popis:** Uloží `Config` do JSON souboru
- **Parametry:** config struktura a cesta k souboru

```cpp
[[nodiscard]] SessionState loadSession(const std::filesystem::path& path);
```
- **Popis:** Načte celý stav simulace (config + particle data)

```cpp
void saveSession(const Config& config, const std::vector<float>& particleData,
                 const std::filesystem::path& path);
```
- **Popis:** Uloží stav simulace

### Správa presetů a sessí

```cpp
[[nodiscard]] std::vector<std::string> listPresets(const std::filesystem::path& dir);
```
- **Popis:** Vrátí seznam `.json` souborů v adresáři (presetů)

```cpp
[[nodiscard]] std::vector<std::string> listSessions(const std::filesystem::path& dir);
```
- **Popis:** Vrátí seznam uložených sessí

### Manipulace s konfigurací

```cpp
void randomizeInteractions(Config& config);
```
- **Popis:** Náhodně vygeneruje interakční matici
- **Výsledek:** Zajímavé a různorodé vzory

```cpp
void resetSpeciesStyle(Config& config);
```
- **Popis:** Resetuje barvy a viditelnost druhů na výchozí

```cpp
void distributeSpeciesParticles(Config& config);
```
- **Popis:** Rozdělí `particleCount` rovnoměrně mezi druhy
- **Příklad:** 100,000 částic, 8 druhů = 12,500 per druh

```cpp
void validate(Config& config);
```
- **Popis:** Zkontroluje a opraví neplatné hodnoty
- **Příklady oprav:**
  - `particleCount > 10,000,000` → nastaví na max
  - `speciesCount > 16` → nastaví na 16
  - `damping > 1.0` → nastaví na 1.0

### Animační křivky

```cpp
[[nodiscard]] float evaluateInteractionCurve(const Config& config, 
                                              std::size_t index, 
                                              float timeMs);
```
- **Popis:** Vyhodnotí animační křivku v daném čase
- **Parametry:**
  - `index` - která interakce (0-255)
  - `timeMs` - čas v milisekundách (opakuje se cyklicky)
- **Vrátí:** Interpolovaná hodnota (-1 až 1)

```cpp
void normalizeInteractionCurve(Config& config, std::size_t index);
```
- **Popis:** Normalizuje času a hodnoty v křivce

---

## Typické JSON formáty

### default.json
```json
{
  "windowWidth": 1600,
  "windowHeight": 900,
  "particleCount": 100000,
  "speciesCount": 8,
  "worldRadius": 60.0,
  "damping": 0.985,
  "forceScale": 15.0,
  "interactions": [...],
  "interactionRadii": [...],
  "speciesColors": [...]
}
```

---

## Důležité poznámky

1. **Interakční matice:** Je to 16×16 matice, která určuje, jak jednotlivé druhy na sebe působí
2. **Animované křivky:** Umožňují animovat síly v čase - zajímavé dynamické efekty
3. **Validace:** Vždy se volá `validate()` po změně kritických parametrů
4. **Seed:** Zjistí se pro reproducibilní náhodné chování
5. **Grid:** Prostorová mřížka zásadně zrychluje hledání sousedů
6. **Per-species:** Když je zapnuto `usePerSpeciesRadius`, každý druh má vlastní `minRadius/maxRadius`

---

## Příklad workflow

```cpp
// 1. Načti výchozí config
Config cfg = loadConfig("config/default.json");

// 2. Generuj random interakce
randomizeInteractions(cfg);

// 3. Validuj aby byly v pořádku
validate(cfg);

// 4. Ulož jako nový preset
saveConfig(cfg, "config/mypreset.json");

// 5. Spusť simulaci s tímto configem
Simulation sim(cfg, "shaders");
```

---

## Performance implikace

- **particleCount:** 100k je standard, 1M možné s GPU
- **gridResolution:** Vyšší = lepší lokálnost, více paměti
- **neighborReachLimit:** Omezuje výpočty (výrazně zrychluje)
- **renderParticleStride:** Vykreslit jen každou N-tou (zrychlení vizualizace)

---

## Animace interakcí - příklad

```
Chceme aby druh A nejdříve odpuzoval druh B, 
pak se přitahoval:

interactionCurvePointCounts[A*16+B] = 2  // 2 body
interactionCurveTimesMs[off + 0] = 0      // Start
interactionCurveValues[off + 0] = -0.8    // Odpuzování
interactionCurveTimesMs[off + 1] = 2500   // Polovina
interactionCurveValues[off + 1] = 0.8     // Přitahování
interactionCurveDurationsMs[A*16+B] = 5000  // Cyklus 5 sekund
interactionCurveEase[A*16+B] = Linear     // Hladká animace

Výsledek: 
t=0ms:    -0.8 (odpuzuje)
t=2500ms: +0.8 (přitahuje) 
t=5000ms: -0.8 (znovu odpuzuje - cyklus se opakuje)
```
