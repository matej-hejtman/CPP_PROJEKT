# Main.cpp - Entry point aplikace

## Přehled
Nejjednodušší soubor - jen vstupní bod aplikace. Obsahuje `main()` funkci.

---

## Kód

```cpp
#include "ParticleLife/App.hpp"

#include <filesystem>
#include <iostream>
#include <stdexcept>

int main(int argc, char** argv) {
    try {
        std::filesystem::path root = std::filesystem::current_path();
        if (argc > 1) {
            root = argv[1];
        }
        pl::App app(root);
        app.run();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << '\n';
        return 1;
    }
}
```

---

## Popis

### 1. Určení root direktorium

```cpp
std::filesystem::path root = std::filesystem::current_path();
if (argc > 1) {
    root = argv[1];
}
```

- Výchozí: aktuální pracovní adresář
- Pokud zadáš argument: `./particle /mnt/data` → root = `/mnt/data`
- Root musí obsahovat: `config/`, `shaders/`, atd.

### 2. Vytvoření aplikace

```cpp
pl::App app(root);
```

- Inicializuje GLFW okno, ImGui, simulaci
- Může vyhodit exception (pokud se inicializace nezdaří)

### 3. Spuštění hlavní smyčky

```cpp
app.run();
```

- Běží dokud uživatel nezavře okno
- Obsahuje event loop, rendering, UI

### 4. Error handling

```cpp
try { ... } catch (const std::exception& e) {
    std::cerr << "Fatal error: " << e.what() << '\n';
    return 1;
}
```

- Pokud cokoliv selže, vyhodí se exception
- Vypíšeme chybu a vrátíme 1 (error code)

---

## Spuštění

```bash
# Výchozí (aktuální adresář)
./particle

# S custom root
./particle /path/to/project
```

---

## Typické chyby

1. **"Cannot find config/default.json"** → Zle adresář
2. **"Cannot load shader"** → Špatná cesta k shaderům
3. **"GLFW init failed"** → Bez Wayland/X11, nebo bez GPU

---

## Struktura

```
main()
  ├─ Zjistí root adresář
  ├─ Vytvoří App
  │  ├─ Inicializuje GLFW
  │  ├─ Inicializuje OpenGL
  │  ├─ Inicializuje ImGui
  │  ├─ Načte konfiguraci
  │  └─ Vytvoří Simulation
  ├─ Spustí app.run()
  │  └─ Hlavní smyčka
  └─ Destruktory se volají (cleanup)
```
