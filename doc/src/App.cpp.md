# App.cpp - Hlavní aplikační logika

## Přehled
Největší soubor. Obsahuje:
- Inicializaci aplikace (GLFW, ImGui, OpenGL)
- Hlavní smyčku
- UI logiku (ImGui panely)
- Event handling

---

## Privátní callback

```cpp
void glfwErrorCallback(int code, const char* description) {
    std::cerr << "GLFW error " << code << ": " << description << '\n';
}
```

Při GLFW chybě se vypíše stderr.

---

## Privátní UI helpers

### `sliderInputInt` / `sliderInputFloat`

Kombinované slider + textové pole v ImGui

```cpp
bool sliderInputInt(const char* label, int& value, int minValue, int maxValue) {
    bool changed = false;
    ImGui::PushID(label);
    ImGui::TextUnformatted(label);
    ImGui::SameLine(135.0f);
    ImGui::SetNextItemWidth(220.0f);
    changed |= ImGui::SliderInt("##slider", &value, minValue, maxValue);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(95.0f);
    changed |= ImGui::InputInt("##input", &value);
    value = std::clamp(value, minValue, maxValue);
    ImGui::PopID();
    return changed;
}
```

### `recommendedGridResolution(float worldRadius, float maxRadius)`

Kalkuluje vhodnou grid velikost

```cpp
std::uint32_t recommendedGridResolution(float worldRadius, float maxRadius) {
    float diameter = worldRadius * 2.0f;
    float safeRadius = std::max(maxRadius, 0.000001f);
    auto recommended = static_cast<uint32_t>(std::lround(diameter / safeRadius));
    return std::clamp(recommended, 8u, 128u);
}
```

Logika: každá buňka by měla mít velikost ~maxRadius

---

## Konstruktor `App::App(filesystem::path rootDir)`

```cpp
App::App(std::filesystem::path rootDir)
    : m_rootDir(std::move(rootDir)),
      m_config(loadConfig(m_rootDir / "config/default.json")) {
    initWindow();
    initImGui();
    refreshPresets();
    refreshSessions();
    m_camera = std::make_unique<Camera>(m_config.worldRadius);
    m_simulation = std::make_unique<Simulation>(m_config, m_rootDir / "shaders");
}
```

Kroky:
1. Ulož root dir
2. Nač default config z JSON
3. Inicializuj GLFW + OpenGL
4. Inicializuj ImGui
5. Nač dostupné presets a sessions
6. Vytvoř kameru a simulaci

---

## `initWindow()`

Inicializace GLFW a OpenGL

```cpp
// Nastav GLFW error callback
glfwSetErrorCallback(glfwErrorCallback);

// Inicializuj GLFW
glfwInit();

// Nápovědy pro nové okno
glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
glfwWindowHint(GLFW_SAMPLES, 4);  // MSAA 4x
glfwWindowHint(GLFW_VISIBLE, GLFW_TRUE);

// Vytvoř okno
m_window = glfwCreateWindow(m_config.windowWidth, m_config.windowHeight, 
                            "3D Particle Life", nullptr, nullptr);

// Nastav na aktuální context
glfwMakeContextCurrent(m_window);
glfwSwapInterval(0);  // Bez vsync (volný běh)

// Nač OpenGL funkce (GLAD)
gladLoadGL();

// Nastav scroll callback
glfwSetWindowUserPointer(m_window, this);
glfwSetScrollCallback(m_window, scrollCallback);
```

---

## `initImGui()`

Inicializace ImGui

```cpp
ImGui::CreateContext();
ImGui::StyleColorsDark();

ImGui_ImplGlfw_InitForOpenGL(m_window, true);
ImGui_ImplOpenGL3_Init("#version 430 core");
```

---

## `run()`

Hlavní smyčka aplikace

```cpp
while (!glfwWindowShouldClose(m_window)) {
    auto now = std::chrono::high_resolution_clock::now();
    float dt = std::chrono::duration<float>(now - lastTime).count();
    lastTime = now;
    
    // Zpracuj vstup
    m_camera->handleInput(m_window, dt, false, false);
    
    // Aktualizuj simulaci
    m_simulationTimeAccumulator += dt * m_config.timeScale;
    
    if (m_requestReset) {
        resetSimulation();
    }
    
    // Compute
    m_simulation->update(dt, m_config);
    
    // Render
    int w, h;
    glfwGetWindowSize(m_window, &w, &h);
    glViewport(0, 0, w, h);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    float aspect = (float)w / h;
    auto vpMat = m_camera->viewProjection(aspect);
    m_simulation->render(vpMat.data(), m_config, w, h);
    
    // UI
    float frameMs = dt * 1000.0f;
    drawUi(frameMs);
    
    // Finalizuj frame
    glfwSwapBuffers(m_window);
    glfwPollEvents();
}
```

---

## `drawUi(float frameMs)`

Vykreslení ImGui panelu

Obsahuje:
- **Simulace:** Pauza, reset, FPS, GPU čas
- **Konfigurace:** Všechny parametry (sliders, inputy)
- **Efekty:** Bloom, trail, vignette
- **Interakce:** Matrix editor
- **Presets/Sessions:** Uložit/načíst

Pseudokód:

```cpp
ImGui::Begin("Particle Life");

// FPS info
ImGui::Text("FPS: %.0f, GPU: %.2f ms", 1.0f/frameMs, sim->lastGpuMs());

// Buttons
if (ImGui::Button("Reset")) m_requestReset = true;
if (ImGui::Button("Pause")) m_paused = !m_paused;

// Sliders
sliderInputInt("Particle Count", config.particleCount, 100, 1000000);
sliderInputFloat("Force Scale", config.forceScale, 0.1f, 100.0f);

// Matrix editor
ImGui::Text("Interactions:");
for (int i = 0; i < config.speciesCount; ++i) {
    for (int j = 0; j < config.speciesCount; ++j) {
        float val = config.interactions[i*16 + j];
        if (ImGui::SliderFloat("##", &val, -1.0f, 1.0f)) {
            config.interactions[i*16 + j] = val;
            m_configDirty = true;
        }
    }
}

// Presets
ImGui::Combo("Preset", &selectedPreset, presets);

// Sessions
ImGui::Combo("Session", &selectedSession, sessions);

ImGui::End();
```

---

## `resetSimulation()`

```cpp
void App::resetSimulation() {
    m_simulation->reset(m_config);
    m_simulationTimeAccumulator = 0.0f;
    m_requestReset = false;
}
```

---

## Ostatní privátní metody

```cpp
void refreshPresets();      // Nač seznam .json z config/
void refreshSessions();     // Nač seznam .session souborů
```

---

## Destruktor

```cpp
App::~App() {
    m_simulation.reset();   // Smaž simulaci
    m_camera.reset();       // Smaž kameru
    
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    
    if (m_window != nullptr) {
        glfwDestroyWindow(m_window);
    }
    
    glfwTerminate();
}
```

Destruktory v opačném pořadí (reverse order).

---

## Klíčové členy

```cpp
Config m_config;                    // Aktuální konfigurace
GLFWwindow* m_window;               // GLFW okno
unique_ptr<Camera> m_camera;        // Kamera
unique_ptr<Simulation> m_simulation; // Simulace

bool m_paused;                      // Pauza?
bool m_configDirty;                 // Config se změnil?
bool m_requestReset;                // Reset?
```

---

## Event flow

```
Main loop (run())
  ├─ Zpracuj vstup (camera.handleInput)
  ├─ Aktualizuj simulaci (simulation.update)
  ├─ Vykresli scénu (simulation.render)
  ├─ Vykresli UI (drawUi)
  ├─ Vyměň buffery (glfwSwapBuffers)
  └─ Čekej na eventy (glfwPollEvents)
```
