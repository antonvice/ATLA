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

void Grid::update() {
  // 1. Prepare next state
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
  if (id == EMPTY || id == ROCK)
    return;

  // Direct access to behavior (optimized by skipping virtual overhead if
  // possible, but we'll stick to the requested inheritance for now as the
  // chunking is the bigger win)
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

bool Grid::isEmpty(int x, int y) const { return getPixel(x, y) == EMPTY; }

bool Grid::canMoveTo(int x, int y, ElementID myId) const {
  if (x < 0 || x >= width || y < 0 || y >= height)
    return false;
  ElementID targetId = getPixel(x, y);
  if (targetId == EMPTY)
    return true;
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

void Grid::handleReactions(int x, int y) {
  ElementID current = getPixel(x, y);
  if (current == EMPTY || updated[getIndex(x, y)])
    return;

  // Neighbors
  int dx[] = {0, 0, 1, -1};
  int dy[] = {1, -1, 0, 0};

  for (int i = 0; i < 4; i++) {
    int nx = x + dx[i];
    int ny = y + dy[i];
    ElementID neighbor = getPixel(nx, ny);
    if (neighbor == ROCK)
      continue;
    int nIdx = getIndex(nx, ny);
    if (updated[nIdx])
      continue;

    // Interaction: Water + Sand -> Mud
    if ((current == WATER && neighbor == SAND) ||
        (current == SAND && neighbor == WATER)) {
      cells[getIndex(x, y)] = MUD;
      cells[nIdx] = MUD;
      updated[getIndex(x, y)] = 1;
      updated[nIdx] = 1;
      wakeNeighbors(x, y);
      wakeNeighbors(nx, ny);
      return;
    }

    // Interaction: Water + Water -> Mud (Rare chance sediment simulation)
    if (current == WATER && neighbor == WATER) {
      if (GetRandomValue(0, 10000) == 0) {
        cells[getIndex(x, y)] = MUD;
        updated[getIndex(x, y)] = 1;
        wakeNeighbors(x, y);
        return;
      }
    }
  }
}

int Grid::getIndex(int x, int y) const { return y * width + x; }
