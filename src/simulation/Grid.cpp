#include "simulation/Grid.h"
#include <algorithm>
#include <iostream>
#include <thread>
#include <vector>

Grid::Grid(int w, int h) : width(w), height(h) {
  cells.assign(w * h, {EMPTY, 0, 0, 0, 0, 0, 0});
  updated.assign(w * h, 0);

  chunkWidth = (w + CHUNK_SIZE - 1) / CHUNK_SIZE;
  chunkHeight = (h + CHUNK_SIZE - 1) / CHUNK_SIZE;
  chunks.assign(chunkWidth * chunkHeight, Chunk{true, false});

  airW = w / AIR_SCALE;
  airH = h / AIR_SCALE;
  airGrid.assign(airW * airH, AirCell{0, 0, 0});
}

void Grid::wakeChunk(int x, int y) {
  if (x < 0 || x >= width || y < 0 || y >= height)
    return;
  int cx = x / CHUNK_SIZE;
  int cy = y / CHUNK_SIZE;
  chunks[cy * chunkWidth + cx].active = true;
  chunks[cy * chunkWidth + cx].nextActive = true;
}

void Grid::wakeNeighbors(int x, int y) {
  // Wake current and adjacent chunks
  for (int dy = -1; dy <= 1; dy++) {
    for (int dx = -1; dx <= 1; dx++) {
      wakeChunk(x + dx * CHUNK_SIZE, y + dy * CHUNK_SIZE);
    }
  }
}

void Grid::markUpdated(int x, int y) {
  if (x < 0 || x >= width || y < 0 || y >= height)
    return;
  updated[getIndex(x, y)] = 1;
}

void Grid::update() {
  // 1. Air Field Update
  updateAir();

  // 2. Prepare next state
  for (auto &chunk : chunks) {
    chunk.nextActive = false;
  }
  std::fill(updated.begin(), updated.end(), 0);

  // Simplified high-speed update pass
  for (int cy = chunkHeight - 1; cy >= 0; cy--) {
    int offX = (GetRandomValue(0, 1)); // Randomize horizontal chunk order
    for (int i = 0; i < chunkWidth; i++) {
      int cx = offX ? i : (chunkWidth - 1 - i);
      if (chunks[cy * chunkWidth + cx].active) {
        updateChunk(cx, cy);
      }
    }
  }

  // Prepare active state for next frame
  for (int i = 0; i < chunks.size(); i++) {
    chunks[i].active = chunks[i].nextActive;
    chunks[i].nextActive = false;
  }
}

void Grid::updateAir() {
  // 1. Friction / Dissipation / Solid Interaction
  for (int ay = 0; ay < airH; ay++) {
    for (int ax = 0; ax < airW; ax++) {
      AirCell &c = airGrid[ay * airW + ax];

      // Check if this air cell is blocked by solids
      if (isSolid(ax * AIR_SCALE + (AIR_SCALE / 2),
                  ay * AIR_SCALE + (AIR_SCALE / 2))) {
        c.vx = 0;
        c.vy = 0;
        c.pressure *= 0.5f; // Solids "absorb" pressure leaks
        continue;
      }

      c.vx *= 0.95f;
      c.vy *= 0.95f;
      c.pressure *= 0.98f;
    }
  }

  // 2. Pressure-to-Velocity Diffusion (The "Bounce" logic)
  for (int ay = 1; ay < airH - 1; ay++) {
    for (int ax = 1; ax < airW - 1; ax++) {
      AirCell &c = airGrid[ay * airW + ax];

      // Calculate Pressure Gradient (High to Low)
      float pLeft = airGrid[ay * airW + (ax - 1)].pressure;
      float pRight = airGrid[ay * airW + (ax + 1)].pressure;
      float pUp = airGrid[(ay - 1) * airW + ax].pressure;
      float pDown = airGrid[(ay + 1) * airW + ax].pressure;

      float dx = pLeft - pRight;
      float dy = pUp - pDown;

      // Apply force to velocity based on pressure difference
      c.vx += dx * 0.15f;
      c.vy += dy * 0.15f;

      // VORTEX EFFECT: Mix in neighbor velocities for swirling currents
      c.vx += (airGrid[(ay - 1) * airW + ax].vx +
               airGrid[(ay + 1) * airW + ax].vx) *
              0.02f;
      c.vy += (airGrid[ay * airW + (ax - 1)].vy +
               airGrid[ay * airW + (ax + 1)].vy) *
              0.02f;
    }
  }
}

void Grid::applyAirGust(int x, int y, float forceX, float forceY) {
  int ax = x / AIR_SCALE;
  int ay = y / AIR_SCALE;
  if (ax < 0 || ax >= airW || ay < 0 || ay >= airH)
    return;

  for (int j = -1; j <= 1; j++) {
    for (int i = -1; i <= 1; i++) {
      int nax = ax + i;
      int nay = ay + j;
      if (nax >= 0 && nax < airW && nay >= 0 && nay < airH) {
        AirCell &c = airGrid[nay * airW + nax];
        c.vx += forceX;
        c.vy += forceY;
        c.pressure += (abs(forceX) + abs(forceY)) * 2.0f;

        // Wake all chunks in this air region
        wakeNeighbors(x + i * AIR_SCALE, y + j * AIR_SCALE);
      }
    }
  }
}

void Grid::clear() {
  std::fill(cells.begin(), cells.end(), PixelData{EMPTY, 0, 0, 0, 0, 0, 0});
  std::fill(updated.begin(), updated.end(), 0);
  for (auto &chunk : chunks) {
    chunk.active = true; // Wake all to refresh
    chunk.nextActive = false;
  }
}

void Grid::updateChunk(int cx, int cy) {
  int startX = cx * CHUNK_SIZE;
  int startY = cy * CHUNK_SIZE;
  int endX = std::min(startX + CHUNK_SIZE, width);
  int endY = std::min(startY + CHUNK_SIZE, height);

  // Bottom-to-top processing within chunk
  bool leftToRight = (GetRandomValue(0, 1) == 0);

  for (int y = endY - 1; y >= startY; y--) {
    if (leftToRight) {
      for (int x = startX; x < endX; x++) {
        updateCell(x, y);
      }
    } else {
      for (int x = endX - 1; x >= startX; x--) {
        updateCell(x, y);
      }
    }
  }

  // Note: nextActive is usually set by pixels moving INTO or OUT OF this chunk
}

void Grid::updateCell(int x, int y) {
  int idx = getIndex(x, y);
  PixelData &p = cells[idx];

  if (p.id == EMPTY || updated[idx])
    return;

  // 1. Thermal Conductivity (Optimized: only if there's heat to move)
  // Re-ordered to start so heat transfer happens before reactions/movements
  if (std::abs(p.temp) > 0.01f) {
    int dx[] = {0, 0, 1, -1};
    int dy[] = {1, -1, 0, 0};
    for (int i = 0; i < 4; i++) {
      int nx = x + dx[i];
      int ny = y + dy[i];
      if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
        int nIdx = getIndex(nx, ny);
        float conduct =
            (PROPS[p.id].conductivity + PROPS[cells[nIdx].id].conductivity) *
            0.5f;
        float diff = (p.temp - cells[nIdx].temp) * conduct * 0.2f;

        if (std::abs(diff) > 0.01f) {
          // Density-weighted heat transfer (Thermal Inertia)
          p.temp -= diff / std::max(1.0f, PROPS[p.id].density);
          cells[nIdx].temp +=
              diff / std::max(1.0f, PROPS[cells[nIdx].id].density);
          wakeChunk(x, y);
          wakeChunk(nx, ny);
        }
      }
    }
  }

  // 2. Reactions (Handle BEFORE any movement)
  handleReactions(x, y);

  // Re-read condition after reaction
  if (p.id == EMPTY || updated[idx])
    return;

  // 3. Kinetic Movement (The "Trait" that replaces Objects)
  if (std::abs(p.vx) > 0.01f || std::abs(p.vy) > 0.01f) {
    p.rx += p.vx;
    p.ry += p.vy;

    int moveX = (int)p.rx;
    int moveY = (int)p.ry;

    if (moveX != 0 || moveY != 0) {
      int nextX = x + moveX;
      int nextY = y + moveY;

      if (canMoveTo(nextX, nextY, p.id)) {
        p.rx -= moveX;
        p.ry -= moveY;
        movePixel(x, y, nextX, nextY);
        // Decay velocity (friction/air resistance)
        int newIdx = getIndex(nextX, nextY);
        cells[newIdx].vx *= 0.98f;
        cells[newIdx].vy *= 0.98f;
        return;
      } else {
        // Collision! Transfer momentum or stop
        p.vx = 0;
        p.vy = 0;
        p.rx = 0;
        p.ry = 0;
      }
    }
  }

  // 4. Behavioral Movement (Standard Gravity/Liquid flow)
  if (p.id != EMPTY && !updated[idx]) {
    BEHAVIORS[p.id]->update(x, y, p.id, *this);
  }
}

void Grid::setPixel(int x, int y, ElementID id, float vx, float vy, float temp,
                    int life) {
  if (x < 0 || x >= width || y < 0 || y >= height)
    return;
  cells[getIndex(x, y)] = {id, vx, vy, 0, 0, temp, life};
  wakeNeighbors(x, y);
}

ElementID Grid::getPixel(int x, int y) const {
  if (x < 0 || x >= width || y < 0 || y >= height)
    return ROCK;
  return cells[getIndex(x, y)].id;
}

PixelData &Grid::getPixelData(int x, int y) {
  static PixelData dummy = {ROCK, 0, 0, 0, 0, 0, 0};
  if (x < 0 || x >= width || y < 0 || y >= height)
    return dummy;
  return cells[getIndex(x, y)];
}

bool Grid::isSolid(int x, int y) const {
  ElementID id = getPixel(x, y);
  return (id == ROCK || id == SAND || id == MUD || id == WOOD || id == METAL);
}

bool Grid::isEmpty(int x, int y) const { return getPixel(x, y) == EMPTY; }

bool Grid::canMoveTo(int x, int y, ElementID myId) const {
  if (x < 0 || x >= width || y < 0 || y >= height)
    return false;
  ElementID targetId = getPixel(x, y);

  if (targetId == EMPTY)
    return true;

  // Solids can displace anything less dense, including other solids (Sand/Mud)
  return PROPS[targetId].density < PROPS[myId].density;
}

void Grid::movePixel(int x1, int y1, int x2, int y2) {
  int idx1 = getIndex(x1, y1);
  int idx2 = getIndex(x2, y2);
  ElementID id1 = cells[idx1].id;
  ElementID id2 = cells[idx2].id;

  // Simple move into Air
  if (id2 == EMPTY) {
    std::swap(cells[idx1], cells[idx2]);
    updated[idx2] = 1;
  }
  // Displacement: Sink if heavier
  else if (PROPS[id1].density > PROPS[id2].density) {
    // Try to shove victim sideways (Splashing)
    int side = (GetRandomValue(0, 1) == 0) ? 1 : -1;
    if (isEmpty(x1 + side, y1)) {
      cells[getIndex(x1 + side, y1)] = cells[idx2];
      updated[getIndex(x1 + side, y1)] = 1;
      cells[idx2] = cells[idx1];
      cells[idx1] = {EMPTY, 0, 0, 0, 0, 0, 0};
      updated[idx2] = 1;
    } else if (isEmpty(x1 - side, y1)) {
      cells[getIndex(x1 - side, y1)] = cells[idx2];
      updated[getIndex(x1 - side, y1)] = 1;
      cells[idx2] = cells[idx1];
      cells[idx1] = {EMPTY, 0, 0, 0, 0, 0, 0};
      updated[idx2] = 1;
    } else {
      // Last resort: Standard swap (Buoyancy)
      std::swap(cells[idx1], cells[idx2]);
      updated[idx1] = 1;
      updated[idx2] = 1;
    }
  }

  // ALWAYS wake the destination chunk to ensure movement continues next frame
  wakeChunk(x2, y2);

  // If we moved across a border, wake the neighbors to prevent "border
  // sticking"
  if (x1 / CHUNK_SIZE != x2 / CHUNK_SIZE ||
      y1 / CHUNK_SIZE != y2 / CHUNK_SIZE) {
    wakeNeighbors(x1, y1);
    wakeNeighbors(x2, y2);
  } else {
    // Landed in the same chunk? Mark for update to ensure reactions run
    markUpdated(x2, y2);
  }
}

std::vector<Vector2> Grid::getChunkVertices(int cx, int cy) {
  std::vector<Vector2> vertices;
  int startX = cx * CHUNK_SIZE;
  int startY = cy * CHUNK_SIZE;
  int endX = std::min(startX + CHUNK_SIZE, width);
  int endY = std::min(startY + CHUNK_SIZE, height);

  for (int y = startY; y < endY; y++) {
    for (int x = startX; x < endX; x++) {
      if (isSolid(x, y)) {
        // If it's an edge pixel (has a non-solid neighbor)
        if (!isSolid(x, y - 1) || !isSolid(x, y + 1) || !isSolid(x - 1, y) ||
            !isSolid(x + 1, y)) {
          // Convert to world coordinates (scaled for physics)
          vertices.push_back({(float)x, (float)y});
        }
      }
    }
  }
  return vertices;
}

void Grid::handleReactions(int x, int y) {
  ElementID current = getPixel(x, y);
  int idx = getIndex(x, y);
  if (current == EMPTY || updated[idx])
    return;

  // --- INTERNAL PHASE CHANGES (Heat-Aware) ---
  if (current == WATER) {
    if (cells[idx].temp >= 100.0f) {
      cells[idx].id = STEAM;
      cells[idx].temp =
          150.0f; // Birth Steam at high temp to survive ambient air
      updated[idx] = 1;

      // VOLUME EXPANSION: Spawn a second steam particle if there is space
      // Steam occupies significantly more volume than water
      int spawnDx[] = {0, 0, 1, -1, 1, -1, 1, 1};
      int spawnDy[] = {-1, 1, 0, 0, -1, -1, 1, 1};
      for (int i = 0; i < 8; i++) {
        int nx = x + spawnDx[i];
        int ny = y + spawnDy[i];
        if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
          if (isEmpty(nx, ny)) {
            setPixel(nx, ny, STEAM, cells[idx].vx, cells[idx].vy, 150.0f);
            updated[getIndex(nx, ny)] = 1;
            break;
          }
        }
      }

      // BOILING EXPANSION: Inject pressure when the phase actually changes
      int ax = x / AIR_SCALE;
      int ay = y / AIR_SCALE;
      if (ax >= 0 && ax < airW && ay >= 0 && ay < airH) {
        airGrid[ay * airW + ax].pressure += 1.5f;
      }
      wakeNeighbors(x, y);
      return;
    }
  }

  if (current == STEAM) {
    // Steam condenses if it's cold AND clumped (Nucleation)
    if (cells[idx].temp < 10.0f) {
      int sNeighbors = 0;
      if (getPixel(x, y - 1) == STEAM)
        sNeighbors++;
      if (getPixel(x, y + 1) == STEAM)
        sNeighbors++;
      if (getPixel(x - 1, y) == STEAM)
        sNeighbors++;
      if (getPixel(x + 1, y) == STEAM)
        sNeighbors++;

      // Require at least 2 neighbors (a cloud) and a very low chance (~1 in
      // 5000 frames)
      if (sNeighbors >= 2 && GetRandomValue(0, 5000) < 1) {
        cells[idx].id = WATER;
        cells[idx].vx *= 0.1f;
        cells[idx].vy *= 0.1f;
        updated[idx] = 1;
        wakeNeighbors(x, y);
        return;
      }
    }
  }

  // Neighbors
  int dx[] = {0, 0, 1, -1};
  int dy[] = {1, -1, 0, 0};

  for (int i = 0; i < 4; i++) {
    int nx = x + dx[i];
    int ny = y + dy[i];

    // CRITICAL: Check bounds before getIndex
    if (nx < 0 || nx >= width || ny < 0 || ny >= height)
      continue;

    ElementID neighbor = getPixel(nx, ny);
    int nIdx = getIndex(nx, ny);

    // CONTACT BOILING (Handle hot solids before skipping)
    if (current == WATER && cells[nIdx].temp > 100.0f &&
        PROPS[neighbor].isSolid) {
      // Flash heat transfer from hot rock/metal/wood
      cells[idx].temp += 10.0f;
    }

    if (neighbor == ROCK || neighbor == METAL)
      continue;

    if (updated[nIdx])
      continue;

    // 1. LAVA REACTIONS (Extremely reactive)
    if (current == LAVA) {
      if (neighbor == WATER || neighbor == SNOW || neighbor == ICE) {
        if (GetRandomValue(0, 100) < 20) {
          cells[idx].id = ROCK;
          cells[idx].temp = 80.0f;
          cells[nIdx].id = STEAM;
          cells[nIdx].temp = 100.0f;
          updated[idx] = 1;
          updated[nIdx] = 1;
          wakeNeighbors(x, y);
          return;
        }
      }
      if (neighbor == MUD || neighbor == SAND) {
        if (GetRandomValue(0, 100) < 10) {
          cells[nIdx].id = ASH;
          cells[nIdx].temp = 150.0f;
          updated[nIdx] = 1;
          wakeNeighbors(nx, ny);
        }
      }
      if (neighbor == WOOD) {
        if (GetRandomValue(0, 100) < 30) {
          cells[nIdx].id = BWOOD;
          cells[nIdx].temp = 100.0f;
          updated[nIdx] = 1;
          if (getPixel(nx, ny - 1) == EMPTY) {
            setPixel(nx, ny - 1, STEAM);
          }
          wakeNeighbors(nx, ny);
        }
      }
    }

    // 2. FIRE REACTIONS
    if (current == FIRE) {
      if (neighbor == WOOD) {
        if (GetRandomValue(0, 100) > 70) { // Faster combustion start
          cells[nIdx].id = BWOOD;
          updated[nIdx] = 1;
          wakeNeighbors(nx, ny);
        }
      }
      if (neighbor == SAND) {
        cells[nIdx].id = LAVA;
        cells[nIdx].temp = 150.0f;
        updated[nIdx] = 1;
        wakeNeighbors(nx, ny);
      }
      if (neighbor == WATER || neighbor == SNOW || neighbor == ICE) {
        // Transfer a massive burst of heat to the neighbor
        cells[nIdx].temp += 60.0f;

        // Fire is consumed (extinguished)
        cells[idx].id = EMPTY;
        updated[idx] = 1;

        // Wake chunks to ensure the water actually boils next frame
        wakeNeighbors(x, y);
        return;
      }
    }

    // 3. WATER REACTIONS
    if (current == WATER) {
      if (neighbor == SAND) {
        cells[idx].id = MUD;
        cells[nIdx].id = MUD;
        updated[idx] = 1;
        updated[nIdx] = 1;
        wakeNeighbors(x, y);
        return;
      }
      if (neighbor == LAVA) {
        // Lava heats up water rapidly
        cells[idx].temp += 20.0f;
        cells[nIdx].id = ROCK;
        cells[nIdx].temp = 80.0f;
        updated[nIdx] = 1; // Mark ROCK as updated
        wakeNeighbors(x, y);
        // Note: boiling is now handled by the internal phase change check above
        return;
      }
    }

    // 4. STEAM REACTIONS
    // (Internal condensation handled above)

    // 5. BURNING WOOD REACTIONS
    if (current == BWOOD) {
      if (neighbor == WOOD) {
        if (GetRandomValue(0, 100) < 10) { // Faster spreading
          cells[nIdx].id = BWOOD;
          cells[nIdx].temp = 100.0f;
          updated[nIdx] = 1;
          wakeNeighbors(nx, ny);
        }
      }
      if (neighbor == WATER) {
        cells[idx].id = WOOD;
        cells[idx].temp = 20.0f;
        cells[nIdx].id = STEAM;
        cells[nIdx].temp = 100.0f;
        updated[idx] = 1;
        updated[nIdx] = 1;
        wakeNeighbors(x, y);
        return;
      }
    }
  }
}

int Grid::getIndex(int x, int y) const { return y * width + x; }
