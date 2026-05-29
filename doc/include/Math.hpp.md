# Math.hpp - Matematické struktury a funkce

## Přehled
Soubor `Math.hpp` obsahuje jednoduché, ale kritické **matematické struktury a operace** pro 3D grafiku:
- `Vec3` - 3D vektor (pozice, směr)
- `Mat4` - 4×4 matice (transformace, projekce)
- Základní maticové operace pro transformace

---

## Struktura Vec3

```cpp
struct Vec3 {
    float x = 0.0f;  // X komponenta
    float y = 0.0f;  // Y komponenta
    float z = 0.0f;  // Z komponenta
};
```

**Účel:** Reprezentuje bod nebo vektor v 3D prostoru

**Příklady:**
- Pozice: `{100, 50, 200}` = bod v prostoru
- Směr: `{1, 0, 0}` = doprava
- Rychlost: `{5, -2, 0}` = pohyb doprava a dolů

---

## Struktura Mat4

```cpp
struct Mat4 {
    std::array<float, 16> v{};  // 16 floatů = 4×4 matice
    
    [[nodiscard]] const float* data() const { return v.data(); }
    [[nodiscard]] float* data() { return v.data(); }
};
```

**Účel:** Reprezentuje 4×4 matici pro transformace (rotace, posun, projekce)

---

## Veřejné funkce

### `Mat4 multiply(const Mat4& a, const Mat4& b)`
Vynásobí dvě matice: `C = A × B`

### `Mat4 perspective(float fovYRadians, float aspect, float nearPlane, float farPlane)`
Vytvoří perspektivní projekční matici

### `Mat4 lookAt(Vec3 eye, Vec3 center, Vec3 up)`
Vytvoří view matici - transformace z world space do camera space
