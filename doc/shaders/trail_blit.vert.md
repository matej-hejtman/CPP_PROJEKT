# trail_blit.vert - Vertex shader pro trail efekt

## Přehled
Jednoduchy vertex shader pro vykreslení fullscreen quad se trail efektem.

---

## Výstup

```glsl
out vec2 texCoord;  // Texturové koordináty [0, 1]
```

---

## Kód

```glsl
#version 430 core

const vec2 positions[6] = vec2[] (
    vec2(-1, -1),
    vec2(1, -1),
    vec2(1, 1),
    vec2(-1, -1),
    vec2(1, 1),
    vec2(-1, 1)
);

const vec2 texCoords[6] = vec2[] (
    vec2(0, 0),
    vec2(1, 0),
    vec2(1, 1),
    vec2(0, 0),
    vec2(1, 1),
    vec2(0, 1)
);

void main() {
    gl_Position = vec4(positions[gl_VertexID], 0.0, 1.0);
    texCoord = texCoords[gl_VertexID];
}
```

---

## Fullscreen Quad

Vykresle 2 trojúhelníky (6 vertexů) pokrývající celou obrazovku:

```
(-1, 1)  -----  (1, 1)
  |  \          |
  |   \    2   |
  |    \       |
  | 1   \      |
  |       \    |
  |        \   |
(-1,-1)  -----  (1, -1)
```

---

## Použití

```cpp
glBindVertexArray(m_vao);  // Prázdný VAO
glDrawArrays(GL_TRIANGLES, 0, 6);  // 6 vertexů = fullscreen quad
```

Žádný buffer - pozice jsou hardcodované v shader!

---

## Fragment shader dostane

```glsl
in vec2 texCoord;  // [0,1] pro celou obrazovku
```

A może sample texture a aplikovat efekt.
