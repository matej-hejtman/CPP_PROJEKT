# trail_fade.frag - Fade efekt pro trail

## Přehled
Fragment shader, který **vytrácí** trail efekt - alternativa k trail_blit.

---

## Vstupy

```glsl
uniform float trailDecay;   // Rychlost vymizení
uniform sampler2D screenTex; // Aktuální frame
```

---

## Kód

```glsl
#version 430 core

in vec2 texCoord;
uniform float trailDecay;
uniform sampler2D screenTex;
out vec4 FragColor;

void main() {
    vec3 color = texture(screenTex, texCoord).rgb;
    
    // Jednoduše zeslab všechny pixely
    color *= trailDecay;
    
    FragColor = vec4(color, 1.0);
}
```

---

## Rozdíl od trail_blit.frag

- **trail_blit:** screen + (lastFrame × decay)
  - Kombinuje 2 frames
  - Trail se postupně vytrácej

- **trail_fade:** Just screen × decay
  - Jen jeden frame
  - Všechno postupně tmavne
  - Jednodušší, levnější

---

## Efekt

Všechny stopy si postupně ztemňují a mizí.
