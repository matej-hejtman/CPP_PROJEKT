# trail_blit.frag - Blit s trail efektem

## Přehled
Fragment shader, který **blituje** (kopíruje) obsah s trail efektem - zanechání stopy.

---

## Vstupy

```glsl
uniform float trailDecay;   // Jak rychle se stopa vytrácí (0-1)
uniform sampler2D screenTex; // Nový frame
uniform sampler2D lastFrameTex; // Předchozí frame
```

---

## Kód

```glsl
#version 430 core

in vec2 texCoord;
uniform float trailDecay;
uniform sampler2D screenTex;
uniform sampler2D lastFrameTex;
out vec4 FragColor;

void main() {
    vec3 screen = texture(screenTex, texCoord).rgb;
    vec3 lastFrame = texture(lastFrameTex, texCoord).rgb;
    
    // Kombinuj: nový frame + staré zanechané s decay
    vec3 result = screen + lastFrame * trailDecay;
    
    FragColor = vec4(result, 1.0);
}
```

---

## Trail decay

```
Frame 0: Nová částice (value = 1.0)
Frame 1: 1.0 * decay + nový = 1.0 * 0.95 + 1.0 = 1.95
Frame 2: 1.95 * 0.95 + nový = 1.85
...
Frame ∞: Asymptoticky se vytrácí
```

- `0.0` = žádný trail (jen nový frame)
- `0.5` = mírný trail
- `0.9` = dlouhý, viditelný trail

---

## Efekt

Částice zanechávají "stopu" za sebou.
Čím vyšší decay, tím delší stopa.

---

## Viz také

- **trail_fade.frag** - alternativní fade efekt
