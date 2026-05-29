# bloom_blur.frag - Blur pro bloom efekt

## Přehled
Fragment shader, který **bluruje** obrázek - nezbytná část bloom effectu.
Implementuje separabilní Gaussian blur (optimalizovaný dvěma pass).

---

## Vstup

```glsl
uniform float bloomThreshold;
uniform bool horizontal;        // Horizontal (X) nebo vertical (Y) pass?
uniform sampler2D image;
```

---

## Kód

```glsl
#version 430 core

in vec2 texCoord;
uniform bool horizontal;
uniform sampler2D image;
out vec4 FragColor;

const float weight[5] = float[] (0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216);

void main() {
    vec2 tex_offset = 1.0 / textureSize(image, 0);  // Texel size
    vec3 result = texture(image, texCoord).rgb * weight[0];
    
    if(horizontal) {
        // Horizontal blur
        for(int i = 1; i < 5; ++i) {
            result += texture(image, texCoord + vec2(tex_offset.x * i, 0.0)).rgb * weight[i];
            result += texture(image, texCoord - vec2(tex_offset.x * i, 0.0)).rgb * weight[i];
        }
    } else {
        // Vertical blur
        for(int i = 1; i < 5; ++i) {
            result += texture(image, texCoord + vec2(0.0, tex_offset.y * i)).rgb * weight[i];
            result += texture(image, texCoord - vec2(0.0, tex_offset.y * i)).rgb * weight[i];
        }
    }
    
    FragColor = vec4(result, 1.0);
}
```

---

## Gaussian weights

```
weight[0] = 0.227027  (center)
weight[1] = 0.194595  (±1 texel)
weight[2] = 0.121622  (±2 texely)
weight[3] = 0.054054  (±3 texely)
weight[4] = 0.016216  (±4 texely)
```

Součet = 1.0 (normalizovaný)

---

## Separabilní blur

Místo 2D kernelu (5×5 = 25 sampleů):
- **Horizontal pass:** 9 sampleů (5 vlevo + center + 5 vpravo)
- **Vertical pass:** dalších 9 sampleů

**Celkem:** 18 místo 25 sampleů = o 28% méně práce!

---

## Typické použití v Simulation.cpp

```cpp
// Extract bright pixels
m_bloomExtract.use();
glDispatchCompute(...);  // Vytvoří bright texture

// Horizontal blur
m_bloomBlur.use();
m_bloomBlur.setInt("horizontal", 1);
glDispatchCompute(...);

// Vertical blur
m_bloomBlur.setInt("horizontal", 0);
glDispatchCompute(...);

// Composite back
m_bloomComposite.use();
glDispatchCompute(...);
```

---

## Quality

- **5 tap:** Dobrý balance - cítí se hladce, ne moc drahé
- **3 tap:** Rychlejší ale tvrdší
- **9 tap:** Měkčí ale dražší
