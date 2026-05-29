# build_grid.comp - Konstrukce prostorové mřížky (Spatial Grid)

## Přehled
Compute shader, který **organizuje částice do 3D mřížky** pro efektivní hledání sousedů.
Místo O(n²) porovnávání všech částic, stačí hledat v sousedních buňkách mřížky.

---

## Účel
Částice jsou rozptýlené v prostoru. Pokud bychom pro každou částici kontrolovali všechny ostatní (O(n²)), byla by simulace velmi pomalá.

**Řešení:** Prostorová mřížka - rozdělíme prostor do mřížky buněk, každá částice je v jedné buňce.

Při hledání sousedů se kontrolují jen částice v dané buňce a 26 sousedních (3×3×3 - 1).

---

## Vstupy (Uniforms)

```glsl
uniform uint particleCount;      // Kolik částic (100k)
uniform uint gridResolution;     // Rozměr gridu (64 = 64³ buněk)
uniform float worldRadius;       // Poloměr světa (60 jednotek)
uniform float invWorldSize;      // 1.0 / (2 * worldRadius)
```

---

## Vstupy (Buffer Binding)

```glsl
layout(std430, binding = 0) readonly buffer PosType {
    vec4 posType[];              // Pozice (xyz) + druh (w)
};

layout(std430, binding = 1) buffer CellHeads {
    uint cellHeads[];            // Head pointer pro každou buňku
};

layout(std430, binding = 6) buffer ParticleNext {
    uint particleNext[];         // Linked list - next pointer
};

layout(std430, binding = 10) buffer TouchedCells {
    uint touchedCells[];         // Které buňky byly modif?
};

layout(std430, binding = 11) buffer TouchedCount {
    uint touchedCount;           // Počet modif buněk
};
```

---

## Algoritmus

```
Pro každou částici i (0 až particleCount):
  1. Přečti pozici z posType[i]
  2. Normalizuj na [0, 1] (relativní ke world center)
  3. Převeď na grid koordináty [0, gridResolution)
  4. Vypočítej linearní grid index
  5. Atomicky inkrementuj cellHeads[gridIndex]
     (počítáme kolik částic je v buňce)
  6. Ulož do particleNext pro linked list
```

---

## Implementační detaily

### Normalizace pozice do [0, 1]
```glsl
// worldRadius = 60, takže world je v [-60, 60]
// pos je v [-60, 60], chceme [0, 1]

float normalized = (pos + worldRadius) / (2 * worldRadius)
normalized = clamp(normalized, 0.0, 1.0)  // Zabránění out-of-bounds
```

### Převod do grid indexu
```glsl
uint gridIdx = uint(normalized.x * gridResolution)  // 0 až 63
uint gridIdy = uint(normalized.y * gridResolution)
uint gridIdz = uint(normalized.z * gridResolution)

// Linearní index pro 3D pole (row-major)
uint cellIndex = gridIdx + gridIdy * res + gridIdz * res * res
```

### Atomické operace
```glsl
// Atomicky inkrementuj cell head
// Všechny vlákna mohou psát do stejné buňky - nutná synchronizace!
uint oldHead = atomicExchange(cellHeads[cellIndex], particleIndex);
particleNext[particleIndex] = oldHead;  // Linked list - new je head
```

**Důvod:** Linked list - každá buňka má "head" pointer na poslední přidanou částici.
Ostatní se navazují přes particleNext[].

### Tracked cells (optimalizace)
```glsl
// Zaznamenáme které buňky byly použity (touched)
// Příští frame können s clear jen tyto namísto všech

if (local_index == 0) {  // Jen jedno vlákno per group
    uint touchIdx = atomicAdd(touchedCount, 1);
    touchedCells[touchIdx] = cellIndex;
}
```

---

## Výstup

```
Po běhu:
- cellHeads[i] = index poslední částice v buňce i (nebo 0xFFFFFFFF pokud prázdná)
- particleNext[j] = index dalšího prvku linked listu
- touchedCells[] = seznam buněk které byly modifikovány
- touchedCount = kolik buněk je v touched seznamu
```

---

## Linked list struktura

```
Buňka má linked list částic:

cellHeads[buňka] ─→ částice A (index v posType[])
                      ↓
                    particleNext[A] ─→ částice B
                                          ↓
                                        particleNext[B] ─→ частица C
                                                              ↓
                                                          particleNext[C] = 0xFFFFFFFF (end)
```

---

## Compute group size

```glsl
layout(local_size_x = 256, local_size_y = 1, local_size_z = 1) in;
// 256 vláken per group
// Každé vlákno = jedna částice
// 100k částic / 256 = ~391 group dispatch
```

---

## Složitost

- **Čas:** O(n) kde n = počet částic (100k)
- **Paměť:** O(gridResolution³ + n) pro buffery
- **Atomické operace:** Jeden atomick per částici (cache-friendly)

---

## Optimalizace

1. **Linked list:** Místo array - elastické, bez realokace
2. **Atomic operations:** Hardware-accelerated na moderních GPU
3. **Local cache:** Buffery v GPU cache pro rychlý přístup
4. **Touched tracking:** Příští frame nemusí clear celý grid

---

## Příklady

### 100k částic, 64³ grid
- Buněk: 262,144
- Česn. per buňka: 100,000 / 262,144 ≈ 0.38 (řídký!)
- Linked list hloubka: max ~10-20 v místech s hustem

### Ghusto soustředěné
- Pokud jsou všechny částice v malé oblasti: 
  - Některé buňky: 1000+ částic
  - Ostatní: prázdné
  - Linked list hloubka: 1000 (pomalé!)
  - Řešení: Zmenšit gridResolution nebo zvětšit worldRadius
