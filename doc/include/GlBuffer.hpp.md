# GlBuffer.hpp - Správa GPU bufferu

## Přehled
Třída `GlBuffer` je **RAII wrapper** kolem OpenGL shader storage bufferu. Spravuje alokaci, update a binding GPU paměti.

---

## Třída GlBuffer

### Konstruktor a destruktor
```cpp
GlBuffer();              // Alokuje nový GPU buffer
~GlBuffer();             // Uvolní buffer pokud existuje
```

### Zakázané operace
```cpp
GlBuffer(const GlBuffer&) = delete;              // Kopírování - Ne (nebezpečné)
GlBuffer& operator=(const GlBuffer&) = delete;   // Přiřazování - Ne
```

### Move semantika (povoleno)
```cpp
GlBuffer(GlBuffer&& other) noexcept;            // Přesunout jiný buffer sem
GlBuffer& operator=(GlBuffer&& other) noexcept; // Přesunout jiný sem
```

---

## Veřejné metody

### `void allocate(GLsizeiptr size, const void* data, GLenum usage)`
- Alokuje paměť na GPU
- `size` - kolik bytů
- `data` - inicializační data (nullptr = neinicializován)
- `usage` - hint jak se bude používat (GL_STATIC_DRAW, GL_DYNAMIC_DRAW, atd.)

### `void update(GLintptr offset, GLsizeiptr size, const void* data)`
- Zaktualizuje část bufferu
- `offset` - od jakého bytu začít
- `size` - kolik bytů
- `data` - nová data

### `void bindBase(GLenum target, GLuint binding) const`
- Připojí buffer k binding pointu
- Používá se v compute shaderech pro SSBO (Shader Storage Buffer Object)

### `[[nodiscard]] GLuint id() const`
- Vrátí OpenGL ID bufferu

### `[[nodiscard]] GLsizeiptr size() const`
- Vrátí velikost alokované paměti v bytech

---

## Typické užití

```cpp
// Vytvořit buffer
GlBuffer particles;

// Alokovat na GPU (100k částic × 32 bytů = 3.2 MB)
std::vector<float> data = {...};
particles.allocate(data.size() * sizeof(float), data.data(), GL_DYNAMIC_COPY);

// Připojit k bindingu
particles.bindBase(GL_SHADER_STORAGE_BUFFER, 0);  // Binding 0

// Později zaktualizovat data
std::vector<float> newData = {...};
particles.update(0, newData.size() * sizeof(float), newData.data());

// Destruktor automaticky uvolní (RAII)
```

---

## Architektura

```
GlBuffer
├── m_id (GLuint)      - OpenGL buffer handle
└── m_size (GLsizeiptr) - velikost v bytech

Lifecycle:
  new GlBuffer()
  → glGenBuffers()
  → m_id ≠ 0

  allocate()
  → glBindBuffer()
  → glBufferData()

  update()
  → glBindBuffer()
  → glBufferSubData()

  ~GlBuffer()
  → glDeleteBuffers()
  → m_id = 0
```
