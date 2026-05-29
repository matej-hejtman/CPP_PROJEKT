# simulate_wrap.comp - Fyzika s toroidal světem

## Přehled
Stejné jako `simulate_bounded.comp`, ale s **toroidal topologií** (okraje se "svíjí").

Jestliže částice vyjde z jedné strany, objeví se na druhé (jako v Pacman).

---

## Rozdíl od bounded

### Bounded
- Částice se odsekávají o hranice
- Zde se částice odskaču (bounce)

### Wrap
- Světy se svíjí dohromady
- Pokud x > +R, pak x = -R (toroidal)
- Částice "prochází" přes okraj

---

## Implementace

```glsl
// Místo bounce:
// if (pos.x > worldRadius) pos.x = -worldRadius;
// if (pos.x < -worldRadius) pos.x = worldRadius;

// Stejné pro y, z
```

---

## Důsledky

- Nekonečná smyčka - bez "hranic"
- Částice se mohou "setkávat" z různých stran
- Výsledek: zajímavější dynamika

---

## Topologie

```
World = torus (donut)

       ↓
    ←---→
   |     |
   |  o  |  ← částice v centru
   |     |
   ↑-----↑

Pokud jde vlevo - vyjde vpravo
```

---

## Performance

Stejné jako bounded - žádný overhead.
