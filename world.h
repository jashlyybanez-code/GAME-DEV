#ifndef WORLD_H
#define WORLD_H

#include <stdbool.h>
#include "raylib.h"

#define MAP_GRID_W 80
#define MAP_GRID_H 60
#define MAP_CELL_PX 8
#define MAX_DOORS 6

typedef struct DoorBarrier {
    int colMin, colMax;
    int rowMin, rowMax;
    bool locked;
    bool isMap1Gate;    /* Map 1 gates replace built-in bar art with floor when unlocked */
    int unlockAtCount;  /* Number of collected/defeated objectives required to open */
    Rectangle worldRect;/* Map-pixel rectangle (640x480 space) */
} DoorBarrier;

typedef struct WorldMap {
    int missionIndex; /* 1=Key, 2=Treasure, 3=Guardians */
    bool walkable[MAP_GRID_H][MAP_GRID_W];
    DoorBarrier doors[MAX_DOORS];
    int doorCount;
    Rectangle exitZone; /* Map-pixel exit trigger zone (640x480 space) */
    Vector2 spawnPos;   /* Player spawn foot position in 640x480 space */
} WorldMap;

/* Builds the 80x60 walkable collision grid from the supplied map image */
bool InitWorldMap(WorldMap *world, int missionIndex, const char *imagePath);

/* Unlocks doors whose objective count has been reached; returns true if any newly opened */
bool UpdateWorldDoors(WorldMap *world, int progressCount);

/* Checks if a circular footprint in 640x480 map space is free of walls & locked doors */
bool IsPositionWalkable(const WorldMap *world, Vector2 mapPos, float radius);

/* Moves pos by delta using independent X/Y checks for smooth wall sliding */
void ResolveMovement(const WorldMap *world, Vector2 *pos, Vector2 delta, float radius);

/* Returns true if segment a->b does not cross any solid wall cell */
bool HasLineOfSight(const WorldMap *world, Vector2 a, Vector2 b);

/* Draws unlocked gate openings (Map 1) and glowing lock barriers (Map 2/3) */
void DrawWorldDoors(const WorldMap *world, int progressCount);

#endif /* WORLD_H */
