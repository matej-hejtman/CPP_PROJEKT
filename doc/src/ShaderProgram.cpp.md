# ShaderProgram.cpp - Správa GPU shader programů

## Přehled
Implementace RAII wrapper kolem OpenGL shader programu. Spravuje:
- Čtení shader souborů
- Kompilaci shader kódu
- Linkování do programu
- Caching uniform lokací

---

## Privátní funkce

### `readText(const filesystem::path& path)`

```cpp
std::string readText(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Cannot open shader: " + path.string());
    }
    std::ostringstream ss;
    ss << input.rdbuf();
    return ss.str();
}
```

- Čte celý soubor do stringu
- Chyba: vyhodí exception

### `compile(GLenum stage, const path& path, string_view prefix)`

```cpp
GLuint compile(GLenum stage, const path& path, std::string_view prefix) {
    std::string source = readText(path);
    
    // Vlož #define příkazy pokud je prefix
    if (!prefix.empty()) {
        const std::string version = "#version 430 core\n";
        if (source.rfind(version, 0) == 0) {
            source.insert(version.size(), prefix);  // Po #version
        } else {
            source.insert(0, std::string(prefix));  // Na začátek
        }
    }
    
    // Zkompiluj
    const char* sourcePtr = source.c_str();
    GLuint shader = glCreateShader(stage);
    glShaderSource(shader, 1, &sourcePtr, nullptr);
    glCompileShader(shader);
    
    // Error check
    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok != GL_TRUE) {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::string log(length, '\0');
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        glDeleteShader(shader);
        throw std::runtime_error("Shader compile failed: " + path.string() + "\n" + log);
    }
    
    return shader;
}
```

- Kompiluje jeden shader (vertex, fragment, compute)
- Při chybě: přečte info log a vyhodí exception
- Prefix slouží k preprocesoru (`#define USE_LEAPFROG`)

### `link(const vector<GLuint>& shaders)`

```cpp
GLuint link(const std::vector<GLuint>& shaders) {
    GLuint program = glCreateProgram();
    
    // Attach všechny shaders
    for (GLuint shader : shaders) {
        glAttachShader(program, shader);
    }
    
    // Link program
    glLinkProgram(program);
    
    // Error check
    GLint ok = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (ok != GL_TRUE) {
        GLint length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
        std::string log(length, '\0');
        glGetProgramInfoLog(program, length, nullptr, log.data());
        glDeleteProgram(program);
        throw std::runtime_error("Program link failed:\n" + log);
    }
    
    // Detach a smaž shaders (už nejsou potřeba)
    for (GLuint shader : shaders) {
        glDetachShader(program, shader);
        glDeleteShader(shader);
    }
    
    return program;
}
```

- Linkuje seznam shader objektů do programu
- Detach a delete - už nejsou potřeba

---

## Destruktor

```cpp
ShaderProgram::~ShaderProgram() {
    if (m_id != 0) {
        glDeleteProgram(m_id);
    }
}
```

- Uvolní GPU program

---

## Move semantika

```cpp
ShaderProgram::ShaderProgram(ShaderProgram&& other) noexcept
    : m_id(std::exchange(other.m_id, 0)) {}

ShaderProgram& ShaderProgram::operator=(ShaderProgram&& other) noexcept {
    if (this != &other) {
        if (m_id != 0) {
            glDeleteProgram(m_id);
        }
        m_id = std::exchange(other.m_id, 0);
    }
    return *this;
}
```

- Bezpečný move - nulujeme old object

---

## Factory metody

### `ShaderProgram::compute(const path& path)`

```cpp
ShaderProgram ShaderProgram::compute(const std::filesystem::path& path) {
    return ShaderProgram(link({compile(GL_COMPUTE_SHADER, path)}));
}
```

- Zkompiluje `.comp` soubor
- Linkuje (jen jeden shader)

### `ShaderProgram::compute(const path& path, string_view defines)`

```cpp
ShaderProgram ShaderProgram::compute(const path& path, std::string_view defines) {
    return ShaderProgram(link({compile(GL_COMPUTE_SHADER, path, defines)}));
}
```

- Stejné, ale s `#define` prefix
- Umožňuje varianty (leapfrog, pressure, atd.)

### `ShaderProgram::graphics(const path& vertPath, const path& fragPath)`

```cpp
ShaderProgram ShaderProgram::graphics(const path& vertPath, const path& fragPath) {
    return ShaderProgram(link({
        compile(GL_VERTEX_SHADER, vertPath),
        compile(GL_FRAGMENT_SHADER, fragPath)
    }));
}
```

- Zkompiluje vertex a fragment
- Linkuje dohromady

---

## Uniform cache

### `GLint uniform(string_view name) const`

```cpp
GLint ShaderProgram::uniform(std::string_view name) const {
    const std::string key(name);
    
    // Cachované? Vrať
    if (const auto it = m_uniforms.find(key); it != m_uniforms.end()) {
        return it->second;
    }
    
    // Není - zjisti a cachuj
    GLint location = glGetUniformLocation(m_id, key.c_str());
    m_uniforms.emplace(key, location);
    return location;
}
```

- Cachuje lookup - O(1) od 2. volání
- Mapuje string na lokaci

---

## Nastavení uniformů

```cpp
void setInt(GLint loc, GLint val) const {
    if (loc >= 0) glUniform1i(loc, val);
}

void setUInt(GLint loc, GLuint val) const {
    if (loc >= 0) glUniform1ui(loc, val);
}

void setFloat(GLint loc, GLfloat val) const {
    if (loc >= 0) glUniform1f(loc, val);
}

void setMat4(GLint loc, const float* val) const {
    if (loc >= 0) glUniformMatrix4fv(loc, 1, GL_FALSE, val);
}

// Overloads s jménem (vnitř volají uniform() cache)
void setInt(string_view name, GLint val) const {
    setInt(uniform(name), val);
}
```

- Overloads: podle lokace nebo podle jména
- Safety check: `loc >= 0` zabraňuje chybě

---

## Typické použití

```cpp
// Compile
ShaderProgram sim = ShaderProgram::compute("simulate.comp", 
                                           "#define USE_LEAPFROG 1\n");

// Use & set uniforms
sim.use();
sim.setInt("particleCount", 100000);
sim.setFloat("dt", 0.0167f);
sim.setMat4("viewProj", vpMat.data());

// Dispatch
glDispatchCompute(100, 100, 1);
```

---

## Error handling

- **Compile error:** Info log se vytiskne do stderr, exception se vyhodí
- **Link error:** Stejně
- **Neplatný uniform:** Vrátí -1, ale nepřerušuje program (graceful fail)
