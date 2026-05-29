# Math.cpp - Implementace matematiky

## Přehled
Implementace maticových operací pro 3D transformace. Zde se počítají:
- Vynásobení matic
- Perspektivní projekce
- View matice (lookAt)

---

## Privátní funkce (helpers v anonymním namespace)

```cpp
// Vektorová algebra
Vec3 sub(Vec3 a, Vec3 b);        // a - b
Vec3 cross(Vec3 a, Vec3 b);      // a × b
float dot(Vec3 a, Vec3 b);       // a · b
Vec3 normalize(Vec3 v);          // v / |v|
```

---

## Veřejné funkce

### `Mat4 multiply(const Mat4& a, const Mat4& b)`

Matrixové násobení: `C = A × B`

```cpp
for (int col = 0; col < 4; ++col) {
    for (int row = 0; row < 4; ++row) {
        float sum = 0.0f;
        for (int k = 0; k < 4; ++k) {
            sum += a.v[k * 4 + row] * b.v[col * 4 + k];
        }
        out.v[col * 4 + row] = sum;
    }
}
```

**Poznámka:** Indexování je `[col * 4 + row]` pro column-major (OpenGL).

---

### `Mat4 perspective(...)`

Vytvoří perspektivní projekční matici.

```cpp
float f = 1.0f / std::tan(fovYRadians * 0.5f);

Mat4 out{};
out.v[0] = f / aspect;
out.v[5] = f;
out.v[10] = (farPlane + nearPlane) / (nearPlane - farPlane);
out.v[11] = -1.0f;
out.v[14] = (2.0f * farPlane * nearPlane) / (nearPlane - farPlane);
```

**Výsledek:** Matice která převádí pozici v kameře do clip space.

---

### `Mat4 lookAt(Vec3 eye, Vec3 center, Vec3 up)`

Vytvoří view matici - transformaci z world space do camera space.

```cpp
Vec3 f = normalize(center - eye);       // Forward
Vec3 s = normalize(cross(f, up));       // Side (right)
Vec3 u = cross(s, f);                   // Up (ortogonalizované)

Mat4 out{};
out.v[0] = s.x;  out.v[4] = s.y;  out.v[8] = s.z;   out.v[12] = -dot(s, eye);
out.v[1] = u.x;  out.v[5] = u.y;  out.v[9] = u.z;   out.v[13] = -dot(u, eye);
out.v[2] = -f.x; out.v[6] = -f.y; out.v[10] = -f.z; out.v[14] = dot(f, eye);
out.v[15] = 1.0f;
```

---

## Výpočetní detaily

### Normalizace
```cpp
float len = std::sqrt(std::max(dot(v, v), 0.000001f));
return Vec3{v.x / len, v.y / len, v.z / len};
```

Bezpečnostní opatření: `std::max(..., 0.000001f)` zabraňuje divizi nulou.

### Cross product
```cpp
a × b = (a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x)
```

### Dot product
```cpp
a · b = a.x*b.x + a.y*b.y + a.z*b.z
```

---

## Testování

Tyto funkce se používají každý frame:
```cpp
// V Camera::viewProjection()
Mat4 projection = perspective(...);
Mat4 view = lookAt(...);
Mat4 viewProj = multiply(projection, view);
```

---

## Výkon

- **multiply:** O(64) operací - triviální na CPU
- **perspective/lookAt:** ~10-20 operací - velmi rychlé
- **Běží 1× za frame** = bez performance issues

---

## Pozor

- **Column-major:** OpenGL formát, ne row-major (DirectX)
- **Matrice vs vektor:** Pořadí násobení je důležité (A×B ≠ B×A)
- **Precision:** float je dost, double by byl overkill
