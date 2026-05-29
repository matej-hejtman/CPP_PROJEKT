# Camera.hpp - Správa kamery 3D pohledu

## Přehled
Soubor `Camera.hpp` definuje třídu `Camera`, která spravuje **3D pohled a interakci s uživatelem**. Zajišťuje:
- Pohyb kamery (W, A, S, D, E, Q klávesy + myš)
- Orientaci (yaw, pitch)
- Výpočet matice View-Projection pro vykreslování

---

## Includes a závislosti

```cpp
#pragma once

#include "ParticleLife/Math.hpp"  // Matematické struktury: Vec3, Mat4

struct GLFWwindow;  // Forward declaration - GLFW okno
```

---

## Třída Camera

### Konstruktor

```cpp
explicit Camera(float worldRadius);
```

**Parametry:**
- `worldRadius` - poloměr světa (vzdálenost částic od centra)

**Inicializace:**
```cpp
// Pozice kamery - "natočena" nad částicemi
m_position = {0.0f, 0.0f, worldRadius * 2.3f}

// Rychlost pohybu - závislá na velikosti světa
m_moveSpeed = max(worldRadius * 0.75f, 8.0f)

// Orientace
m_yaw = π (3.14...)    // Natočení doleva/doprava (radiány)
m_pitch = 0.0f         // Úhel nahoru/dolů (radiány)
```

**Logika:**
- Kamera se umístí výše nad scenou (Z osa "nahoru")
- Vzdálenost od centra je `2.3 × worldRadius`
- Rychlost pohybu je proporční k velikosti světa

---

## Veřejné metody

### `void handleInput(GLFWwindow* window, float dt, bool mouseCaptured, bool keyboardCaptured)`

```cpp
void handleInput(GLFWwindow* window, float dt, bool mouseCaptured, bool keyboardCaptured);
```

**Parametry:**
- `window` - GLFW okno
- `dt` - delta time (čas od posledního snímku)
- `mouseCaptured` - je myš ovládána ImGui? (pokud ano, neignoruj myš)
- `keyboardCaptured` - je klávesnice ovládána ImGui? (pokud ano, neignoruj klávesy)

**Ovládání myší:**
- Levé tlačítko + pohyb myši = rotace kamery (orbitování)
- Dx, Dy změňují yaw a pitch

**Klávesová ovládání** (pokud `!keyboardCaptured`):
- **W** - pohyb vpřed (ve směru pohledu)
- **S** - pohyb vzad
- **D** - pohyb doprava (stranově)
- **A** - pohyb doleva
- **E** - pohyb nahoru (vertikálně)
- **Q** - pohyb dolů
- **SHIFT** - zrychlení (3× rychlost)
- **CTRL** - zpomalení (0.25× rychlost)

**Implementační detaily:**
1. Zjistí aktuální pozici myši (`glfwGetCursorPos`)
2. Detekuje, zda je levé tlačítko stisknuto
3. Při prvním stisku inicializuje `m_lastX, m_lastY` a nastaví `m_dragging = true`
4. Při pohybu myši:
   - Počítá delta: `dx = x - lastX`, `dy = y - lastY`
   - Aktualizuje úhly: `yaw += dx * 0.006f`, `pitch += dy * 0.006f`
   - Limituje pitch: `pitch ∈ [-1.45, 1.45]` (zabránění "flip over")
5. Při pustení tlačítka: `m_dragging = false`

---

### `void onScroll(double yOffset)`

```cpp
void onScroll(double yOffset);
```

**Účel:** Zpracuje scrollování myší pro zrychlení/zpomalení

**Logika:**
```cpp
factor = 1.12 ^ yOffset  // Exponenciální faktor
m_moveSpeed *= factor    // Nová rychlost

// Limituje na rozumné hodnoty
m_moveSpeed ∈ [1.0, 800.0]
```

**Příklady:**
- Scroll UP (yOffset = +1): `moveSpeed *= 1.12` (zrychlení)
- Scroll DOWN (yOffset = -3): `moveSpeed /= 1.12³` (zpomalení)

---

### `[[nodiscard]] Mat4 viewProjection(float aspect) const`

```cpp
[[nodiscard]] Mat4 viewProjection(float aspect) const;
```

**Parametr:**
- `aspect` - poměr šířky a výšky okna (width / height)

**Návratová hodnota:**
- Matice `Mat4` = Projection × View
- Tuto matici je třeba předat do vertex shader pro transformaci

**Implementace:**
```cpp
// 1. Vypočítej pohledový vektor z yaw/pitch
forward = forwardFromAngles(yaw, pitch)

// 2. Vypočítej cílový bod
target = position + forward

// 3. Vytvořit perspektivní matici (FOV 60°, near 0.1, far 2000)
projection = perspective(60° v rad, aspect, 0.1, 2000)

// 4. Vytvořit "look at" matici
view = lookAt(position, target, {0, 1, 0})

// 5. Vynásobit: projection × view
return projection × view
```

---

## Privátní členské proměnné

```cpp
Vec3 m_position{};              // Pozice kamery v 3D prostoru {x, y, z}
float m_moveSpeed = 20.0f;      // Rychlost pohybu (jednotky za sekundu)
float m_yaw = π;                // Rotace doleva/doprava (radiány)
float m_pitch = 0.0f;           // Rotace nahoru/dolů (radiány)
double m_lastX = 0.0;           // Poslední X pozice myši (pixely)
double m_lastY = 0.0;           // Poslední Y pozice myši (pixely)
bool m_dragging = false;        // Je v současnosti "táhnut" pohled?
```

---

## Pomocné funkce (v .cpp, anonymní namespace)

```cpp
// Vektorové operace
[[nodiscard]] Vec3 add(Vec3 a, Vec3 b);                 // a + b
[[nodiscard]] Vec3 sub(Vec3 a, Vec3 b);                 // a - b
[[nodiscard]] Vec3 mul(Vec3 v, float s);                // v * s
[[nodiscard]] float dot(Vec3 a, Vec3 b);                // a · b (skalární součin)
[[nodiscard]] Vec3 cross(Vec3 a, Vec3 b);               // a × b (vektorový součin)
[[nodiscard]] Vec3 normalize(Vec3 v);                   // normalizované v

// Výpočet směru z úhlů
[[nodiscard]] Vec3 forwardFromAngles(float yaw, float pitch)
// Vrátí jednotkový vektor ve směru, kam se dívá kamera
```

---

## Transformační řetězec

```
Klávesnice (W, A, S, D, E, Q)
    ↓
Detekce v handleInput()
    ↓
Výpočet movement vektoru
    ↓
Normalizace a aplikace m_moveSpeed * dt
    ↓
m_position += pohyb
```

```
Myš (drag levé tlačítko)
    ↓
Výpočet dx, dy
    ↓
Aplikace na m_yaw, m_pitch (s faktor 0.006)
    ↓
Limitování pitch na [-1.45, 1.45] rad
```

```
Vykreslení
    ↓
forwardFromAngles(yaw, pitch) → směr pohledu
    ↓
target = position + forward
    ↓
lookAt(position, target, up) → view matice
    ↓
perspective(FOV, aspect, near, far) → projection matice
    ↓
projection × view → finální matice
    ↓
Vertex shader: vertex_out = mat × vertex_in
```

---

## Pokročilé detaily

### Euler Angles (Yaw, Pitch, Roll)
- **Yaw (m_yaw):** Rotace kolem Y osy (nahoru) - "turning left/right"
- **Pitch (m_pitch):** Rotace kolem X osy - "looking up/down"
- **Roll:** Rotace kolem Z osy - obvykle se nepoužívá pro FPS kameru

### Gimbal Lock
- Při `pitch = ±π/2` dochází k degeneraci (loss of freedom)
- Toto se řeší **limitováním pitch** na `[-1.45, 1.45]` radiánů
- Zabránění úplného "přetočení" kamery

### Sensitivita myši
- `dx * 0.006f` = 0.6% pohybu myši = mírně pomalý pohyb
- Lze zvýšit na `0.01f` pro rychlejší rotaci
- Nebo snížit na `0.003f` pro přesnější ovládání

---

## Typické užití

```cpp
// V hlavní smyčce aplikace:
float aspect = (float)width / height;

// Zpracuj vstup
camera.handleInput(window, deltaTime, mouseCaptured, keyboardCaptured);

// Zjisti pohled
Mat4 viewProj = camera.viewProjection(aspect);

// Předej do shader
shaderProgram.setMat4("viewProjection", viewProj.data());

// Zpracuj scroll (z GLFW callback)
void scrollCallback(...) {
    camera.onScroll(yOffset);
}
```

---

## Matematika za transformacemi

### Forward Vector z Yaw/Pitch
```
forward.x = cos(pitch) × sin(yaw)
forward.y = sin(pitch)
forward.z = cos(pitch) × cos(yaw)
```

### View Matice (LookAt)
```
Vstup: eye (camera position), center (target), up (obvykle {0,1,0})

forward = normalize(center - eye)
right = normalize(cross(forward, up))
up = cross(right, forward)

View[0..2] = right vectors
View[4..6] = up vector
View[8..10] = -forward vector
View[12..14] = -dot(right/up/forward, eye)
View[15] = 1
```

### Perspective Matice
```
FOV = 60° = 60 × π/180 rad
f = 1 / tan(FOV/2)

Perspective[0] = f / aspect
Perspective[5] = f
Perspective[10] = (far + near) / (near - far)
Perspective[11] = -1
Perspective[14] = (2 × far × near) / (near - far)
```

---

## Poznámky

1. **Měřítko**: Všechny vzdálenosti a rychlosti jsou v "jednotkách" simulace
2. **Aspekt**: Je důležité pro správné zobrazení bez zkreslení
3. **Scroll factor (1.12):** Empiricky zvolený pro příjemný "feel"
4. **Limitování pitch:** Zabraňuje degeneraci pohledu (gimbal lock)
5. **Oddělení mouse/keyboard:** Umožňuje ImGui ovládat UI bez rušení kamery
