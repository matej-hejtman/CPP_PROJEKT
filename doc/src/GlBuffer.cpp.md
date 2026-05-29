# GlBuffer.cpp - Správa GPU bufferu

## Přehled
Implementace RAII wrapper kolem OpenGL shader storage bufferu. Spravuje alokaci, update a lifetime GPU paměti.

---

## Konstruktor

```cpp
GlBuffer::GlBuffer() {
    glGenBuffers(1, &m_id);
}
```

- Vytvoří nový GPU buffer (ID je přiřazeno OpenGL)
- `m_size = 0` (zatím není alokována paměť)

---

## Destruktor

```cpp
GlBuffer::~GlBuffer() {
    if (m_id != 0) {
        glDeleteBuffers(1, &m_id);
    }
}
```

- Uvolní buffer pokud existuje
- Bezpečnostní check: `m_id != 0` zabraňuje double-delete

---

## Move semantika

```cpp
GlBuffer::GlBuffer(GlBuffer&& other) noexcept
    : m_id(std::exchange(other.m_id, 0)), 
      m_size(std::exchange(other.m_size, 0)) {}

GlBuffer& GlBuffer::operator=(GlBuffer&& other) noexcept {
    if (this != &other) {
        if (m_id != 0) {
            glDeleteBuffers(1, &m_id);  // Smaž starý
        }
        m_id = std::exchange(other.m_id, 0);
        m_size = std::exchange(other.m_size, 0);
    }
    return *this;
}
```

**Důvod `std::exchange`:** Přesune ID do našeho objektu a nuluje "other".
Když se `other` destruuje, není co mazat (ID je již 0).

---

## Metody

### `allocate(GLsizeiptr size, const void* data, GLenum usage)`

```cpp
void GlBuffer::allocate(GLsizeiptr size, const void* data, GLenum usage) {
    m_size = size;
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_id);
    glBufferData(GL_SHADER_STORAGE_BUFFER, size, data, usage);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);  // Unbind
}
```

- Alokuje paměť na GPU
- `usage` hint: GL_STATIC_DRAW (nikdy se nemění), GL_DYNAMIC_COPY (měnit), atd.

### `update(GLintptr offset, GLsizeiptr size, const void* data)`

```cpp
void GlBuffer::update(GLintptr offset, GLsizeiptr size, const void* data) {
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_id);
    glBufferSubData(GL_SHADER_STORAGE_BUFFER, offset, size, data);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}
```

- Zaktualizuje část bufferu bez realokace
- Používá se pro dynamické změny (např. interakční matice)

### `bindBase(GLenum target, GLuint binding) const`

```cpp
void GlBuffer::bindBase(GLenum target, GLuint binding) const {
    glBindBufferBase(target, binding, m_id);
}
```

- Připojí buffer na binding point
- Compute shader pak přistupuje přes: `layout(binding = 0)`

---

## Typické užití v simulaci

```cpp
GlBuffer particles;
particles.allocate(100000 * 32, nullptr, GL_DYNAMIC_COPY);
particles.bindBase(GL_SHADER_STORAGE_BUFFER, 0);

// Později update:
std::vector<float> newData = ...;
particles.update(0, newData.size() * sizeof(float), newData.data());

// Compute shader přistupuje:
// layout(std430, binding = 0) buffer ParticleData { vec4 data[]; };
```

---

## RAII princip

```
Vytvoření:  glGenBuffers() ← ID přiřazeno
Zničení:    glDeleteBuffers() ← automaticky
```

Bez RAII bychom museli pamatovat na smazání. S RAII se to stane automaticky.

---

## Poznámky

1. **Binding 0-10:** Jsou vyhrazeny pro různé buffery (pozice, velocity, atd.)
2. **Unbind:** Po `glBufferData` a `glBufferSubData` se unbindou pro bezpečnost
3. **m_size:** Uchováváme si velikost pro debug a memory tracking
4. **Dvoufázová alokace:** Je to normální - create teď, allocate později
