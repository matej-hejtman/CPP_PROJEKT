# simulate_bounded.comp - Jádro fyzikální simulace (omezený svět)

## Přehled
Compute shader, který **simuluje fyziku částic**: vypočítá síly, integruje pozici a velocitu.
Verze "bounded" = částice se odsekávají o hranice světa (bouncing).

---

## Účel
Jednoduše:
1. Najdi sousedy v prostorové mřížce
2. Vypočítej síly mezi sousedy (přitahování / odpuzování)
3. Integruj Newtonovy zákony (F = ma, v = dx/dt)
4. Ulož nový stav

---

## Vstupy (Uniforms)

```glsl
uniform uint particleCount;       // Počet částic
uniform uint speciesCount;        // Počet druhů
uniform uint gridResolution;      // Velikost gridu (64)
uniform float worldRadius;        // Poloměr světa (60)
uniform float minRadius;          // Min distanace (0.65)
uniform float maxRadius;          // Max distanace (3.0)
uniform float maxRadius2;         // maxRadius²
uniform float minRadiusInv;       // 1 / minRadius
uniform float radiusRangeInv;     // 1 / (maxRadius - minRadius)
uniform float invWorldSize;       // 1 / (2 * worldRadius)
uniform int reach;                // Kolik sousedních buněk (-1 = all)
uniform float repulsionStrength;  // Síla odpuzování (1.8)
uniform float forceScale;         // Globální multiplier (15.0)
uniform float damping;            // Tlumení (0.985)
uniform float maxVelocity;        // Limita rychlosti (80)
uniform bool enableVelocityClamp; // Limitovat?
uniform float boundaryBounce;     // Koef. odskoky (0.55)
uniform bool useLeapfrog;         // Integrator typ?
uniform bool usePerSpeciesRadius; // Per-species poloměry?
uniform float pressureStrength;   // Tlak (0 = vypnuto)
uniform float dt;                 // Timestep (0.0167)
```

---

## Buffers

```glsl
// Čtení (current frame data)
readonly buffer PosType { vec4 posType[]; };    // xyz + type
readonly buffer Velocity { vec4 velocity[]; };
readonly buffer Accel { vec4 acceleration[]; };
readonly buffer CellHeads { uint cellHeads[]; };
readonly buffer ParticleNext { uint particleNext[]; };
readonly buffer Interactions { float interactions[]; };
readonly buffer SpeciesStyle { vec4 speciesStyle[]; };

// Zápis (next frame data)
writeonly buffer PosTypeWrite { vec4 posTypeWrite[]; };
writeonly buffer VelWrite { vec4 velocityWrite[]; };
writeonly buffer AccelWrite { vec4 accelerationWrite[]; };
```

---

## Algoritmus (pseudokód)

```
Pro každou částici i:
  1. Přečti current state (pos, vel, accel)
  2. Resetuj accel na 0
  3. Najdi cell indexu v gridu
  4. Iteruj přes sousední buňky (-reach až +reach)
    5. Iteruj linked list v buňce
      6. Pro každého souseda j:
           - Vypočítej distanci d = |pos_i - pos_j|
           - Pokud d v [minRadius, maxRadius]:
               - Interpoluj sílu z matice (interactions)
               - Vypočítej vektor síly F = direction * strength
               - accel += F / mass
               - Pokud pressureStrength > 0: zvětši odpuzování
  7. Tlumení: vel *= damping
  8. Integruj: 
       vel += accel * dt
       pos += vel * dt
  9. Limituj: vel = clamp(vel, -maxVelocity, maxVelocity)
  10. Boundary: Pokud pos mimo [-worldRadius, worldRadius]:
       - Odskoči: pos = -pos, vel *= -boundaryBounce
  11. Ulož do write bufferů
```

---

## Klíčové výpočty

### Distancia a síla interpolace
```glsl
float d = length(pos_neighbor - pos_particle);

if (d >= minRadius && d <= maxRadius) {
    // Normalizuj na [0, 1] kde 0=minRadius, 1=maxRadius
    float t = (d - minRadius) * radiusRangeInv;
    
    // Přečti sílu z matice (lineární interpolace)
    float strength = interactions[species_i * 16 + species_j];
    
    // Vypočítej směr a sílu
    vec3 direction = normalize(pos_neighbor - pos_particle);
    vec3 force = direction * strength * forceScale * (1.0 - t);
    
    // Přidej k akceleraci
    accel += force;  // Zbývá ještě / mass, ale zde mass = 1
}
```

### Tlumení (damping)
```glsl
// Každý frame ztratíme (1 - damping) procent energie
vel *= damping;  // 0.985 = zůstane 98.5%

// Efekt: bez sil by se částice zastavila za ~600 framů
```

### Integrace
```glsl
// Semi-implicit Euler (Velocity Verlet pro leapfrog)
vel += accel * dt;
pos += vel * dt;

// Zdroj: "Leapfrog" je přesnější, ale dražší
if (useLeapfrog) {
    // Alternativní integátor - složitější
}
```

### Odskok o hranice
```glsl
// Bounded world - částice se nesmí dostat mimo [-R, R]
float R = worldRadius;

if (pos.x < -R) {
    pos.x = -R;
    vel.x *= -boundaryBounce;  // Odskok s ztrátou energie
}
// Similar pro y, z a +R
```

---

## Shader Variants (8 kombinací)

```glsl
#define USE_PER_SPECIES_RADIUS 0  // 0 nebo 1
#define USE_LEAPFROG 0            // 0 nebo 1
#define USE_PRESSURE 0            // 0 nebo 1

// Kombinace (0-7):
0: none
1: PER_SPECIES_RADIUS
2: LEAPFROG
3: PER_SPECIES_RADIUS + LEAPFROG
4: PRESSURE
5: PER_SPECIES_RADIUS + PRESSURE
6: LEAPFROG + PRESSURE
7: All three
```

**Účel:** Compiler může optimalizovat při compile-time (žádné branching v loop).

---

## Compute group size

```glsl
layout(local_size_x = 256, local_size_y = 1, local_size_z = 1) in;
// 100k částic / 256 = ~391 groups
```

---

## Časová složitost

- Nejhorší: O(n * neighbors_per_particle)
- Typicky: O(n * k) kde k = ~50-200 sousedů (malý)
- Bez gridu: O(n²) - 10,000× pomalejší!

---

## Klíčové optimizace

1. **Spatial grid:** Omezí počet porovnávání
2. **Linked list:** Iterace jen přes obsazené buňky
3. **Shader variants:** Compiler optimalizace
4. **Caching:** Lokální paměť GPU
5. **Compute shading:** Masivní paralelismus

---

## Příklad: Přitahování x Odpuzování

```
Interakční matice:
interactions[A*16 + B] = 0.8    // A přitahuje B
interactions[B*16 + A] = -0.5   // B odpuzuje A

Výsledek: Asymetrické chování - zajímavé vzory!
```
