# clear_touched_cells.comp - Reset "touched" flag

## Přehled
Compute shader, který **resetuje flag označující, které buňky mřížky byly modifikovány**.

---

## Účel
Po `build_grid.comp` víme, které buňky byly použity (touched).
Na začátku příštího frame je resetujeme.

Místo resetování všech 262k buněk resetujeme jen ~1-10% (ty které byly touched).

**Performance:** Zásadně zrychluje!

---

## Vstupy

```glsl
uniform uint touchedCount;  // Kolik buněk bylo touched?
```

---

## Buffers

```glsl
layout(std430, binding = 10) buffer TouchedCells {
    uint touchedCells[];  // Seznam indexů touched buněk
};

layout(std430, binding = 1) buffer CellHeads {
    uint cellHeads[];  // Heads které se resetují
};

layout(std430, binding = 11) buffer TouchedCount {
    uint touchedCount;  // Reset na 0 na konci
};
```

---

## Algoritmus

```glsl
#version 430 core

layout(local_size_x = 256) in;

void main() {
    uint idx = gl_GlobalInvocationID.x;
    
    if (idx >= touchedCount) return;
    
    // Přečti index buňky
    uint cellIdx = touchedCells[idx];
    
    // Resetuj head (0xFFFFFFFF = prázdná)
    cellHeads[cellIdx] = 0xFFFFFFFF;
}

// Na konci:
// touchedCount = 0  // Reset pro příští frame
```

---

## Optimalizace

- Jen O(touched cells), ne O(všechny buňky)
- Typicky: 100k částic v 262k buňkách = 400-500 touched buněk
- Reset: 500 vs 262,000 operací = 500× zrychlení!

---

## Příklad

```
Frame 1:
  build_grid() → touchedCells = [10, 25, 30, 100, ...]
  touchedCount = 500

  clear_touched_cells() →
    for i = 0 to 499:
      cellHeads[touchedCells[i]] = 0xFFFFFFFF
    touchedCount = 0

Frame 2:
  build_grid() → touchedCount = 0, pak = 510
  ...
```

---

## Dispatch

```cpp
glDispatchCompute(groupsFor(touchedCount, 256), 1, 1);
// ~2 groups pro 500 touched buněk
```
