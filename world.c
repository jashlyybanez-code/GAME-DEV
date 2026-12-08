#include "world.h"
#include "animation.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static bool IsFloorPixel(Color p) {
    /* Walkable indigo-slate dungeon floor across all three reference maps */
    return (p.r <= 48 && p.g <= 48 && p.b >= 34 && p.b <= 68);
}

static void SetDoorRegionWalkable(WorldMap *world, const DoorBarrier *d, bool walk) {
    for (int r = d->rowMin; r <= d->rowMax; r++) {
        for (int c = d->colMin; c <= d->colMax; c++) {
            if (r >= 0 && r < MAP_GRID_H && c >= 0 && c < MAP_GRID_W) {
                world->walkable[r][c] = walk;
            }
        }
    }
}

bool InitWorldMap(WorldMap *world, int missionIndex, const char *imagePath) {
    memset(world, 0, sizeof(*world));
    world->missionIndex = missionIndex;

    Image img = LoadImage(imagePath);
    if (img.data == NULL) {
        return false;
    }
    ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    Color *px = (Color *)img.data;
    int w = img.width;
    int h = img.height;

    for (int r = 0; r < MAP_GRID_H; r++) {
        for (int c = 0; c < MAP_GRID_W; c++) {
            int floorCount = 0;
            for (int dy = 1; dy < MAP_CELL_PX - 1; dy++) {
                for (int dx = 1; dx < MAP_CELL_PX - 1; dx++) {
                    int py = r * MAP_CELL_PX + dy;
                    int pxX = c * MAP_CELL_PX + dx;
                    if (pxX < w && py < h && IsFloorPixel(px[py * w + pxX])) {
                        floorCount++;
                    }
                }
            }
            world->walkable[r][c] = (floorCount >= 18);
        }
    }
    UnloadImage(img);

    /* Keep outer 1-cell border solid except intentional exit corridor when unlocked */
    for (int c = 0; c < MAP_GRID_W; c++) {
        world->walkable[0][c] = false;
        world->walkable[MAP_GRID_H - 1][c] = false;
    }
    for (int r = 0; r < MAP_GRID_H; r++) {
        world->walkable[r][0] = false;
        world->walkable[r][MAP_GRID_W - 1] = false;
    }

    if (missionIndex == 1) {
        world->spawnPos = (Vector2){ 46.0f, 212.0f };
        world->exitZone = (Rectangle){ 510.0f, 444.0f, 70.0f, 32.0f };

        /* 5 built-in dungeon gates in Key collection map tile.png */
        world->doorCount = 6;
        /* Door 0: Entrance -> Top-Left room (unlocks after key 1: Root 40) */
        world->doors[0] = (DoorBarrier){ 23, 30, 16, 18, true, true, 1, { 184, 130, 64, 18 } };
        /* Door 1: Top-Left -> Top-Right room (unlocks after key 2: 20) */
        world->doors[1] = (DoorBarrier){ 43, 45, 7, 12, true, true, 2, { 347, 56, 18, 48 } };
        /* Door 2: Top-Right -> Mid-Right room (unlocks after key 3: 10) */
        world->doors[2] = (DoorBarrier){ 48, 55, 20, 22, true, true, 3, { 384, 162, 64, 18 } };
        /* Door 3: Lower corridor -> Bot-Mid room (unlocks after key 5: 60) */
        world->doors[3] = (DoorBarrier){ 41, 43, 39, 44, true, true, 5, { 331, 312, 18, 48 } };
        /* Door 4: Bot-Mid -> Bot-Right room (unlocks after key 6: 50) */
        world->doors[4] = (DoorBarrier){ 61, 63, 39, 44, true, true, 6, { 491, 312, 18, 48 } };
        /* Door 5: Final exit corridor barrier (unlocks after all 7 keys) */
        world->doors[5] = (DoorBarrier){ 65, 73, 55, 56, true, false, 7, { 520, 440, 72, 14 } };

        for (int i = 0; i < world->doorCount; i++) {
            SetDoorRegionWalkable(world, &world->doors[i], false);
        }
    } else if (missionIndex == 2) {
        world->spawnPos = (Vector2){ 104.0f, 38.0f };
        world->exitZone = (Rectangle){ 512.0f, 446.0f, 80.0f, 30.0f };

        /* Lock the bottom-right exit until all 7 treasures are collected in In-order */
        world->doorCount = 1;
        world->doors[0] = (DoorBarrier){ 64, 74, 55, 56, true, false, 7, { 512, 440, 82, 14 } };
        SetDoorRegionWalkable(world, &world->doors[0], false);
    } else {
        world->spawnPos = (Vector2){ 584.0f, 128.0f };
        world->exitZone = (Rectangle){ 436.0f, 446.0f, 108.0f, 30.0f };

        /* Lock the bottom-right boss exit until all 7 guardians are defeated in Post-order */
        world->doorCount = 1;
        world->doors[0] = (DoorBarrier){ 54, 68, 55, 56, true, false, 7, { 434, 440, 112, 14 } };
        SetDoorRegionWalkable(world, &world->doors[0], false);
    }

    return true;
}

bool UpdateWorldDoors(WorldMap *world, int progressCount) {
    bool openedAny = false;
    for (int i = 0; i < world->doorCount; i++) {
        if (world->doors[i].locked && progressCount >= world->doors[i].unlockAtCount) {
            world->doors[i].locked = false;
            SetDoorRegionWalkable(world, &world->doors[i], true);
            openedAny = true;
        }
    }
    return openedAny;
}

bool IsPositionWalkable(const WorldMap *world, Vector2 mapPos, float radius) {
    float left   = mapPos.x - radius;
    float right  = mapPos.x + radius;
    float top    = mapPos.y - radius * 0.75f;
    float bottom = mapPos.y + 2.0f;

    if (left < 4.0f || right > (float)MAP_TEX_W - 4.0f ||
        top < 4.0f || bottom > (float)MAP_TEX_H - 4.0f) {
        return false;
    }

    int c0 = (int)(left / MAP_CELL_PX);
    int c1 = (int)(right / MAP_CELL_PX);
    int r0 = (int)(top / MAP_CELL_PX);
    int r1 = (int)(bottom / MAP_CELL_PX);

    for (int r = r0; r <= r1; r++) {
        for (int c = c0; c <= c1; c++) {
            if (r < 0 || r >= MAP_GRID_H || c < 0 || c >= MAP_GRID_W) {
                return false;
            }
            if (!world->walkable[r][c]) {
                return false;
            }
        }
    }
    return true;
}

void ResolveMovement(const WorldMap *world, Vector2 *pos, Vector2 delta, float radius) {
    Vector2 tryX = { pos->x + delta.x, pos->y };
    if (IsPositionWalkable(world, tryX, radius)) {
        pos->x = tryX.x;
    }
    Vector2 tryY = { pos->x, pos->y + delta.y };
    if (IsPositionWalkable(world, tryY, radius)) {
        pos->y = tryY.y;
    }
}

bool HasLineOfSight(const WorldMap *world, Vector2 a, Vector2 b) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float dist = sqrtf(dx * dx + dy * dy);
    int steps = (int)(dist / 4.0f) + 1;
    for (int i = 1; i < steps; i++) {
        float t = (float)i / (float)steps;
        int c = (int)((a.x + dx * t) / MAP_CELL_PX);
        int r = (int)((a.y + dy * t) / MAP_CELL_PX);
        if (r < 0 || r >= MAP_GRID_H || c < 0 || c >= MAP_GRID_W || !world->walkable[r][c]) {
            return false;
        }
    }
    return true;
}

void DrawWorldDoors(const WorldMap *world, int progressCount) {
    (void)progressCount;
    const Color floorIndigo = { 33, 31, 48, 255 };

    for (int i = 0; i < world->doorCount; i++) {
        const DoorBarrier *d = &world->doors[i];
        Rectangle r = {
            d->worldRect.x * WORLD_SCALE,
            d->worldRect.y * WORLD_SCALE,
            d->worldRect.width * WORLD_SCALE,
            d->worldRect.height * WORLD_SCALE
        };

        if (!d->locked) {
            if (d->isMap1Gate) {
                /* Erase the closed gate bars to match 17.png open floor look */
                DrawRectangleRec(r, floorIndigo);
            }
            /* Unlocked exit portal shimmer */
            if (!d->isMap1Gate) {
                Rectangle ex = {
                    world->exitZone.x * WORLD_SCALE,
                    world->exitZone.y * WORLD_SCALE,
                    world->exitZone.width * WORLD_SCALE,
                    world->exitZone.height * WORLD_SCALE
                };
                DrawRectangleRec(ex, (Color){ 60, 220, 130, 75 });
                DrawText("EXIT OPEN", (int)ex.x + 28, (int)ex.y + 18, 26, (Color){ 170, 255, 200, 255 });
            }
        } else {
            if (!d->isMap1Gate) {
                DrawRectangleRec(r, (Color){ 170, 45, 45, 190 });
                DrawRectangleLinesEx(r, 3.0f, GOLD);
                DrawText("LOCKED", (int)(r.x + r.width * 0.5f - 46), (int)r.y + 6, 22, WHITE);
            } else {
                /* Subtle highlight showing how many keys are needed */
                DrawRectangleLinesEx(r, 2.0f, (Color){ 220, 175, 70, 120 });
            }
        }
    }
}
