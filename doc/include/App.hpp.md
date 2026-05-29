# App.hpp - Hlavní aplikační třída

## Přehled
Soubor `App.hpp` definuje **hlavní aplikační třídu** `App`, která slouží jako centrální bod ovládání celé aplikace. Tato třída spravuje okno, ImGui rozhraní, simulaci částic a kameru.

---

## Includes a závislosti

```cpp
#pragma once

#include "ParticleLife/Camera.hpp"      // Třída pro správu kamery - ovládání pohledu
#include "ParticleLife/Config.hpp"      // Konfigurace simulace - parametry a nastavení
#include "ParticleLife/Simulation.hpp"  // Simulační engine - fyzika a rendering částic

#include <filesystem>     // Práce se souborovým systémem (cesty, soubory)
#include <memory>         // Inteligentní pointery (unique_ptr)
#include <string>         // Řetězce
#include <vector>         // Dynamická pole
```

**FORWARD DECLARATION:**
```cpp
struct GLFWwindow;  // Deklarace bez inkluzení, aby se neuváděl GLFW header
```

---

## Třída App

### Konstruktor a destruktor

```cpp
explicit App(std::filesystem::path rootDir);
```
- **Parametr:** `rootDir` - kořenový adresář aplikace (kde jsou umístěny config/, shaders/, data)
- **Účel:** Inicializuje okno, ImGui, simulaci a kameru
- **Klíčové kroky:**
  1. Uloží `rootDir` do `m_rootDir`
  2. Načte konfiguraci z `config/default.json`
  3. Inicializuje GLFW okno
  4. Inicializuje ImGui
  5. Načte seznam presetů a sessí
  6. Vytvoří kameru s daným world radius
  7. Vytvoří simulační engine s cestou k shaderům

```cpp
~App();
```
- **Účel:** Korektně uvolní všechny zdroje v opačném pořadí
- **Proč je důležitý:** Zabraňuje memory leakům a segmentation faultům

### Zakázané operace

```cpp
App(const App&) = delete;              // Kopírování zapnuto - není bezpečné
App& operator=(const App&) = delete;   // Přiřazování zapnuto - není bezpečné
```

- **Důvod:** Aplikace drží ukazatele na GLFW okno a OpenGL zdroje
- **Alternativa:** Pokud je potřeba přesun, implementuje se move semantika

---

## Veřejné metody

### `void run()`
```cpp
void run();
```

**Účel:** Spustí hlavní smyčku aplikace

**Logika:**
1. Inicializuje časy a akumulátory
2. Běží dokud se okno neuzavře (while !glfwWindowShouldClose)
3. V každém snímku:
   - Vypočítá delta time (čas od posledního snímku)
   - Zpracuje vstup (klávesnice, myš)
   - Aktualizuje simulaci (`m_simulation->update`)
   - Vykresluje UI (`drawUi`)
   - Vyměňuje buffery a zpracovává eventy (swap + poll)

**Pseudokód:**
```
while aplikace běží:
    čas_snímku = nyní
    delta_time = čas_snímku - poslední_čas
    
    zpracuj vstup (WASD, myš, klávesy F1, R, atd.)
    aktualizuj simulaci (dt, config)
    vykresli scénu (camera viewProjection)
    vykresli UI (ImGui)
    
    glfwSwapBuffers()
    glfwPollEvents()
```

---

### `void onScroll(double yOffset)`
```cpp
void onScroll(double yOffset);
```

**Účel:** Zpracuje event scrollování myší

**Funkce:**
- Měnění rychlosti pohybu kamery (kolečko nahoru = zrychlení, dolů = zpomalení)
- Volá se automaticky z GLFW callback callbacku

**Implementace:**
```cpp
m_camera->onScroll(yOffset);  // Přesunuje event dále do kamery
```

---

## Privátní metody

### `void initWindow()`
```cpp
void initWindow();
```

**Účel:** Inicializace GLFW okna a OpenGL kontextu

**Kroky:**
1. Nastaví GLFW error callback
2. Inicializuje GLFW
3. Nastaví GLFW nápovědy (verze OpenGL, MSAA, viditelnost, bez vsync)
4. Vytvoří okno o velikosti z konfigurace
5. Nastaví toto okno jako aktuální OpenGL context
6. Načte OpenGL funkce přes GLAD
7. Nastaví scroll callback

**Nastavení OpenGL:**
```
- Verze: 4.3 Core Profile
- MSAA: 4x (anti-aliasing)
- VSync: OFF (volný běh)
```

### `void initImGui()`
```cpp
void initImGui();
```

**Účel:** Inicializace ImGui knihovny pro UI

**Kroky:**
1. Vytvoří ImGui context
2. Nastaví ImGui styl a barvy
3. Inicializuje ImGui backend pro GLFW
4. Inicializuje ImGui backend pro OpenGL3

**Výsledek:** ImGui je připraveno k vykreslování UI prvků

### `void drawUi(float frameMs)`
```cpp
void drawUi(float frameMs);
```

**Účel:** Vykreslení všech UI prvků pomocí ImGui

**Obsah UI:**
- **Simulace:** Pauza, reset, FPS, GPU čas
- **Kamera:** Aktuální pozice a orientace
- **Konfigurace:**
  - Počet částic, počet druhů
  - Poloměr světa, síly, tlumení
  - Velikost částic, vykreslování
- **Efekty:** Bloom, trail, chromatická aberace, vignette
- **Interakce:** Matice interakcí mezi druhy (editovatelná)
- **Presets:** Možnost uložit/nahrát konfiguraci
- **Sessions:** Možnost uložit/obnovit stav simulace

**Podprodukty:**
- Detekuje, když se nastavení změní (`m_configDirty`)
- Detekuje, kdy uživatel chce reset (`m_requestReset`)

### `void resetSimulation()`
```cpp
void resetSimulation();
```

**Účel:** Resetuje simulaci na nový počáteční stav

**Kroky:**
1. Zavolá `m_simulation->reset(m_config)`
2. Resetuje akumulátor času
3. Vynuluje pauzovací flág

**Důvod:** Umožňuje uživateli experimentovat s novými konfiguracemi bez restartu aplikace

### `void refreshPresets()`
```cpp
void refreshPresets();
```

**Účel:** Aktualizuje seznam dostupných presetů (konfigurací)

**Kroky:**
1. Čte soubor `config/` adresáře
2. Filtruje pouze `.json` soubory
3. Ukládá názvy do `m_presets`

**Výsledek:** ImGui UI může zobrazit dropdown seznam presetů pro načtení

### `void refreshSessions()`
```cpp
void refreshSessions();
```

**Účel:** Aktualizuje seznam dostupných session (uložených stavů)

**Kroky:**
1. Čte soubor `.copilot/session-state/` (nebo kde se session drží)
2. Filtruje pouze validní session soubory
3. Ukládá názvy do `m_sessions`

**Výsledek:** UI umožňuje uživateli nahrát předchozí stav simulace

---

## Privátní členské proměnné

```cpp
std::filesystem::path m_rootDir;           // Kořenová cesta aplikace
Config m_config;                           // Aktuální konfigurace simulace
GLFWwindow* m_window = nullptr;            // GLFW okno (surový ukazatel, vlastní GLFW)
std::unique_ptr<Camera> m_camera;          // Kamera (vlastnit aplikace)
std::unique_ptr<Simulation> m_simulation;  // Simulace (vlastní aplikace)

// UI prvky a stavy
std::vector<std::string> m_presets;        // Seznam dostupných presetů
std::vector<std::string> m_sessions;       // Seznam uložených sessí
std::string m_newPresetName;               // Textové pole - nový preset
std::string m_newSessionName;              // Textové pole - nová session

// Stavy simulace
bool m_paused = false;                     // Je simulace pozastavena?
bool m_requestReset = false;               // Chce uživatel resetovat?
bool m_configDirty = false;                // Změnila se konfigurace?

// Časování a interakce
float m_simulationTimeAccumulator = 0.0f;  // Akumulátor pro fixed timestep
float m_interactionTimeMs = 0.0f;          // Animace interakcí
int m_selectedInteractionRow = -1;         // Která řada interakce je vybrána
int m_selectedInteractionCol = -1;         // Který sloupec interakce je vybrán

// Klávesy - detekce jednorázového stisku
bool m_spaceWasDown = false;               // Detekce Space klávesy
bool m_rWasDown = false;                   // Detekce R klávesy (random)
bool m_homeWasDown = false;                // Detekce Home klávesy
```

---

## Architektura a flow

```
App::run() (hlavní smyčka)
    ├─ glfwGetTime() - čas snímku
    ├─ handleInput() - WASD, myš, klávesy
    ├─ m_simulation->update() - fyzika
    ├─ m_simulation->render() - OpenGL vykreslení
    ├─ drawUi() - ImGui
    ├─ glfwSwapBuffers() - vyměnit buffery
    └─ glfwPollEvents() - čekat na eventy
```

---

## Typické užití

```cpp
int main() {
    try {
        pl::App app(".");  // Cesta k root adresáři
        app.run();         // Spustí hlavní smyčku
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
```

---

## Poznámky

1. **GLFW Context:** Okno musí být vytvořeno v hlavním vlákně
2. **OpenGL Context:** Veškerý OpenGL kód musí běžet v témž vlákně
3. **ImGui:** Musí být vykreslován po OpenGL příkazech, aby je mohl zachytit
4. **Memory:** `unique_ptr` zajišťuje korektní order destrukce
5. **Callback:** `scrollCallback` je globální funkcí, která volá metodu aplikace
