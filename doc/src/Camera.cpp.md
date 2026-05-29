# Camera.cpp - Implementace ovládání kamery

## Přehled
Implementace FPS-style kamery s pohybem klávesnicí a myší. Podporuje:
- Pohyb: W/A/S/D/E/Q
- Rotace: Myš levé tlačítko drag
- Scroll: Zoom in/out (změna rychlosti)

---

## Konstruktor

```cpp
Camera::Camera(float worldRadius)
    : m_position{0.0f, 0.0f, worldRadius * 2.3f},
      m_moveSpeed(std::max(worldRadius * 0.75f, 8.0f)) {}
```

- Pozice: Nad světem, dívá se dolů
- Rychlost: Proporční k velikosti světa

---

## Input handling

### `handleInput(GLFWwindow* window, float dt, bool mouseCaptured, bool keyboardCaptured)`

```cpp
// 1. Detekce levého tlačítka myši
const bool lookDown = !mouseCaptured && 
    glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;

// 2. Při prvním stisku: inicializace
if (lookDown && !m_dragging) {
    m_dragging = true;
    m_lastX = x;
    m_lastY = y;
}

// 3. Při pohybu myši: update úhlů
if (m_dragging) {
    float dx = x - m_lastX;
    float dy = y - m_lastY;
    m_yaw += dx * 0.006f;      // Horizontální rotace
    m_pitch += dy * 0.006f;    // Vertikální rotace
    m_pitch = clamp(m_pitch, -1.45f, 1.45f);  // Limit
}

// 4. Klávesnice: pohyb v definovaných směrech
Vec3 forward = forwardFromAngles(m_yaw, m_pitch);
Vec3 right = normalize(cross(forward, {0, 1, 0}));

// W/S: dopředu/dozadu
if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    movement = add(movement, forward);

// A/D: doleva/doprava
if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    movement = sub(movement, right);

// E/Q: nahoru/dolů
if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
    movement = add(movement, {0, 1, 0});

// Aplikuj modifikátory
if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
    speed *= 3.0f;  // Sprint
if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
    speed *= 0.25f; // Creep

// Aplikuj pohyb
m_position = add(m_position, mul(normalize(movement), speed * dt));
```

---

## Scroll handling

### `onScroll(double yOffset)`

```cpp
void Camera::onScroll(double yOffset) {
    const float factor = std::pow(1.12f, static_cast<float>(yOffset));
    m_moveSpeed = std::clamp(m_moveSpeed * factor, 1.0f, 800.0f);
}
```

- Exponenciální faktor (1.12) pro přirozený "feel"
- Scroll nahoru = zrychlení
- Scroll dolů = zpomalení

---

## View Projection

### `viewProjection(float aspect) const`

```cpp
Mat4 Camera::viewProjection(float aspect) const {
    Vec3 forward = forwardFromAngles(m_yaw, m_pitch);
    Vec3 target = add(m_position, forward);
    
    // Kombinuj perspektivu a view
    return multiply(
        perspective(60.0f * 3.1415926535f / 180.0f, aspect, 0.1f, 2000.0f),
        lookAt(m_position, target, {0.0f, 1.0f, 0.0f})
    );
}
```

- FOV 60°
- Near 0.1, Far 2000
- Y je "up" direction

---

## Pomocné funkce

### `forwardFromAngles(float yaw, float pitch)`

```cpp
Vec3 forwardFromAngles(float yaw, float pitch) {
    return normalize(Vec3{
        std::cos(pitch) * std::sin(yaw),
        std::sin(pitch),
        std::cos(pitch) * std::cos(yaw),
    });
}
```

Směr z Euler angles (sférické koordináty).

---

## Vektorová algebra (helpers)

```cpp
Vec3 add(Vec3 a, Vec3 b) { return Vec3{a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec3 sub(Vec3 a, Vec3 b) { return Vec3{a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3 mul(Vec3 v, float s) { return Vec3{v.x * s, v.y * s, v.z * s}; }
float dot(Vec3 a, Vec3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
Vec3 cross(Vec3 a, Vec3 b) { 
    return Vec3{a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x};
}
Vec3 normalize(Vec3 v) {
    float len = std::sqrt(std::max(dot(v,v), 0.000001f));
    return Vec3{v.x/len, v.y/len, v.z/len};
}
```

---

## Klíčové mechaniky

### Myš sensitivity
- `dx * 0.006f` = 0.6% pohybu
- Nižší číslo = přesnější, vyšší = rychlejší

### Gimbal lock prevention
- Limitování `pitch` na `[-1.45, 1.45]` rad (±83°)
- Zabraňuje "flip over" a degeneraci

### Speed modifiers
- Shift: 3× zrychlení (sprint)
- Ctrl: 0.25× zpomalení (creep)
- Scroll: Exponenciální zoom

---

## Praktický flow

```
Main loop:
  ├─ dt = deltaTime
  ├─ camera.handleInput(window, dt, ...)
  │  └─ Aktualizuj m_position, m_yaw, m_pitch
  ├─ vpMat = camera.viewProjection(aspect)
  ├─ shader.setMat4("viewProjection", vpMat.data())
  └─ glDrawArrays(...)  // Vykresli se updated pohledem
```

---

## Omezení

- Žádný "roll" (rotace kolem forward axis)
- Žádný "strafe speed modifier"
- Žádné collision detection (kamera může projít objekty)

---

## Performance

- Všechno počítá se na CPU (0.1ms max)
- Výsledná matice se posílá na GPU 1× za frame
- Žádné bottlenecky
