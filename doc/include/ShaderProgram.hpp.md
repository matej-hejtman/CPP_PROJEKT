# ShaderProgram.hpp - Správa GPU shader programů

## Přehled
Třída `ShaderProgram` je RAII wrapper kolem OpenGL shader programu. Spravuje:
- Kompilaci shader souborů
- Linkování do programu
- Nastavování uniformů
- Lifecycle GPU programu

---

## Třída ShaderProgram

### Konstruktor a destruktor
```cpp
ShaderProgram() = default;    // Prázdný (invalid) program
~ShaderProgram();             // Smaže program pokud existuje
```

### Zakázané operace
```cpp
ShaderProgram(const ShaderProgram&) = delete;
ShaderProgram& operator=(const ShaderProgram&) = delete;
```

### Move semantika (povoleno)
```cpp
ShaderProgram(ShaderProgram&& other) noexcept;
ShaderProgram& operator=(ShaderProgram&& other) noexcept;
```

---

## Statické factory metody

### `ShaderProgram ShaderProgram::compute(const std::filesystem::path& path)`
Vytvoří compute shader program
- Kompiluje soubor `.comp`
- Linkuje do programu

### `ShaderProgram ShaderProgram::compute(const std::filesystem::path& path, std::string_view defines)`
Compute shader s preprocesorem `#define`
- Vloží `#define` příkazy před shader code
- Umožňuje podmíněnou kompilaci variant (leapfrog, pressure, atd.)

### `ShaderProgram ShaderProgram::graphics(const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath)`
Vytvoří graphics pipeline (vertex + fragment shader)

---

## Veřejné metody

### `void use() const`
Aktivuje program pro následné kreslení/výpočty

### `[[nodiscard]] GLint uniform(std::string_view name) const`
Zjistí lokaci uniformu v programu
- Cachuje výsledek (2. volání je O(1))

### Nastavení uniformů - podle lokace

```cpp
void setInt(GLint location, GLint value) const;
void setUInt(GLint location, GLuint value) const;
void setFloat(GLint location, GLfloat value) const;
void setMat4(GLint location, const float* value) const;
```

Příklad:
```cpp
auto loc = shader.uniform("myUniform");
shader.setInt(loc, 42);
```

### Nastavení uniformů - po jménu

```cpp
void setInt(std::string_view name, GLint value) const;
void setUInt(std::string_view name, GLuint value) const;
void setFloat(std::string_view name, GLfloat value) const;
void setMat4(std::string_view name, const float* value) const;
```

Příklad:
```cpp
shader.setFloat("damping", 0.985f);
shader.setMat4("viewProjection", matrix.data());
```

### `[[nodiscard]] GLuint id() const`
Vrátí OpenGL program ID

---

## Privátní membri

```cpp
GLuint m_id = 0;                              // OpenGL program ID
mutable std::unordered_map<std::string, GLint> m_uniforms;  // Cache lokací
```

---

## Workflow kompilace

```
1. Načti shader soubor (.vert, .frag, .comp)
2. Přidej #define příkazy (pokud jsou)
3. Zkompiluj shader → fragment shader object
4. Linkuj všechny shaders → program
5. Detach a smaž shader objekty
6. Vrať program ID
```

---

## Error handling

- Shader compile error: Čte `glGetShaderInfoLog` a vyhodí exception
- Link error: Čte `glGetProgramInfoLog` a vyhodí exception
- Neplatná lokace uniformu: Volá `glGetUniformLocation` (-1 = invalid)

---

## Typické užití

```cpp
// Compute shader
ShaderProgram sim = ShaderProgram::compute("shaders/simulate.comp", 
                                           "#define USE_LEAPFROG 1\n");
sim.use();
sim.setInt("particleCount", 100000);
sim.setFloat("dt", 0.0167f);
glDispatchCompute(128, 128, 1);

// Graphics shader
ShaderProgram render = ShaderProgram::graphics("shaders/particles.vert",
                                               "shaders/particles.frag");
render.use();
render.setMat4("viewProjection", vpMat.data());
render.setFloat("particleSize", 2.0f);
glDrawArrays(GL_POINTS, 0, particleCount);
```
