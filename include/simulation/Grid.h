#ifndef GRID_H
#define GRID_H

#include "Elements.h"
#include "raylib.h"
#include <atomic>
#include <mutex>
#include <vector>

// Optimization Constants
// CHUNK_SIZE moved into Grid class as static constexpr

struct Chunk {
  bool active;
  bool nextActive;
  bool dirty; // For physics re-voxelization
  // int movingBits = 0;      // Optional: sub-chunk activity - Removed based on
  // diff interpretation
};

struct AirCell {
  float pressure;
  float vx, vy;
};

struct PixelData {
  ElementID id;
  float vx, vy; // Momentum/Hidden traits
  float rx, ry; // Sub-pixel remainders for kinetic movement
  float temp;   // Temperature
  int life;     // Lifetime for fire/temp
};

class Grid {
public:
  int width, height;
  int chunkWidth, chunkHeight;
  static constexpr int CHUNK_SIZE = 16;
  static constexpr int AIR_SCALE = 8; // Air grid is 8x lower resolution

  std::vector<PixelData> cells;       // Replace ElementID vector
  std::vector<unsigned char> updated; // Use unsigned char for faster clearing
  std::vector<Chunk> chunks;
  std::vector<AirCell> airGrid;
  int airW, airH;

  Grid(int w, int h);

  void update();
  void updateAir();
  void applyAirGust(int x, int y, float forceX, float forceY);
  void clear();
  void setPixel(int x, int y, ElementID id, float vx = 0, float vy = 0,
                float temp = 0, int life = 0);
  ElementID getPixel(int x, int y) const;
  PixelData &getPixelData(int x, int y);
  bool isSolid(int x, int y) const;
  bool isEmpty(int x, int y) const;
  bool canMoveTo(int x, int y, ElementID myId) const;
  void movePixel(int x1, int y1, int x2, int y2);

  // Boundary extraction for physics
  std::vector<Vector2> getChunkVertices(int cx, int cy);

  void handleReactions(int x, int y);

  // Performance Helpers
  void wakeChunk(int x, int y);
  void wakeNeighbors(int x, int y);
  void markUpdated(int x, int y); // Added helper

private:
  int getIndex(int x, int y) const;
  void updateChunk(int cx, int cy);
  void updateCell(int x, int y);
};

#endif // GRID_H
