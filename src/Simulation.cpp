#include "ParticleLife/Simulation.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace pl {
namespace {

constexpr GLuint positionTypeBinding = 0;
constexpr GLuint cellHeadBinding = 1;
constexpr GLuint velocityBinding = 2;
constexpr GLuint interactionBinding = 3;
constexpr GLuint speciesStyleBinding = 4;
constexpr GLuint positionTypeWriteBinding = 5;
constexpr GLuint particleNextBinding = 6;
constexpr GLuint velocityWriteBinding = 7;
constexpr GLuint accelerationBinding = 8;
constexpr GLuint accelerationWriteBinding = 9;
constexpr GLuint touchedCellBinding = 10;
constexpr GLuint touchedCountBinding = 11;

[[nodiscard]] GLuint groupsFor(std::uint64_t count, GLuint groupSize) {
    return static_cast<GLuint>((count + groupSize - 1) / groupSize);
}

[[nodiscard]] std::uint64_t cellCount(const Config& config) {
    const auto r = static_cast<std::uint64_t>(config.gridResolution);
    return r * r * r;
}

[[nodiscard]] bool hasAnimatedCurves(const Config& config) {
    for (std::size_t i = 0; i < interactionMatrixSize; ++i) {
        const std::size_t count = std::min<std::size_t>(config.interactionCurvePointCounts[i],
                                                        interactionCurvePointCapacity);
        if (count < 2) {
            continue;
        }
        const std::size_t base = i * interactionCurvePointCapacity;
        const float firstValue = config.interactionCurveValues[base];
        for (std::size_t p = 1; p < count; ++p) {
            if (std::abs(config.interactionCurveValues[base + p] - firstValue) > 1e-5f) {
                return true;
            }
        }
    }
    return false;
}


[[nodiscard]] std::uint32_t simulationVariantIndex(const Config& config) {
    return (config.usePerSpeciesRadius ? 1u : 0u) |
        (config.enableLeapfrog ? 2u : 0u) |
        (config.pressureStrength > 0.0f ? 4u : 0u);
}

[[nodiscard]] std::string simulationDefines(std::uint32_t variant) {
    std::string defines;
    defines += ((variant & 1u) != 0u) ? "#define USE_PER_SPECIES_RADIUS 1\n" : "#define USE_PER_SPECIES_RADIUS 0\n";
    defines += ((variant & 2u) != 0u) ? "#define USE_LEAPFROG 1\n" : "#define USE_LEAPFROG 0\n";
    defines += ((variant & 4u) != 0u) ? "#define USE_PRESSURE 1\n" : "#define USE_PRESSURE 0\n";
    return defines;
}

}

Simulation::Simulation(const Config& config, const std::filesystem::path& shaderDir)
    : m_buildGrid(ShaderProgram::compute(shaderDir / "build_grid.comp")),
      m_clearTouchedCells(ShaderProgram::compute(shaderDir / "clear_touched_cells.comp")),
      m_render(ShaderProgram::graphics(shaderDir / "particles.vert", shaderDir / "particles.frag")),
      m_trailBlit(ShaderProgram::graphics(shaderDir / "trail_blit.vert", shaderDir / "trail_blit.frag")),
      m_trailFade(ShaderProgram::graphics(shaderDir / "trail_blit.vert", shaderDir / "trail_fade.frag")),
      m_bloomExtract(ShaderProgram::graphics(shaderDir / "trail_blit.vert", shaderDir / "bloom_extract.frag")),
      m_bloomBlur(ShaderProgram::graphics(shaderDir / "trail_blit.vert", shaderDir / "bloom_blur.frag")),
      m_bloomComposite(ShaderProgram::graphics(shaderDir / "trail_blit.vert", shaderDir / "bloom_composite.frag")) {
    for (std::uint32_t variant = 0; variant < m_simulateBounded.size(); ++variant) {
        const std::string defines = simulationDefines(variant);
        m_simulateBounded[variant] = ShaderProgram::compute(shaderDir / "simulate_bounded.comp", defines);
        m_simulateWrap[variant] = ShaderProgram::compute(shaderDir / "simulate_wrap.comp", defines);
    }
    createTimer();
    cacheUniforms();
    glGenVertexArrays(1, &m_vao);
    reset(config);
}

Simulation::~Simulation() {
    destroyTrailFbo();
    destroyBloomFbos();
    if (m_timerQueries[0] != 0) {
        glDeleteQueries(static_cast<GLsizei>(m_timerQueries.size()), m_timerQueries.data());
    }
    if (m_vao != 0) {
        glDeleteVertexArrays(1, &m_vao);
    }
}

void Simulation::createTimer() {
    glGenQueries(static_cast<GLsizei>(m_timerQueries.size()), m_timerQueries.data());
}

void Simulation::cacheUniforms() {
    m_buildGridUniforms.particleCount = m_buildGrid.uniform("uParticleCount");
    m_buildGridUniforms.gridResolution = m_buildGrid.uniform("uGridResolution");
    m_buildGridUniforms.worldRadius = m_buildGrid.uniform("uWorldRadius");
    m_buildGridUniforms.invWorldSize = m_buildGrid.uniform("uInvWorldSize");
    m_clearTouchedUniforms.touchedCount = m_clearTouchedCells.uniform("uTouchedCount");

    auto cacheSim = [](ShaderProgram& program) {
        SimUniforms uniforms{};
        uniforms.particleCount = program.uniform("uParticleCount");
        uniforms.speciesCount = program.uniform("uSpeciesCount");
        uniforms.gridResolution = program.uniform("uGridResolution");
        uniforms.worldRadius = program.uniform("uWorldRadius");
        uniforms.minRadius = program.uniform("uMinRadius");
        uniforms.maxRadius = program.uniform("uMaxRadius");
        uniforms.maxRadius2 = program.uniform("uMaxRadius2");
        uniforms.minRadiusInv = program.uniform("uMinRadiusInv");
        uniforms.radiusRangeInv = program.uniform("uRadiusRangeInv");
        uniforms.invWorldSize = program.uniform("uInvWorldSize");
        uniforms.reach = program.uniform("uReach");
        uniforms.repulsionStrength = program.uniform("uRepulsionStrength");
        uniforms.forceScale = program.uniform("uForceScale");
        uniforms.damping = program.uniform("uDamping");
        uniforms.maxVelocity = program.uniform("uMaxVelocity");
        uniforms.enableVelocityClamp = program.uniform("uEnableVelocityClamp");
        uniforms.boundaryBounce = program.uniform("uBoundaryBounce");
        uniforms.useLeapfrog = program.uniform("uUseLeapfrog");
        uniforms.usePerSpeciesRadius = program.uniform("uUsePerSpeciesRadius");
        uniforms.pressureStrength = program.uniform("uPressureStrength");
        uniforms.dt = program.uniform("uDt");
        return uniforms;
    };
    for (std::size_t i = 0; i < m_simulateBounded.size(); ++i) {
        m_boundedUniforms[i] = cacheSim(m_simulateBounded[i]);
        m_wrapUniforms[i] = cacheSim(m_simulateWrap[i]);
    }

    m_renderUniforms.viewProjection = m_render.uniform("uViewProjection");
    m_renderUniforms.particleSize = m_render.uniform("uParticleSize");
    m_renderUniforms.viewportHeight = m_render.uniform("uViewportHeight");
    m_renderUniforms.speciesCount = m_render.uniform("uSpeciesCount");
    m_renderUniforms.renderStride = m_render.uniform("uRenderStride");

    m_trailUniforms.decay = m_trailBlit.uniform("uDecay");
    m_trailUniforms.screenTex = m_trailBlit.uniform("uScreenTex");

    m_bloomUniforms.threshold = m_bloomExtract.uniform("uThreshold");
    m_bloomUniforms.image = m_bloomExtract.uniform("uImage");
    m_bloomUniforms.horizontal = m_bloomBlur.uniform("uHorizontal");
    m_bloomUniforms.strength = m_bloomComposite.uniform("uStrength");

    m_trailPostUniforms.chromaticAberration = m_trailBlit.uniform("uChromaticAberration");
    m_trailPostUniforms.vignetteStrength = m_trailBlit.uniform("uVignetteStrength");
    m_trailPostUniforms.vignetteRadius = m_trailBlit.uniform("uVignetteRadius");
    m_bloomPostUniforms.chromaticAberration = m_bloomComposite.uniform("uChromaticAberration");
    m_bloomPostUniforms.vignetteStrength = m_bloomComposite.uniform("uVignetteStrength");
    m_bloomPostUniforms.vignetteRadius = m_bloomComposite.uniform("uVignetteRadius");
}

void Simulation::reset(const Config& config) {
    const auto cells = cellCount(config);

    std::mt19937 rng(config.seed);
    const float spawnRadius = config.worldRadius * config.spawnRadiusScale;
    std::uniform_real_distribution<float> pos(-spawnRadius, spawnRadius);
    std::uniform_real_distribution<float> vel(-config.initialSpeed, config.initialSpeed);
    std::uniform_int_distribution<int> fallbackType(0, static_cast<int>(config.speciesCount - 1));

    std::vector<Particle> particles(config.particleCount);
    std::uint32_t cursor = 0;
    for (std::uint32_t species = 0; species < config.speciesCount && cursor < config.particleCount; ++species) {
        const std::uint32_t count = std::min(config.speciesParticleCounts[species],
                                             config.particleCount - cursor);
        for (std::uint32_t i = 0; i < count; ++i) {
            particles[cursor++] = Particle{
                pos(rng), pos(rng), pos(rng), static_cast<float>(species),
                vel(rng), vel(rng), vel(rng), 0.0f,
            };
        }
    }
    while (cursor < config.particleCount) {
        particles[cursor++] = Particle{
            pos(rng), pos(rng), pos(rng), static_cast<float>(fallbackType(rng)),
            vel(rng), vel(rng), vel(rng), 0.0f,
        };
    }
    std::shuffle(particles.begin(), particles.end(), rng);

    std::vector<std::array<float, 4>> positionTypes(particles.size());
    std::vector<std::array<float, 4>> velocities(particles.size());
    for (std::size_t i = 0; i < particles.size(); ++i) {
        positionTypes[i] = {particles[i].px, particles[i].py, particles[i].pz, particles[i].type};
        velocities[i] = {particles[i].vx, particles[i].vy, particles[i].vz, particles[i].pad};
    }

    const auto particleBytes = static_cast<GLsizeiptr>(particles.size() * sizeof(float) * 4);
    m_positionTypes[0].allocate(particleBytes, positionTypes.data(), GL_DYNAMIC_DRAW);
    m_positionTypes[1].allocate(particleBytes, positionTypes.data(), GL_DYNAMIC_DRAW);
    m_velocities[0].allocate(particleBytes, velocities.data(), GL_DYNAMIC_DRAW);
    m_velocities[1].allocate(particleBytes, velocities.data(), GL_DYNAMIC_DRAW);
    const auto accelBytes = static_cast<GLsizeiptr>(config.particleCount * sizeof(float) * 4);
    m_accelerations[0].allocate(accelBytes, nullptr, GL_DYNAMIC_DRAW);
    m_accelerations[1].allocate(accelBytes, nullptr, GL_DYNAMIC_DRAW);
    m_cellHeads.allocate(static_cast<GLsizeiptr>(cells * sizeof(GLuint)), nullptr, GL_DYNAMIC_DRAW);
    m_particleNext.allocate(static_cast<GLsizeiptr>(config.particleCount * sizeof(GLuint)), nullptr, GL_DYNAMIC_DRAW);
    m_touchedCells.allocate(static_cast<GLsizeiptr>(cells * sizeof(GLuint)), nullptr, GL_DYNAMIC_DRAW);
    m_touchedCount.allocate(static_cast<GLsizeiptr>(sizeof(GLuint)), nullptr, GL_DYNAMIC_DRAW);
    for (std::size_t i = 0; i < interactionMatrixSize; ++i) {
        m_evaluatedInteractions[i] = evaluateInteractionCurve(config, i, 0.0f);
        m_evaluatedInteractions[interactionMatrixSize + i] = config.interactionRadii[i];
    }
    m_interactions.allocate(static_cast<GLsizeiptr>(m_evaluatedInteractions.size() * sizeof(float)),
                            m_evaluatedInteractions.data(), GL_DYNAMIC_DRAW);
    std::array<float, 64> style = config.speciesColors;
    for (std::size_t i = 0; i < 16; ++i) {
        style[i * 4 + 3] = config.speciesVisible[i] != 0 ? config.particleAlpha : 0.0f;
    }
    m_speciesStyle.allocate(static_cast<GLsizeiptr>(style.size() * sizeof(float)),
                            style.data(), GL_DYNAMIC_DRAW);
    m_readBuffer = 0;
    m_positionTypes[m_readBuffer].bindBase(GL_SHADER_STORAGE_BUFFER, positionTypeBinding);
    m_velocities[m_readBuffer].bindBase(GL_SHADER_STORAGE_BUFFER, velocityBinding);
    m_positionTypes[1 - m_readBuffer].bindBase(GL_SHADER_STORAGE_BUFFER, positionTypeWriteBinding);
    m_velocities[1 - m_readBuffer].bindBase(GL_SHADER_STORAGE_BUFFER, velocityWriteBinding);
    m_accelerations[m_readBuffer].bindBase(GL_SHADER_STORAGE_BUFFER, accelerationBinding);
    m_accelerations[1 - m_readBuffer].bindBase(GL_SHADER_STORAGE_BUFFER, accelerationWriteBinding);
    m_cellHeads.bindBase(GL_SHADER_STORAGE_BUFFER, cellHeadBinding);
    m_particleNext.bindBase(GL_SHADER_STORAGE_BUFFER, particleNextBinding);
    m_touchedCells.bindBase(GL_SHADER_STORAGE_BUFFER, touchedCellBinding);
    m_touchedCount.bindBase(GL_SHADER_STORAGE_BUFFER, touchedCountBinding);
    m_interactions.bindBase(GL_SHADER_STORAGE_BUFFER, interactionBinding);
    m_speciesStyle.bindBase(GL_SHADER_STORAGE_BUFFER, speciesStyleBinding);

    const GLuint invalid = 0xFFFFFFFFu;
    const GLuint zero = 0u;
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_cellHeads.id());
    glClearBufferData(GL_SHADER_STORAGE_BUFFER, GL_R32UI, GL_RED_INTEGER, GL_UNSIGNED_INT, &invalid);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_touchedCount.id());
    glClearBufferData(GL_SHADER_STORAGE_BUFFER, GL_R32UI, GL_RED_INTEGER, GL_UNSIGNED_INT, &zero);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

    m_allocatedParticles = config.particleCount;
    m_allocatedCells = cells;
    m_hasAnimatedCurves = hasAnimatedCurves(config);
    m_interactionsDirty = false;
    m_speciesStyleDirty = false;
    m_simulationTimeMs = 0.0f;
    clearAccelerations();
}

void Simulation::uploadInteractions(const Config& config) {
    for (std::size_t i = 0; i < interactionMatrixSize; ++i) {
        m_evaluatedInteractions[i] = evaluateInteractionCurve(config, i, m_simulationTimeMs);
        m_evaluatedInteractions[interactionMatrixSize + i] = config.interactionRadii[i];
    }
    m_interactions.update(0, static_cast<GLsizeiptr>(m_evaluatedInteractions.size() * sizeof(float)),
                          m_evaluatedInteractions.data());
    m_interactionsDirty = false;
}

void Simulation::uploadSpeciesStyle(const Config& config) {
    std::array<float, 64> style = config.speciesColors;
    for (std::size_t i = 0; i < 16; ++i) {
        style[i * 4 + 3] = config.speciesVisible[i] != 0 ? config.particleAlpha : 0.0f;
    }
    m_speciesStyle.update(0, static_cast<GLsizeiptr>(style.size() * sizeof(float)),
                          style.data());
    m_speciesStyleDirty = false;
}

void Simulation::markInteractionsDirty() {
    m_interactionsDirty = true;
}

void Simulation::markSpeciesStyleDirty() {
    m_speciesStyleDirty = true;
}

void Simulation::clearAccelerations() {
    const GLfloat zero[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_accelerations[0].id());
    glClearBufferData(GL_SHADER_STORAGE_BUFFER, GL_RGBA32F, GL_RGBA, GL_FLOAT, zero);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_accelerations[1].id());
    glClearBufferData(GL_SHADER_STORAGE_BUFFER, GL_RGBA32F, GL_RGBA, GL_FLOAT, zero);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
}

void Simulation::randomize(Config& config) {
    ++config.seed;
    randomizeInteractions(config);
    markInteractionsDirty();
}


std::vector<float> Simulation::particleData() const {
    if (m_allocatedParticles == 0) {
        return {};
    }

    const std::size_t vectorFloats = static_cast<std::size_t>(m_allocatedParticles) * 4u;
    std::vector<float> positionTypes(vectorFloats);
    std::vector<float> velocities(vectorFloats);
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
    const auto byteSize = static_cast<GLsizeiptr>(vectorFloats * sizeof(float));
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_positionTypes[m_readBuffer].id());
    glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, byteSize, positionTypes.data());
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_velocities[m_readBuffer].id());
    glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, byteSize, velocities.data());
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);

    std::vector<float> data(static_cast<std::size_t>(m_allocatedParticles) * sizeof(Particle) / sizeof(float));
    for (std::size_t i = 0; i < m_allocatedParticles; ++i) {
        const std::size_t src = i * 4u;
        const std::size_t dst = i * 8u;
        data[dst + 0u] = positionTypes[src + 0u];
        data[dst + 1u] = positionTypes[src + 1u];
        data[dst + 2u] = positionTypes[src + 2u];
        data[dst + 3u] = positionTypes[src + 3u];
        data[dst + 4u] = velocities[src + 0u];
        data[dst + 5u] = velocities[src + 1u];
        data[dst + 6u] = velocities[src + 2u];
        data[dst + 7u] = velocities[src + 3u];
    }
    return data;
}

void Simulation::restoreParticleData(const Config& config, const std::vector<float>& particleData) {
    const std::size_t expectedFloats = static_cast<std::size_t>(config.particleCount) *
        sizeof(Particle) / sizeof(float);
    if (particleData.size() != expectedFloats) {
        throw std::runtime_error("Cannot restore session: particle data does not match config particleCount.");
    }

    reset(config);
    const std::size_t vectorFloats = static_cast<std::size_t>(config.particleCount) * 4u;
    std::vector<float> positionTypes(vectorFloats);
    std::vector<float> velocities(vectorFloats);
    for (std::size_t i = 0; i < config.particleCount; ++i) {
        const std::size_t src = i * 8u;
        const std::size_t dst = i * 4u;
        positionTypes[dst + 0u] = particleData[src + 0u];
        positionTypes[dst + 1u] = particleData[src + 1u];
        positionTypes[dst + 2u] = particleData[src + 2u];
        positionTypes[dst + 3u] = particleData[src + 3u];
        velocities[dst + 0u] = particleData[src + 4u];
        velocities[dst + 1u] = particleData[src + 5u];
        velocities[dst + 2u] = particleData[src + 6u];
        velocities[dst + 3u] = particleData[src + 7u];
    }

    const auto byteSize = static_cast<GLsizeiptr>(vectorFloats * sizeof(float));
    m_readBuffer = 0;
    m_positionTypes[0].update(0, byteSize, positionTypes.data());
    m_positionTypes[1].update(0, byteSize, positionTypes.data());
    m_velocities[0].update(0, byteSize, velocities.data());
    m_velocities[1].update(0, byteSize, velocities.data());
    m_positionTypes[m_readBuffer].bindBase(GL_SHADER_STORAGE_BUFFER, positionTypeBinding);
    m_velocities[m_readBuffer].bindBase(GL_SHADER_STORAGE_BUFFER, velocityBinding);
    m_positionTypes[1 - m_readBuffer].bindBase(GL_SHADER_STORAGE_BUFFER, positionTypeWriteBinding);
    m_velocities[1 - m_readBuffer].bindBase(GL_SHADER_STORAGE_BUFFER, velocityWriteBinding);
    clearAccelerations();
    m_accelerations[m_readBuffer].bindBase(GL_SHADER_STORAGE_BUFFER, accelerationBinding);
    m_accelerations[1 - m_readBuffer].bindBase(GL_SHADER_STORAGE_BUFFER, accelerationWriteBinding);
}


void Simulation::update(float dt, const Config& config) {
    const bool needsReset = config.particleCount != m_allocatedParticles ||
        cellCount(config) != m_allocatedCells;
    if (needsReset) {
        reset(config);
    } else {
        m_simulationTimeMs += dt * 1000.0f;
        if (m_interactionsDirty) {
            m_hasAnimatedCurves = hasAnimatedCurves(config);
        }
        if (m_interactionsDirty || m_hasAnimatedCurves) {
            uploadInteractions(config);
        }
        if (m_speciesStyleDirty) {
            uploadSpeciesStyle(config);
        }
    }

    GLuint query = 0;
    if (config.enableGpuTiming) {
        query = m_timerQueries[m_timerIndex];
        const GLuint previousQuery = m_timerQueries[1u - m_timerIndex];
        GLuint previousAvailable = GL_FALSE;
        glGetQueryObjectuiv(previousQuery, GL_QUERY_RESULT_AVAILABLE, &previousAvailable);
        if (previousAvailable == GL_TRUE) {
            GLuint64 ns = 0;
            glGetQueryObjectui64v(previousQuery, GL_QUERY_RESULT, &ns);
            m_lastGpuMs = static_cast<float>(static_cast<double>(ns) / 1'000'000.0);
        }
        m_timerIndex = 1u - m_timerIndex;
        glBeginQuery(GL_TIME_ELAPSED, query);
    }

    m_cellHeads.bindBase(GL_SHADER_STORAGE_BUFFER, cellHeadBinding);
    m_touchedCells.bindBase(GL_SHADER_STORAGE_BUFFER, touchedCellBinding);
    m_touchedCount.bindBase(GL_SHADER_STORAGE_BUFFER, touchedCountBinding);
    m_clearTouchedCells.use();
    const std::uint64_t maxTouchedCells = std::min<std::uint64_t>(m_allocatedCells, m_allocatedParticles);
    m_clearTouchedCells.setUInt(m_clearTouchedUniforms.touchedCount, static_cast<GLuint>(maxTouchedCells));
    glDispatchCompute(groupsFor(maxTouchedCells, 256), 1, 1);
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
    const GLuint zero = 0u;
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_touchedCount.id());
    glClearBufferData(GL_SHADER_STORAGE_BUFFER, GL_R32UI, GL_RED_INTEGER, GL_UNSIGNED_INT, &zero);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

    m_positionTypes[m_readBuffer].bindBase(GL_SHADER_STORAGE_BUFFER, positionTypeBinding);
    m_cellHeads.bindBase(GL_SHADER_STORAGE_BUFFER, cellHeadBinding);
    m_particleNext.bindBase(GL_SHADER_STORAGE_BUFFER, particleNextBinding);
    m_touchedCells.bindBase(GL_SHADER_STORAGE_BUFFER, touchedCellBinding);
    m_touchedCount.bindBase(GL_SHADER_STORAGE_BUFFER, touchedCountBinding);
    m_buildGrid.use();
    m_buildGrid.setUInt(m_buildGridUniforms.particleCount, config.particleCount);
    m_buildGrid.setUInt(m_buildGridUniforms.gridResolution, config.gridResolution);
    m_buildGrid.setFloat(m_buildGridUniforms.worldRadius, config.worldRadius);
    m_buildGrid.setFloat(m_buildGridUniforms.invWorldSize, 1.0f / (config.worldRadius * 2.0f));
    glDispatchCompute(groupsFor(config.particleCount, 256), 1, 1);
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

    const std::uint32_t variant = simulationVariantIndex(config);
    ShaderProgram& simulate = config.wrapWorld ? m_simulateWrap[variant] : m_simulateBounded[variant];
    const SimUniforms& uniforms = config.wrapWorld ? m_wrapUniforms[variant] : m_boundedUniforms[variant];
    m_positionTypes[m_readBuffer].bindBase(GL_SHADER_STORAGE_BUFFER, positionTypeBinding);
    m_velocities[m_readBuffer].bindBase(GL_SHADER_STORAGE_BUFFER, velocityBinding);
    m_positionTypes[1 - m_readBuffer].bindBase(GL_SHADER_STORAGE_BUFFER, positionTypeWriteBinding);
    m_velocities[1 - m_readBuffer].bindBase(GL_SHADER_STORAGE_BUFFER, velocityWriteBinding);
    m_accelerations[m_readBuffer].bindBase(GL_SHADER_STORAGE_BUFFER, accelerationBinding);
    m_accelerations[1 - m_readBuffer].bindBase(GL_SHADER_STORAGE_BUFFER, accelerationWriteBinding);
    m_cellHeads.bindBase(GL_SHADER_STORAGE_BUFFER, cellHeadBinding);
    m_particleNext.bindBase(GL_SHADER_STORAGE_BUFFER, particleNextBinding);
    simulate.use();
    simulate.setUInt(uniforms.particleCount, config.particleCount);
    simulate.setUInt(uniforms.speciesCount, config.speciesCount);
    simulate.setUInt(uniforms.gridResolution, config.gridResolution);
    const float cellSize = (config.worldRadius * 2.0f) / static_cast<float>(config.gridResolution);
    int reach = std::min(static_cast<int>(std::ceil(config.maxRadius / cellSize)),
                         static_cast<int>(config.gridResolution) - 1);
    if (config.neighborReachLimit > 0) {
        reach = std::min(reach, config.neighborReachLimit);
    }

    simulate.setFloat(uniforms.worldRadius, config.worldRadius);
    simulate.setFloat(uniforms.minRadius, config.minRadius);
    simulate.setFloat(uniforms.maxRadius, config.maxRadius);
    simulate.setFloat(uniforms.maxRadius2, config.maxRadius * config.maxRadius);
    simulate.setFloat(uniforms.minRadiusInv, 1.0f / std::max(config.minRadius, 0.000001f));
    simulate.setFloat(uniforms.radiusRangeInv, 1.0f / std::max(config.maxRadius - config.minRadius, 0.000001f));
    simulate.setFloat(uniforms.invWorldSize, 1.0f / (config.worldRadius * 2.0f));
    simulate.setInt(uniforms.reach, reach);
    simulate.setFloat(uniforms.repulsionStrength, config.repulsionStrength);
    simulate.setFloat(uniforms.forceScale, config.forceScale);
    simulate.setFloat(uniforms.damping, config.damping);
    simulate.setFloat(uniforms.maxVelocity, config.maxVelocity);
    simulate.setInt(uniforms.enableVelocityClamp, config.enableVelocityClamp ? 1 : 0);
    simulate.setFloat(uniforms.boundaryBounce, config.boundaryBounce);
    simulate.setInt(uniforms.useLeapfrog, config.enableLeapfrog ? 1 : 0);
    simulate.setInt(uniforms.usePerSpeciesRadius, config.usePerSpeciesRadius ? 1 : 0);
    simulate.setFloat(uniforms.pressureStrength, config.pressureStrength);
    simulate.setFloat(uniforms.dt, std::min(dt, 0.05f));
    glDispatchCompute(groupsFor(config.particleCount, 256), 1, 1);
    glMemoryBarrier(GL_VERTEX_ATTRIB_ARRAY_BARRIER_BIT | GL_SHADER_STORAGE_BARRIER_BIT);
    m_readBuffer = 1 - m_readBuffer;

    if (config.enableGpuTiming) {
        glEndQuery(GL_TIME_ELAPSED);
    }

}

void Simulation::initTrailFbo(int width, int height) {
    destroyTrailFbo();
    m_trailWidth = width;
    m_trailHeight = height;
    glGenTextures(1, &m_trailTex);
    glBindTexture(GL_TEXTURE_2D, m_trailTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glGenFramebuffers(1, &m_trailFbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_trailFbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_trailTex, 0);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Simulation::destroyTrailFbo() {
    if (m_trailFbo != 0) {
        glDeleteFramebuffers(1, &m_trailFbo);
        m_trailFbo = 0;
    }
    if (m_trailTex != 0) {
        glDeleteTextures(1, &m_trailTex);
        m_trailTex = 0;
    }
    m_trailWidth = 0;
    m_trailHeight = 0;
}

void Simulation::initBloomFbos(int width, int height) {
    destroyBloomFbos();
    m_bloomWidth = width;
    m_bloomHeight = height;
    glGenFramebuffers(2, m_bloomFbo);
    glGenTextures(2, m_bloomTex);
    for (int i = 0; i < 2; ++i) {
        glBindTexture(GL_TEXTURE_2D, m_bloomTex[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindFramebuffer(GL_FRAMEBUFFER, m_bloomFbo[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_bloomTex[i], 0);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Simulation::destroyBloomFbos() {
    if (m_bloomFbo[0] != 0 || m_bloomFbo[1] != 0) {
        glDeleteFramebuffers(2, m_bloomFbo);
        m_bloomFbo[0] = 0;
        m_bloomFbo[1] = 0;
    }
    if (m_bloomTex[0] != 0 || m_bloomTex[1] != 0) {
        glDeleteTextures(2, m_bloomTex);
        m_bloomTex[0] = 0;
        m_bloomTex[1] = 0;
    }
    m_bloomWidth = 0;
    m_bloomHeight = 0;
}


void Simulation::drawParticles(const float* viewProjection, const Config& config, int width, int height) {
    if (m_speciesStyleDirty) {
        uploadSpeciesStyle(config);
    }
    m_positionTypes[m_readBuffer].bindBase(GL_SHADER_STORAGE_BUFFER, positionTypeBinding);

    glViewport(0, 0, width, height);
    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);

    m_render.use();
    m_render.setMat4(m_renderUniforms.viewProjection, viewProjection);
    m_render.setFloat(m_renderUniforms.particleSize, config.particleSize);
    m_render.setFloat(m_renderUniforms.viewportHeight, static_cast<float>(height));
    m_render.setUInt(m_renderUniforms.speciesCount, config.speciesCount);
    const std::uint32_t renderStride = static_cast<std::uint32_t>(std::max(config.renderParticleStride, 1));
    const auto renderCount = static_cast<GLsizei>((config.particleCount + renderStride - 1u) / renderStride);
    m_render.setUInt(m_renderUniforms.renderStride, renderStride);
    glBindVertexArray(m_vao);
    glDrawArrays(GL_POINTS, 0, renderCount);
    glBindVertexArray(0);
}


GLuint Simulation::renderSceneToTexture(const float* viewProjection, const Config& config, int width, int height) {
    if (m_trailFbo == 0 || width != m_trailWidth || height != m_trailHeight) {
        initTrailFbo(width, height);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, m_trailFbo);
    glViewport(0, 0, width, height);
    if (config.trailDecay > 0.0f) {
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
        m_trailFade.use();
        m_trailFade.setFloat("uDecay", config.trailDecay);
        glBindVertexArray(m_vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glBindVertexArray(0);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    } else {
        glClearColor(0.015f, 0.016f, 0.020f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    drawParticles(viewProjection, config, width, height);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return m_trailTex;
}

void Simulation::runBloom(GLuint sceneTexture, const Config& config, int width, int height) {
    const int bloomWidth = std::max(width / 2, 1);
    const int bloomHeight = std::max(height / 2, 1);
    if (m_bloomFbo[0] == 0 || bloomWidth != m_bloomWidth || bloomHeight != m_bloomHeight) {
        initBloomFbos(bloomWidth, bloomHeight);
    }

    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    glActiveTexture(GL_TEXTURE0);

    glBindFramebuffer(GL_FRAMEBUFFER, m_bloomFbo[0]);
    glViewport(0, 0, bloomWidth, bloomHeight);
    glBindTexture(GL_TEXTURE_2D, sceneTexture);
    m_bloomExtract.use();
    m_bloomExtract.setInt("uImage", 0);
    m_bloomExtract.setFloat(m_bloomUniforms.threshold, config.bloomThreshold);
    glBindVertexArray(m_vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glBindFramebuffer(GL_FRAMEBUFFER, m_bloomFbo[1]);
    glViewport(0, 0, bloomWidth, bloomHeight);
    glBindTexture(GL_TEXTURE_2D, m_bloomTex[0]);
    m_bloomBlur.use();
    m_bloomBlur.setInt("uImage", 0);
    m_bloomBlur.setInt(m_bloomUniforms.horizontal, 1);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glBindFramebuffer(GL_FRAMEBUFFER, m_bloomFbo[0]);
    glViewport(0, 0, bloomWidth, bloomHeight);
    glBindTexture(GL_TEXTURE_2D, m_bloomTex[1]);
    m_bloomBlur.setInt(m_bloomUniforms.horizontal, 0);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width, height);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sceneTexture);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, m_bloomTex[0]);
    m_bloomComposite.use();
    m_bloomComposite.setInt("uImage", 0);
    m_bloomComposite.setInt("uBloom", 1);
    m_bloomComposite.setFloat(m_bloomUniforms.strength, config.bloomStrength);
    m_bloomComposite.setFloat(m_bloomPostUniforms.chromaticAberration, config.chromaticAberration);
    m_bloomComposite.setFloat(m_bloomPostUniforms.vignetteStrength, config.vignetteStrength);
    m_bloomComposite.setFloat(m_bloomPostUniforms.vignetteRadius, config.vignetteRadius);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);
    glActiveTexture(GL_TEXTURE0);
}

void Simulation::render(const float* viewProjection, const Config& config, int width, int height) {
    const bool usePost = config.trailDecay > 0.0f || config.bloomStrength > 0.0f ||
        config.chromaticAberration > 0.0f || config.vignetteStrength > 0.0f;
    if (usePost) {
        GLuint sceneTexture = renderSceneToTexture(viewProjection, config, width, height);
        if (config.bloomStrength > 0.0f) {
            runBloom(sceneTexture, config, width, height);
        } else {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, width, height);
            glDisable(GL_BLEND);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, sceneTexture);
            m_trailBlit.use();
            m_trailBlit.setInt(m_trailUniforms.screenTex, 0);
            m_trailBlit.setFloat(m_trailUniforms.decay, 0.0f);
            m_trailBlit.setFloat(m_trailPostUniforms.chromaticAberration, config.chromaticAberration);
            m_trailBlit.setFloat(m_trailPostUniforms.vignetteStrength, config.vignetteStrength);
            m_trailBlit.setFloat(m_trailPostUniforms.vignetteRadius, config.vignetteRadius);
            glBindVertexArray(m_vao);
            glDrawArrays(GL_TRIANGLES, 0, 3);
            glBindVertexArray(0);
        }
        return;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClearColor(0.015f, 0.016f, 0.020f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    drawParticles(viewProjection, config, width, height);
}

}
