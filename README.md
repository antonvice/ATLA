# ATLA Physics Engine

A high-performance cellular automata simulation inspired by *Avatar: The Last Airbender*. This engine simulates elemental interactions, heat transfer, and bending abilities with advanced optimizations like chunk-based updates and multi-threading support.

## Features

- **Elemental Simulation**: Rock, Sand, Water, Mud, Fire, Ice, Steam, Lava, Snow, Wood, Metal, Ash, Smoke, and more.
- **Advanced Thermodynamics**: Dynamic heat conduction and ambient cooling. Watch materials melt, boil, freeze, or ignite based on their physical properties.
- **Kinetic Physics**: Momentum transfer between particles. Heavier elements displace lighter ones, creating realistic splashing and sinking effects.
- **Bending System**: Integrated bending abilities (Earth, Fire, Water, Air) allowing for interactive manipulation of the environment.
- **Optimized Performance**:
  - **Chunk-Based Activity**: Only active regions of the grid are updated.
  - **Spatial Optimization**: Efficient neighbor waking and update patterns.
  - **Shader-Based Rendering**: High-speed visualization with custom shaders for heatmaps and fluid effects.

## Controls

### General

- `1-9, W, M, 0`: Select Element (Rock, Sand, Water, Mud, Fire, Ice, Steam, Lava, Snow, Wood, Metal, Empty)
- `Scroll Wheel / [ ]`: Change Brush Size
- `Left Click`: Paint Element
- `Right Click`: Erase
- `H`: Toggle Heatmap Visualization
- `C`: Toggle Chunk Debug View
- `X`: Clear Screen
- `SPACE`: Toggle Player Mode

### Player Mode

- `WASD`: Movement and Jumping
- `1-4`: Switch Bending Class (Earth, Fire, Water, Air)
- `Left Click`: Perform Bending Action
- `A / Middle Click`: Create Air Gust

## Roadmap

### Phase 1: Core Physics Refinement (Current)

- [x] Chunk-based optimization
- [x] Thermodynamic system (Conduction & Dissipation)
- [x] Momentum transfer and displacement
- [x] Improved combustion and phase changes

### Phase 2: Bending Abilities & Combat

- [ ] Multi-form bending (e.g., Earth -> Metal, Water -> Ice)
- [ ] Projectile systems for bending attacks
- [ ] Ability cooldowns and stamina/chi management
- [ ] Improved player controller with better collision detection

### Phase 3: Environment & Interactive Systems

- [ ] Air pressure and wind fields (re-integration)
- [ ] Plant growth and biological elements
- [ ] Destructible structures and "vibration" physics for Earthbending
- [ ] Dynamic lighting based on heat/fire emitters

### Phase 4: Polish & Expansion

- [ ] Particle-based visual effects (glow, sparks)
- [ ] Sound engine for elemental interactions
- [ ] Saving/Loading world states
- [ ] Multiplayer bending battles (networking)

## Installation & Building

### Prerequisites

- [raylib](https://www.raylib.com/)
- C++17 Compiler
- GNU Make

### Build Instructions

```bash
make
./bin/atla_sim
```

---

*Created with passion for physics and ATLA.*
