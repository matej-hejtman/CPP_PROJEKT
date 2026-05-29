# default.json - Výchozí konfigurace simulace

## Přehled
Soubor `config/default.json` obsahuje **výchozí nastavení** pro simulaci. Jsou to hodnoty, které se načtou při startu aplikace.

---

## Struktura

```json
{
  "windowWidth": 1600,
  "windowHeight": 900,
  "particleCount": 100000,
  "speciesCount": 8,
  "worldRadius": 60.0,
  "minRadius": 0.65,
  "maxRadius": 3.0,
  "repulsionStrength": 1.8,
  "forceScale": 15.0,
  "damping": 0.985,
  "timeScale": 1.0,
  "fixedTimeStep": 0.016666667,
  "maxFrameTime": 0.05,
  "maxSimulationStepsPerFrame": 3,
  "particleSize": 2.0,
  "renderParticleStride": 1,
  "particleAlpha": 0.82,
  "initialSpeed": 0.03,
  "spawnRadiusScale": 1.0,
  "maxVelocity": 80.0,
  "enableVelocityClamp": true,
  "boundaryBounce": 0.55,
  "enableLeapfrog": false,
  "usePerSpeciesRadius": false,
  "pressureStrength": 0.0,
  "wrapWorld": false,
  "enableGpuTiming": false,
  "trailDecay": 0.0,
  "bloomStrength": 0.0,
  "bloomThreshold": 0.6,
  "chromaticAberration": 0.0,
  "vignetteStrength": 0.0,
  "vignetteRadius": 0.75,
  "gridResolution": 64,
  "neighborReachLimit": 0,
  "seed": 1337,
  "interactionRandomMin": -0.7,
  "interactionRandomMax": 1.0,
  
  "interactions": [...],           // 256 hodnot (16×16 matice)
  "interactionRadii": [...],       // 256 hodnot
  "speciesColors": [...],          // 64 hodnot (16 barev RGBA)
  "speciesVisible": [...]          // 16 hodnot (viditelnost)
}
```

---

## Klíčové parametry

### Okno
- **windowWidth / windowHeight**: Rozlišení (1600×900 = Full HD minus)

### Fyzika
- **particleCount**: 100k = pohodlné na GTX/RTX, max ~1M
- **speciesCount**: 8 typů částic (0-15 podporováno)
- **worldRadius**: 60 jednotek - sférický svět
- **damping**: 0.985 = 1.5% ztráta energie per frame (realistické)

### Interakce
- **minRadius / maxRadius**: Částice interagují v tomto pásmu
- **repulsionStrength**: Jak silně se odpuzují na krátkou distanci
- **forceScale**: Globální zesílení (vyšší = dynamičtější)

### Vykres lení
- **particleSize**: 2 pixely (menší = jemnější, více detailů)
- **renderParticleStride**: Vykreslovat všechny (1 = všechny, 2 = každou druhou)
- **particleAlpha**: 0.82 = mírně průhledné (additive blend)

### Efekty
- **bloomStrength / bloomThreshold**: 0 = vypnuto
- **vignetteStrength**: 0 = vypnuto
- **trailDecay**: 0 = vypnuto

---

## Jak se změnit

1. Edituj tento JSON soubor
2. Spusť aplikaci - JSON se načte
3. Nebo: V aplikaci nastavuj UI a ulož jako "preset"

---

## Příklady variant

### Málo částic (test na starém PC)
```json
"particleCount": 10000,
"gridResolution": 32,
"renderParticleStride": 1
```

### Hodně částic (GPU s 8GB+)
```json
"particleCount": 500000,
"gridResolution": 128,
"renderParticleStride": 1,
"renderParticleStride": 2  // Vykreslovat jen všechny
```

### Umělecký efekt
```json
"particleSize": 5.0,
"particleAlpha": 0.5,
"bloomStrength": 0.8,
"vignetteStrength": 0.3,
"trailDecay": 0.05
```
