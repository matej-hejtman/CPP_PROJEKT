# bloom_extract.frag - Extrakce jasných pixelů

## Přehled
Fragment shader, který extrahuje "jasné" pixely pro bloom efekt.

---

## Účel
Bloom = svícení/glowování. Nejdříve se musí extrahovat, které pixely by měly "žít".

Prahem: pokud pixel je jasnější než `bloomThreshold` (0.6), jde do bloom.

---

## Vstupy

```glsl
uniform float bloomThreshold;  // 0.6 = 60% jasnosti
```

---

## Kód

```glsl
#version 430 core

in vec2 texCoord;
uniform sampler2D sceneTexture;
uniform float bloomThreshold;
out vec4 outColor;

void main() {
    vec4 scene = texture(sceneTexture, texCoord);
    float brightness = dot(scene.rgb, vec3(0.299, 0.587, 0.114));  // Luminance
    
    if (brightness > bloomThreshold) {
        outColor = scene;  // Jasné - jdi do bloom
    } else {
        outColor = vec4(0.0);  // Tmavé - ignoruj
    }
}
```

---

## Luminance formule

```
luminance = 0.299 * R + 0.587 * G + 0.114 * B
```

Lidské oko vidí zelenou jasnější než modrou.

---

## Příklad

- Scene pixel: RGB(1.0, 1.0, 1.0) white
  - luminance = 1.0
  - > 0.6 → jde do bloom
  
- Scene pixel: RGB(0.3, 0.3, 0.3) tmavá
  - luminance = 0.3
  - < 0.6 → ignoruj
