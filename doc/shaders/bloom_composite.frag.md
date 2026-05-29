# bloom_composite.frag - Složení bloom do finálního obrázku

## Přehled
Fragment shader, který **kombinuje původní scénu s bloomem** - poslední krok bloom effectu.

---

## Vstupy

```glsl
uniform float bloomStrength;    // Jak silný je bloom (0-1)
uniform sampler2D screenTex;    // Původní scéna
uniform sampler2D bloomTex;     // Blurovaný bloom
```

---

## Kód

```glsl
#version 430 core

in vec2 texCoord;
uniform float bloomStrength;
uniform sampler2D screenTex;
uniform sampler2D bloomTex;
out vec4 FragColor;

void main() {
    vec3 screen = texture(screenTex, texCoord).rgb;
    vec3 bloom = texture(bloomTex, texCoord).rgb;
    
    // Kombinuj: screen + bloom * strength
    vec3 result = screen + bloom * bloomStrength;
    
    // Tone mapping - zabránění oversaturation
    result = result / (result + vec3(1.0));  // Reinhard
    
    FragColor = vec4(result, 1.0);
}
```

---

## Tone mapping

```glsl
// Reinhard operator - zabránění clippingu
result = result / (result + 1.0)
```

Bez toho by se svítící pixely "ořezaly" na 1.0.

---

## Bloom strength

- `0.0` = žádný bloom (jen screen)
- `0.5` = mírný glow
- `1.0` = plný bloom effect

---

## Pipeline

```
Screen texture (původní scéna)
    + (Bloom texture × strength)
    = Combined
    ↓ Reinhard tone mapping
    = Final output
```

---

## Viz také

- **bloom_extract.frag** - extrakce jasných pixelů
- **bloom_blur.frag** - blur těchto pixelů
