# particles.vert - Vertex shader pro vykreslování částic

## Přehled
Vertex shader, který transformuje pozice částic z world space do screen space.
Jednoduše: pozice → vertex → screen

---

## Vstupy (Uniforms)

```glsl
uniform mat4 viewProjection;    // Matice sight (camera + projekce)
uniform float particleSize;     // Velikost částice v pixelech
uniform uint renderStride;      // Vykresli každou N-tou částici
```

---

## Vstupy (Buffer Binding)

```glsl
layout(std430, binding = 0) readonly buffer PosType {
    vec4 posType[];  // xyz = pozice, w = druh (type)
};

layout(std430, binding = 4) readonly buffer SpeciesStyle {
    vec4 speciesStyle[];  // rgba pro každý druh (16 barev)
};
```

---

## Výstup (do fragment shader)

```glsl
out VS_OUT {
    vec3 color;      // RGB barva (z species)
    float alpha;     // Alpha průhlednost
} vs_out;
```

---

## Kód

```glsl
#version 430 core

// Uniforms
uniform mat4 viewProjection;
uniform float particleSize;
uniform uint renderStride;

// Input buffers
layout(std430, binding = 0) readonly buffer PosType {
    vec4 posType[];
};

layout(std430, binding = 4) readonly buffer SpeciesStyle {
    vec4 speciesStyle[];
};

// Output
out VS_OUT {
    vec3 color;
    float alpha;
} vs_out;

void main() {
    // Vypočítej index částice
    // gl_VertexID = 0, 1, 2, ... (podle toho jak voláme glDrawArrays)
    uint particleIndex = gl_VertexID * renderStride;
    
    if (particleIndex >= posType.length()) {
        return;  // Out of bounds
    }
    
    // Přečti data částice
    vec4 posType = posType[particleIndex];
    vec3 position = posType.xyz;
    uint species = uint(posType.w);
    
    // Transformuj do screen space
    gl_Position = viewProjection * vec4(position, 1.0);
    
    // Nastav velikost point sprite
    // (počet pixelů, které bude vertex zabírat)
    gl_PointSize = particleSize;
    
    // Přečti barvu druhu
    vec4 color = speciesStyle[species];  // rgba
    vs_out.color = color.rgb;
    vs_out.alpha = color.a;
}
```

---

## Detaily

### gl_VertexID
- GPU nám dává indexy 0, 1, 2, ...
- Víme, že jsme zavolali `glDrawArrays(GL_POINTS, 0, count)`
- Takže gl_VertexID = která částice se má vykreslit

### renderStride
- Pokud `renderStride = 1`: gl_VertexID 0 → částice 0
- Pokud `renderStride = 2`: gl_VertexID 0 → částice 0, gl_VertexID 1 → částice 2
- Umožňuje vykreslit jen podmnožinu pro zrychlení

### gl_PointSize
- Velikost point sprite v pixelech
- Fragment shader pak interpol.

### Transformace
```
position (world space, -60 až 60)
  ↓ * viewProjection
gl_Position (clip space, -w až w)
  ↓ / w (perspective divide, GPU)
NDC (normalized device coords, -1 až 1)
  ↓ * viewport
Screen (pixely)
```

---

## Spojitost s fragment shader

```glsl
// Fragment shader dostane:
// - gl_FragCoord (screen pozice)
// - vs_out.color (barva ze species)
// - vs_out.alpha (průhlednost)

// A musí vyprodukovat:
// - out_color (výstupní barva pixelu)
```
