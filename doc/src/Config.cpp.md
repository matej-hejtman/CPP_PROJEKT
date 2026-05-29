# Config.cpp - Načítání a ukládání konfigurace

## Přehled
Implementace funkcí pro:
- Načítání konfigurace z JSON souborů
- Ukládání konfigurace do JSON
- Manipulaci s interakčními maticemi
- Animačními křivkami

---

## Globální konstanty

```cpp
constexpr float defaultCurveDurationMs = 5000.0f;   // Délka animace
constexpr float minCurveDurationMs = 10.0f;         // Min
constexpr float maxCurveDurationMs = 120000.0f;     // Max (2 minuty)
```

---

## Privátní funkce

### `easeToString` / `easeFromString`

Konverze enum ↔ string pro JSON

```cpp
const char* easeToString(InteractionCurveEase ease) {
    switch (ease) {
        case InteractionCurveEase::Sharp: return "sharp";
        case InteractionCurveEase::Linear: return "linear";
        case InteractionCurveEase::EaseIn: return "ease-in";
        case InteractionCurveEase::EaseOut: return "ease-out";
        case InteractionCurveEase::EaseInOut: return "ease-in-out";
    }
}
```

### `curveOffset` / `initCurveDefaults`

Helpers pro práci s křivkami

```cpp
std::size_t curveOffset(std::size_t index) {
    return index * interactionCurvePointCapacity;  // 16 bodů per křivka
}

void initCurveDefaults(Config& cfg, std::size_t index, float value) {
    cfg.interactionCurvePointCounts[index] = 1;
    cfg.interactionCurveDurationsMs[index] = defaultCurveDurationMs;
    cfg.interactionCurveEase[index] = (uint8_t)InteractionCurveEase::Linear;
    
    const std::size_t base = curveOffset(index);
    cfg.interactionCurveTimesMs[base] = 0.0f;
    cfg.interactionCurveValues[base] = value;
}
```

---

## Veřejné funkce

### `loadConfig(const path& path)`

```cpp
Config loadConfig(const std::filesystem::path& path) {
    // Čti JSON
    std::ifstream file(path);
    auto json = nlohmann::json::parse(file);
    
    Config cfg;
    
    // Nač všechny fieldy
    cfg.windowWidth = json.at("windowWidth").get<int>();
    cfg.particleCount = json.at("particleCount").get<uint32_t>();
    // ... atd
    
    // Nač arraye
    if (json.contains("interactions")) {
        auto arr = json.at("interactions").get<vector<float>>();
        std::copy(arr.begin(), arr.end(), cfg.interactions.begin());
    }
    
    // Validuj
    validate(cfg);
    
    return cfg;
}
```

### `saveConfig(const Config& cfg, const path& path)`

Opak - savuj do JSON

```cpp
void saveConfig(const Config& config, const path& path) {
    nlohmann::json json;
    json["windowWidth"] = config.windowWidth;
    json["particleCount"] = config.particleCount;
    // ... atd
    json["interactions"] = vector<float>(
        config.interactions.begin(), config.interactions.end()
    );
    
    std::ofstream file(path);
    file << json.dump(2);  // Pretty print
}
```

---

### `randomizeInteractions(Config& config)`

Generuje náhodnou interakční matici

```cpp
void randomizeInteractions(Config& config) {
    std::mt19937 rng(config.seed);
    std::uniform_real_distribution dist(
        config.interactionRandomMin,  // -0.7
        config.interactionRandomMax   // 1.0
    );
    
    for (auto& val : config.interactions) {
        val = dist(rng);
    }
    
    // Inicializuj křivky na jednoduché (ne animované)
    initCurvesFromInteractions(config);
}
```

### `distributeSpeciesParticles(Config& config)`

Rozdělí částice rovnoměrně mezi druhy

```cpp
void distributeSpeciesParticles(Config& config) {
    uint32_t perSpecies = config.particleCount / config.speciesCount;
    uint32_t remainder = config.particleCount % config.speciesCount;
    
    for (uint32_t i = 0; i < config.speciesCount; ++i) {
        config.speciesParticleCounts[i] = 
            perSpecies + (i < remainder ? 1 : 0);
    }
}
```

Příklad: 100k částic, 3 druhy → 33334, 33333, 33333

---

### `validate(Config& config)`

Zkontroluje a opraví neplatné hodnoty

```cpp
void validate(Config& config) {
    config.windowWidth = std::clamp(config.windowWidth, 320, 4096);
    config.particleCount = 
        std::clamp(config.particleCount, 100u, 10'000'000u);
    config.speciesCount = std::clamp(config.speciesCount, 1u, 16u);
    
    // Interakční matice
    for (auto& val : config.interactions) {
        val = std::clamp(val, -1.0f, 1.0f);
    }
    
    // Křivky
    for (std::size_t i = 0; i < interactionMatrixSize; ++i) {
        clampCurveValues(config, i);
    }
    
    // Style
    resetSpeciesStyle(config);
    distributeSpeciesParticles(config);
}
```

---

### `evaluateInteractionCurve(const Config& cfg, size_t index, float timeMs)`

Vyhodnotí animační křivku v daném čase

```cpp
float evaluateInteractionCurve(const Config& cfg, size_t index, float timeMs) {
    float duration = cfg.interactionCurveDurationsMs[index];
    if (duration <= 0.0f) return 0.0f;
    
    // Cyklus animace
    float t = fmod(timeMs, duration);  // 0 až duration
    t = t / duration;                   // 0 až 1 (normalizované)
    
    // Najdi dva sousední body
    size_t base = index * interactionCurvePointCapacity;
    uint8_t count = cfg.interactionCurvePointCounts[index];
    
    // Binární search nebo linear interpolace
    float value = lerp(point1, point2, t);
    
    // Aplikuj easing
    switch (cfg.interactionCurveEase[index]) {
        case Sharp:      return value;
        case Linear:     return value;
        case EaseIn:     return smoothstep(0, 1, value);
        case EaseOut:    return 1 - smoothstep(0, 1, 1 - value);
        case EaseInOut:  return // both
    }
}
```

---

### Ostatní funkce

```cpp
[[nodiscard]] std::vector<std::string> listPresets(const path& dir);
// Vrátí seznam .json souborů v adresáři

void saveSession(const Config& cfg, const std::vector<float>& particleData, const path& path);
// Ulož config + particle data

[[nodiscard]] SessionState loadSession(const path& path);
// Nač config + particle data

void resetSpeciesStyle(Config& config);
// Reset barev a viditelnosti (defaultní hodnoty)

void normalizeInteractionCurve(Config& config, std::size_t index);
// Normalizuj časy a hodnoty
```

---

## JSON struktura

```json
{
  "windowWidth": 1600,
  "particleCount": 100000,
  "interactions": [0.5, -0.3, 0.2, ...],  // 256 hodnot
  "speciesColors": [1.0, 0.0, 0.0, 1.0, ...],  // 64 (16 RGBA)
  
  "interactionCurvePointCounts": [1, 1, ..., 2, 1, ...],
  "interactionCurveTimesMs": [...],
  "interactionCurveValues": [...],
  "interactionCurveDurationsMs": [5000, 5000, ...],
  "interactionCurveEase": [1, 1, ..., 4, 1, ...]
}
```

---

## Typický workflow

```cpp
// 1. Nač default
Config cfg = loadConfig("config/default.json");

// 2. Random interactions
randomizeInteractions(cfg);

// 3. Validuj
validate(cfg);

// 4. Ulož jako preset
saveConfig(cfg, "config/experiment1.json");

// 5. V simulaci použij
Simulation sim(cfg, "shaders");
```
