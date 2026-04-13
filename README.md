# Volumetric Cloud Raymarcher

A CPU-based volumetric cloud renderer written in C++ and displayed via OpenGL. Built in a weekend for fun to explore raymarching techniques from [Maxime Heckel&#39;s blog post on real-time cloudscapes](https://blog.maximeheckel.com/posts/real-time-cloudscapes-with-volumetric-raymarching/) and Inigo Quilez's noise and lighting methods.

## Cumulus

![Cumulus clouds](media/cumulus.png)

## Cirrus

![Cirrus clouds](media/cirrus.png)

## How It Works

The renderer raymarches through volumetric cloud fields entirely on the CPU, then uploads the pixel buffer as a texture and draws it as a fullscreen quad using legacy OpenGL.

**Cloud shapes** are defined as smooth unions of scaled ellipsoids (SDFs), combined with layered Perlin noise. Three cloud types are supported:

- **Cumulus** (key `1`) -- 10 clusters of billowy SDF shapes with low-frequency noise for bold, anime-style forms
- **Cirrus** (key `2`) -- thin high-altitude layer with anisotropically stretched noise for wispy streaks
- **Stratus** (key `3`) -- flat blanket layer with gentle, low-frequency undulations

Lighting uses IQ's directional derivative technique, computing `(density(p) - density(p + 0.3 * sunDir)) / 0.6` at each sample point. This captures how noise gradients respond to the light direction, giving visible detail in the cloud surface.

Compositing uses premultiplied alpha accumulation along each ray, with early exit at alpha > 0.99. The cloud is blended over an anime-style blue sky gradient, then gamma corrected.

## Controls

| Key                   | Action                     |
| --------------------- | -------------------------- |
| Arrow keys            | Orbit camera               |
| `+` / `-`         | Zoom in / out              |
| `1` / `2` / `3` | Cumulus / Cirrus / Stratus |
| `Space`             | Pause / unpause            |
| `q`                 | Quit                       |

## Build

Requires macOS with GLUT (native) and [glm](https://github.com/g-truc/glm) (`brew install glm`).

```
make
./raymarch
```

## Files

| File                | Purpose                                                                   |
| ------------------- | ------------------------------------------------------------------------- |
| `main.cpp`        | Entry point, GLUT window and callbacks                                    |
| `CLOUD_SIM.h/cpp` | Cloud simulation class: camera, raymarching, density, lighting, rendering |
| `NOISE.h`         | 3D Perlin noise and FBM (extended from a 2D implementation)               |
| `SETTINGS.h`      | Constants and shared includes                                             |

## Future Work

- **Compute and render shaders** -- move raymarching to the GPU for real-time frame rates
- **Procedural generation improvements** -- domain warping, curl noise, and temporal animation for evolving cloud forms
- **Better stratus clouds** -- more realistic flat-layer appearance with soft edges and subtle internal variation
