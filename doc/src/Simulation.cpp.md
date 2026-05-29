# Simulation.cpp - Jádro fyzikální simulace

## Přehled
Nejsložitější soubor. Spravuje:
- Alokaci GPU bufferů
- Spouštění compute shaderů (fyzika)
- Vykreslování částic
- Post-processing (bloom, trail, vignette)

---

## Privátní konstant

```cpp
constexpr GLuint positionTypeBinding = 0;    // Binding pointy pro buffery
constexpr GLuint cellHeadBinding = 1;
constexpr GLuint velocityBinding = 2;
// ... atd (10 bindings)
```

---

## Privátní funkce

### `groupsFor(count, groupSize)`

```cpp
GLuint groupsFor(std::uint64_t count, GLuint groupSize) {
    return static_cast<GLuint>((count + groupSize - 1) / groupSize);
}
```

Počítá počet work groups pro dispatch. Příklad:
- count = 100,000, groupSize = 256
- groupsFor = (100,000 + 256 - 1) / 256 = 391 groups

### `cellCount(const Config& config)`

```cpp
std::uint64_t cellCount(const Config& config) {
    auto r = static_cast<std::uint64_t>(config.gridResolution);
    return r * r * r;  // 64³ = 262,144
}
```

### `hasAnimatedCurves(const Config& config)`

Detekuje, jsou-li tam nějaké animované křivky

```cpp
// Vrátí true pokud se něco animuje
```

### `simulationVariantIndex(const Config& config)`

Vybere shader variantu

```cpp
std::uint32_t index = 
    (config.usePerSpeciesRadius ? 1u : 0u) |
    (config.enableLeapfrog ? 2u : 0u) |
    (config.pressureStrength > 0.0f ? 4u : 0u);
// Výsledek: 0-7 (8 variant)
```

---

## Konstruktor `Simulation::Simulation(...)`

```cpp
Simulation::Simulation(const Config& config, const filesystem::path& shaderDir)
    : m_buildGrid(ShaderProgram::compute(shaderDir / "build_grid.comp")),
      m_clearTouchedCells(...),
      // ... načti všechny shadery
{
    // Načti 8 variant simulačního shader
    for (uint32_t variant = 0; variant < 8; ++variant) {
        std::string defines = simulationDefines(variant);
        m_simulateBounded[variant] = 
            ShaderProgram::compute(shaderDir / "simulate_bounded.comp", defines);
        m_simulateWrap[variant] = 
            ShaderProgram::compute(shaderDir / "simulate_wrap.comp", defines);
    }
    
    createTimer();      // GPU timing queries
    cacheUniforms();    // Cachuj uniform lokace
    glGenVertexArrays(1, &m_vao);
    
    reset(config);      // Inicializuj buffery a data
}
```

---

## `reset(const Config& config)`

Resetuje simulaci - alokuje buffery, inicializuje částice

```cpp
// Smaž staré buffery pokud existují
if (m_allocatedParticles != 0) {
    // ...
}

// Alokuj GPU buffery
uint32_t particleCount = config.particleCount;
for (auto& buf : m_positionTypes) {
    buf.allocate(particleCount * 32, nullptr, GL_DYNAMIC_COPY);
}
for (auto& buf : m_velocities) {
    buf.allocate(particleCount * 32, nullptr, GL_DYNAMIC_COPY);
}
// ... atd

// Alokuj grid buffery
uint64_t cells = cellCount(config);
m_cellHeads.allocate(cells * 4, nullptr, GL_DYNAMIC_COPY);
// ... atd

// Generuj random počáteční data
std::vector<float> initialData = generateRandomParticles(config);
m_positionTypes[0].update(0, initialData.size() * 4, initialData.data());

// Bindings
m_positionTypes[0].bindBase(GL_SHADER_STORAGE_BUFFER, positionTypeBinding);
// ... bindings pro ostatní

m_readBuffer = 0;  // Který buffer čteme?
m_allocatedParticles = particleCount;
m_interactionsDirty = true;
m_speciesStyleDirty = true;
```

---

## `update(float dt, const Config& config)`

Spustí fyzikální simulaci

```cpp
// Upload změnám matice
if (m_interactionsDirty) {
    uploadInteractions(config);
    m_interactionsDirty = false;
}

if (m_speciesStyleDirty) {
    uploadSpeciesStyle(config);
    m_speciesStyleDirty = false;
}

// Simulation loop (fixed timestep)
m_simulationTimeMs += dt * 1000.0f;

int steps = 0;
while (m_simulationTimeAccumulator >= config.fixedTimeStep && 
       steps < config.maxSimulationStepsPerFrame) {
    
    // 1. Vyčisti akcelerace
    glUseProgram(0);  // No shader
    // ... atomicaly clear m_accelerations[m_readBuffer]
    
    // 2. Postav grid
    m_buildGrid.use();
    // ... set uniforms
    glDispatchCompute(groupsFor(config.particleCount, 256), 1, 1);
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
    
    // 3. Vyčisti touched cells flag
    m_clearTouchedCells.use();
    glDispatchCompute(groupsFor(cellCount(config), 256), 1, 1);
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
    
    // 4. Spusť simulaci (vyberi variantu)
    uint32_t variant = simulationVariantIndex(config);
    ShaderProgram& simShader = config.wrapWorld ? 
        m_simulateWrap[variant] : m_simulateBounded[variant];
    simShader.use();
    // ... set uniforms
    glDispatchCompute(groupsFor(config.particleCount, 256), 1, 1);
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
    
    // 5. Vyměň buffery
    m_readBuffer = 1 - m_readBuffer;
    
    m_simulationTimeAccumulator -= config.fixedTimeStep;
    steps++;
}

// Query GPU čas
glGetQueryObjectfv(m_timerQueries[m_timerIndex], GL_QUERY_RESULT, &m_lastGpuMs);
m_timerIndex = 1 - m_timerIndex;
```

---

## `render(...)`

Vykreslí částice s post-processing

```cpp
// Čisti screen
glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

// Vykresli částice do trail FBO (pokud je trail zapnuto)
if (config.trailDecay > 0.0f) {
    if (m_trailFbo == 0) {
        initTrailFbo(width, height);
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_trailFbo);
    drawParticles(viewProjection, config, width, height);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

// Vykresli do screen framebuffer
GLuint sceneTexture = renderSceneToTexture(viewProjection, config, width, height);

// Post-processing: Bloom
if (config.bloomStrength > 0.0f) {
    runBloom(sceneTexture, config, width, height);
}

// Finalizuj na screen
glBindFramebuffer(GL_FRAMEBUFFER, 0);
m_render.use();
m_render.setInt("screenTexture", 0);
glBindTextureUnit(0, sceneTexture);
glDrawArrays(GL_TRIANGLES, 0, 6);
```

---

## FBO inicializace

```cpp
void Simulation::initTrailFbo(int width, int height) {
    if (m_trailFbo != 0) return;  // Už máme
    
    glGenFramebuffers(1, &m_trailFbo);
    glGenTextures(1, &m_trailTex);
    
    glBindTexture(GL_TEXTURE_2D, m_trailTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, 
                 GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_trailFbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                           GL_TEXTURE_2D, m_trailTex, 0);
    
    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    assert(status == GL_FRAMEBUFFER_COMPLETE);
}
```

---

## Dvoj-bufferování

```
Frame N:
  Čti z buffer 0
  Piš do buffer 1
  m_readBuffer = 0

Frame N+1:
  Vyměň
  Čti z buffer 1
  Piš do buffer 0
  m_readBuffer = 1
```

Zajišťuje race condition-free zápis/čtení.

---

## Typické sekvence

### Start aplikace
```
konstruktor
  → alokuj buffery
  → nač shadery
  → reset s random daty

→ ready to simulate
```

### Update frame
```
update(dt, config)
  → checkmark dirty flags
  → upload changes
  → physics loop
    ├─ build grid
    ├─ clear accelerations
    ├─ simulate
    └─ swap buffers
  
render()
  → vykresli částice
  → post-processing
```

---

## Performance

- **Compute dispatch:** 391 groups × 256 threads = 100k částic
- **Grid:** 262k buněk (memory intensive)
- **Linked lists:** Efektivní traversal
- **Caching:** Uniform lokace cached (10× speed-up)

---

## Debugging

```cpp
if (config.enableGpuTiming) {
    glBeginQuery(GL_TIME_ELAPSED, timerQuery);
    // ... dispatch
    glEndQuery(GL_TIME_ELAPSED);
    
    GLint available = 0;
    glGetQueryObjectiv(timerQuery, GL_QUERY_RESULT_AVAILABLE, &available);
    if (available) {
        GLuint64 elapsed;
        glGetQueryObjectui64v(timerQuery, GL_QUERY_RESULT, &elapsed);
        printf("GPU time: %.2f ms\n", elapsed / 1000000.0);
    }
}
```

Měření GPU času pro profiling.
