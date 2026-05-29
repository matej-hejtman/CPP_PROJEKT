# particles.frag - Fragment shader pro vykreslování částic

## Přehled
Fragment shader, který **obarvuje každý pixel částice**. Jednoduše: vezmi barvu a průhlednost, vykresli.

---

## Vstupy

```glsl
in VS_OUT {
    vec3 color;      // RGB barva ze species
    float alpha;     // Průhlednost
} fs_in;
```

---

## Výstup

```glsl
out vec4 out_color;  // rgba výsledná barva pixelu
```

---

## Kód

```glsl
#version 430 core

in VS_OUT {
    vec3 color;
    float alpha;
} fs_in;

out vec4 out_color;

void main() {
    // Barva = barva druhu s průhledností
    out_color = vec4(fs_in.color, fs_in.alpha);
}
```

---

## Tak jednoduché?

Ano! Vzhledem k tomu, že:

1. **Point sprite:** GPU automaticky rasterizuje kruh (nebo čtverec se setřeným okrajem)
2. **Additive blending:** Aplikace nastaví glBlendFunc(GL_ONE, GL_ONE)
   - Znamená: barva pixelu = stávající + nová (bez alpha testu)
   - Více částic = jasnější (přirozené osvětlení)

3. **Alpha:** Účastní se blending: `outRGB += inRGB * inAlpha`

---

## Pokročilé variace

### S anti-aliassingem (kruh)
```glsl
void main() {
    // Ztratil bychom gl_PointCoord, což je [0,1] v rámci point sprite
    vec2 pos = 2.0 * gl_PointCoord - 1.0;  // [-1, 1]
    float dist = length(pos);
    
    if (dist > 1.0) discard;  // Mimo kruh - zahod pixel
    
    float alpha = fs_in.alpha * (1.0 - dist);  // Fade na okrajích
    out_color = vec4(fs_in.color, alpha);
}
```

### S glowem (bloom)
```glsl
void main() {
    float brightness = length(fs_in.color);  // Jak jasná je barva?
    
    if (brightness > 0.7) {
        // Jasné = extra glow
        out_color = vec4(fs_in.color * 2.0, fs_in.alpha);
    } else {
        out_color = vec4(fs_in.color, fs_in.alpha);
    }
}
```

---

## Blending v aplikaci

```cpp
// V App.cpp při renderingu:
glBlendFunc(GL_ONE, GL_ONE);        // Additive blending
glBlendEquation(GL_FUNC_ADD);       // Sčítání barev
glDrawArrays(GL_POINTS, 0, count);  // Vykresli body
```

---

## Výsledek

Sada bodů (point sprites) s barvami druhů.
Když se navzájem překrývají, barvy se sčítají (glow efekt).
