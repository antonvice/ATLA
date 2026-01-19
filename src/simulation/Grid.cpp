#include "simulation/Grid.h"
#include <algorithm>
#include <iostream>
#include <thread>
#include <vector>

Grid::Grid(int w, int h) : width(w), height(h) {
  cells.assign(w * h, EMPTY);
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
  // 1. Friction / Dissipation
  for (auto &cell : airGrid) {
    cell.vx *= 0.95f;
    cell.vy *= 0.95f;
    cell.pressure *= 0.98f;
  }

  // 2. Diffusion (High pressure pushes to low pressure)
  // Basic implementation: neighbors average out
  for (int ay = 1; ay < airH - 1; ay++) {
    for (int ax = 1; ax < airW - 1; ax++) {
      AirCell &c = airGrid[ay * airW + ax];

      // Pressure to Velocity
      float dx = airGrid[ay * airW + (ax - 1)].pressure -
                 airGrid[ay * airW + (ax + 1)].pressure;
      float dy = airGrid[(ay - 1) * airW + ax].pressure -
                 airGrid[(ay + 1) * airW + ax].pressure;

      c.vx += dx * 0.1f;
      c.vy += dy * 0.1f;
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
  std::fill(cells.begin(), cells.end(), EMPTY);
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
  if (updated[idx])
    return;

  ElementID id = cells[idx];
  if (id == EMPTY)
    return;

  // --- Apply Air Field Velocity ---
  int ax = x / AIR_SCALE;
  int ay = y / AIR_SCALE;
  AirCell &air = airGrid[ay * airW + ax];

  // Threshold to prevent jitter, but allow strong gusts to lift sand/water
  if (abs(air.vx) > 0.5f || abs(air.vy) > 0.5f) {
    int tx = x + (int)air.vx;
    int ty = y + (int)air.vy;

    if (canMoveTo(tx, ty, id)) {
      movePixel(x, y, tx, ty);
      return; // Air took priority this frame
    }
  }

  BEHAVIORS[id]->update(x, y, *this);
  handleReactions(x, y);
}

void Grid::setPixel(int x, int y, ElementID id) {
  if (x < 0 || x >= width || y < 0 || y >= height)
    return;
  cells[getIndex(x, y)] = id;
  wakeNeighbors(x, y);
}

ElementID Grid::getPixel(int x, int y) const {
  if (x < 0 || x >= width || y < 0 || y >= height)
    return ROCK;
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

  // Solids do not displace other Solids (prevents mixing/sinking into piles)
  if (PROPS[targetId].isSolid && PROPS[myId].isSolid)
    return false;

  return PROPS[targetId].density < PROPS[myId].density;
}

void Grid::movePixel(int x1, int y1, int x2, int y2) {
  int idx1 = getIndex(x1, y1);
  int idx2 = getIndex(x2, y2);

  std::swap(cells[idx1], cells[idx2]);
  updated[idx2] = 1;

  // Wake chunks for both positions
  wakeNeighbors(x1, y1);
  wakeNeighbors(x2, y2);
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
  int idx = getIndex(x, y); // Define idx here
  if (current == EMPTY || updated[idx])
    return;

  // Neighbors
  int dx[] = {0, 0, 1, -1};
  int dy[] = {1, -1, 0, 0};

  for (int i = 0; i < 4; i++) {
    int nx = x + dx[i];
    int ny = y + dy[i];
    ElementID neighbor = getPixel(nx, ny);
    if (neighbor == ROCK || neighbor == METAL)
      continue;
    int nIdx = getIndex(nx, ny);
    if (updated[nIdx])
      continue; // Added this check to prevent double updates

    // 1. LAVA REACTIONS (Extremely reactive)
    if (current == LAVA) {
      if (neighbor == WATER || neighbor == SNOW || neighbor == ICE) {
        // Stochastic reaction to allow "seeping" before solidifying
        if (GetRandomValue(0, 100) < 20) {
          cells[idx] = ROCK;
          cells[nIdx] = STEAM;
          updated[idx] = 1;
          updated[nIdx] = 1;
          wakeNeighbors(x, y);
          return;
        }
      }
      if (neighbor == WOOD) {
        cells[nIdx] = BWOOD; // Lava ignites wood
        updated[nIdx] = 1;
        wakeNeighbors(nx, ny);
      }
    }

    // 2. FIRE REACTIONS
    if (current == FIRE) {
      if (neighbor == WOOD) {
        if (GetRandomValue(0, 100) > 90) { // Keep slow probability
          cells[nIdx] = BWOOD;             // Fire ignites wood
          updated[nIdx] = 1;
        }
      }
      if (neighbor == BWOOD) {
        // Spreading between burning wood?
        // Or maybe BWOOD neighbor to WOOD?
        // Let's add BWood spreading to Wood logic below, or here if neighbor is
        // Wood But here 'current' is FIRE. If Neighbor is BWOOD, nothing
        // happens.
      }
      if (neighbor == SAND) {
        cells[nIdx] = LAVA; // Melt sand into lava
        updated[nIdx] = 1;
        wakeNeighbors(nx, ny);
      }
      if (neighbor == WATER || neighbor == SNOW || neighbor == ICE) {
        cells[idx] = STEAM;
        if (neighbor != WATER)
          cells[nIdx] = WATER; // Melt ice/snow
        updated[idx] = 1;
        wakeNeighbors(x, y);
        return;
      }
    }

    // 3. WATER REACTIONS
    if (current == WATER) {
      if (neighbor == SAND) {
        cells[idx] = MUD;
        cells[nIdx] = MUD;
        updated[idx] = 1;
        updated[nIdx] = 1;
        wakeNeighbors(x, y);
        return;
      }
      if (neighbor == LAVA) {
        cells[idx] = STEAM;
        cells[nIdx] = ROCK;
        updated[idx] = 1;
        updated[nIdx] = 1;
        return;
      }
    }

    // 4. BURNING WOOD REACTIONS
    if (current == BWOOD) {
      if (neighbor == WOOD) {
        if (GetRandomValue(0, 100) < 5) { // Slow spread
          cells[nIdx] = BWOOD;
          updated[nIdx] = 1;
          wakeNeighbors(nx, ny);
        }
      }
      if (neighbor == WATER) {
        // Extinguish
        cells[idx] = WOOD; // Wet wood / Extinguished
        cells[nIdx] = STEAM;
        updated[idx] = 1;
        updated[nIdx] = 1;
        wakeNeighbors(x, y);
        return;
      }
    }
  }
}

int Grid::getIndex(int x, int y) const { return y * width + x; }
