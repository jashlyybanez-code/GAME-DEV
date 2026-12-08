#include "animation.h"
#include <stdlib.h>
#include <string.h>

static Texture2D LoadTexturePoint(const char *path) {
    Texture2D tex = LoadTexture(path);
    if (tex.id > 0) {
        SetTextureFilter(tex, TEXTURE_FILTER_POINT);
    }
    return tex;
}

/*
 * Game Tittle.jpg has a white outer background around the parchment scroll.
 * Flood-fill from image borders to make only exterior near-white pixels transparent,
 * preserving the warm cream interior of the parchment banner.
 */
static Texture2D LoadTitleBannerTransparent(const char *path) {
    Image img = LoadImage(path);
    if (img.data == NULL) {
        Texture2D empty = { 0 };
        return empty;
    }
    ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    Color *px = (Color *)img.data;
    int w = img.width;
    int h = img.height;
    int total = w * h;

    unsigned char *visited = (unsigned char *)calloc((size_t)total, 1);
    int *queue = (int *)malloc((size_t)total * sizeof(int));
    if (visited && queue) {
        int head = 0, tail = 0;

        /* Seed BFS from all four border edges */
        for (int x = 0; x < w; x++) {
            int top = x;
            int bot = (h - 1) * w + x;
            if (!visited[top]) { visited[top] = 1; queue[tail++] = top; }
            if (!visited[bot]) { visited[bot] = 1; queue[tail++] = bot; }
        }
        for (int y = 0; y < h; y++) {
            int left = y * w;
            int right = y * w + (w - 1);
            if (!visited[left]) { visited[left] = 1; queue[tail++] = left; }
            if (!visited[right]) { visited[right] = 1; queue[tail++] = right; }
        }

        while (head < tail) {
            int idx = queue[head++];
            Color c = px[idx];
            if (c.r > 222 && c.g > 222 && c.b > 220) {
                px[idx].a = 0;
                int x = idx % w;
                int y = idx / w;
                int neighbors[4][2] = { {x - 1, y}, {x + 1, y}, {x, y - 1}, {x, y + 1} };
                for (int k = 0; k < 4; k++) {
                    int nx = neighbors[k][0];
                    int ny = neighbors[k][1];
                    if (nx >= 0 && nx < w && ny >= 0 && ny < h) {
                        int nIdx = ny * w + nx;
                        if (!visited[nIdx]) {
                            visited[nIdx] = 1;
                            queue[tail++] = nIdx;
                        }
                    }
                }
            }
        }
    }
    free(visited);
    free(queue);

    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    if (tex.id > 0) {
        SetTextureFilter(tex, TEXTURE_FILTER_POINT);
    }
    return tex;
}

/*
 * Loads Assets_Objects/map style.png keeping the stone border and aged parchment edge
 * intact, while clearing only the static sample 1..6 diagram from the center so the
 * dynamic 7-node generated BST renders cleanly inside the tablet.
 */
static Texture2D LoadMapStyleTabletTexture(const char *path) {
    Image img = LoadImage(path);
    if (img.data == NULL) {
        Texture2D empty = { 0 };
        return empty;
    }
    ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    Color *px = (Color *)img.data;
    int w = img.width;
    int h = img.height;

    if (w >= 320 && h >= 190) {
        for (int y = 40; y <= 182; y++) {
            Color leftSample  = px[y * w + 46];
            Color rightSample = px[y * w + 312];
            for (int x = 48; x <= 310; x++) {
                float t = (float)(x - 48) / (float)(310 - 48);
                px[y * w + x].r = (unsigned char)(leftSample.r + (rightSample.r - leftSample.r) * t);
                px[y * w + x].g = (unsigned char)(leftSample.g + (rightSample.g - leftSample.g) * t);
                px[y * w + x].b = (unsigned char)(leftSample.b + (rightSample.b - leftSample.b) * t);
                px[y * w + x].a = 255;
            }
        }
    }

    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    if (tex.id > 0) {
        SetTextureFilter(tex, TEXTURE_FILTER_POINT);
    }
    return tex;
}

bool LoadGameAssets(GameAssets *a) {
    memset(a, 0, sizeof(*a));

    a->bgMainMenu     = LoadTexturePoint("assets/converted/Intro Background.png");
    a->bgKingdom      = LoadTexturePoint("assets/converted/Kingdom Background.png");
    a->bgEntrance     = LoadTexturePoint("assets/converted/Guess the number Background.png");
    a->bgVictory      = LoadTexturePoint("assets/converted/Game end background.png");
    a->titleBanner    = LoadTitleBannerTransparent("assets/converted/Game Tittle.png");

    a->mapKeys        = LoadTexturePoint("Map tiles/Key collection map tile.png");
    a->mapTreasures   = LoadTexturePoint("assets/converted/Treasure collection map tile.png");
    a->mapGuardians   = LoadTexturePoint("assets/converted/guardians-map (1).png");
    a->dungeonTileset = LoadTexturePoint("Map tiles/Dungeon tiles spritesheet guardians map.png");

    a->texKnight      = LoadTexturePoint("Characters/Knight Spritesheet.png");
    a->texKing        = LoadTexturePoint("Characters/King spritesheet.png");
    a->texGuard       = LoadTexturePoint("Characters/Guard Spritesheet.png");
    a->texSkeleton    = LoadTexturePoint("Characters/Skeleton Spritesheet.png");
    a->texWitch       = LoadTexturePoint("Characters/Witch Skeleton Spritesheet.png");
    a->texMinotaur    = LoadTexturePoint("Characters/Minotour boss spritesheet.png");

    a->texChest       = LoadTexturePoint("Assets_Objects/Chest.png");
    a->texCoins       = LoadTexturePoint("Assets_Objects/Coins .png");
    a->texHearts      = LoadTexturePoint("Assets_Objects/hearts spritesheet.png");
    a->texKeys        = LoadTexturePoint("Assets_Objects/keys spritesheets.png");
    a->texLifeBar     = LoadTexturePoint("Assets_Objects/Life bar.png");
    a->texPotion      = LoadTexturePoint("Assets_Objects/Potion.png");
    a->texDialogueBox = LoadTexturePoint("Assets_Objects/Text Border dialouge.png");
    a->texMapStyleTablet = LoadMapStyleTabletTexture("Assets_Objects/map style.png");

    a->texWeaponFx    = LoadTexturePoint("Effects_Animation/Weapon animation.png");
    a->texDeathFx     = LoadTexturePoint("Effects_Animation/Death effects.png");
    a->texMinotaurFx  = LoadTexturePoint("Effects_Animation/Minotour effect.png");

    a->loaded = (a->bgMainMenu.id > 0 && a->texKnight.id > 0 &&
                 a->mapKeys.id > 0 && a->mapTreasures.id > 0 && a->mapGuardians.id > 0);
    return a->loaded;
}

void UnloadGameAssets(GameAssets *a) {
    if (!a) return;
    Texture2D *all[] = {
        &a->bgMainMenu, &a->bgKingdom, &a->bgEntrance, &a->bgVictory, &a->titleBanner,
        &a->mapKeys, &a->mapTreasures, &a->mapGuardians, &a->dungeonTileset,
        &a->texKnight, &a->texKing, &a->texGuard, &a->texSkeleton, &a->texWitch, &a->texMinotaur,
        &a->texChest, &a->texCoins, &a->texHearts, &a->texKeys, &a->texLifeBar,
        &a->texPotion, &a->texDialogueBox, &a->texMapStyleTablet,
        &a->texWeaponFx, &a->texDeathFx, &a->texMinotaurFx
    };
    int count = (int)(sizeof(all) / sizeof(all[0]));
    for (int i = 0; i < count; i++) {
        if (all[i]->id > 0) {
            UnloadTexture(*all[i]);
            all[i]->id = 0;
        }
    }
    a->loaded = false;
}

void DrawSpriteFrame(Texture2D tex, Rectangle src, Vector2 footPos, float scale, bool flipX, Color tint) {
    if (tex.id == 0) return;
    float w = src.width * scale;
    float h = src.height * scale;
    Rectangle srcRect = src;
    if (flipX) {
        srcRect.width = -src.width;
    }
    Rectangle dst = { footPos.x, footPos.y, w, h };
    Vector2 origin = { w * 0.5f, h };
    DrawTexturePro(tex, srcRect, dst, origin, 0.0f, tint);
}

/* Knight frames measured directly from Knight Spritesheet.png (text labels excluded) */
Rectangle GetKnightTurnaroundFrame(int poseIndex) {
    static const Rectangle poses[5] = {
        {  71, 30, 127, 162 }, /* Front */
        { 211, 30, 133, 162 }, /* Back */
        { 355, 30, 115, 162 }, /* Left */
        { 495, 30, 116, 162 }, /* Right */
        { 622, 32, 139, 160 }  /* Three-Quarter */
    };
    if (poseIndex < 0) poseIndex = 0;
    if (poseIndex >= 5) poseIndex = 4;
    return poses[poseIndex];
}

Rectangle GetKnightFrame(AnimState state, int frameIndex, int *outFrameCount) {
    static const Rectangle idle[6] = {
        {  74, 235, 139, 162 }, { 230, 239, 139, 158 }, { 386, 241, 139, 156 },
        { 542, 235, 139, 162 }, { 698, 233, 138, 164 }, { 854, 235, 138, 162 }
    };
    static const Rectangle walk[8] = {
        {   88, 445, 141, 162 }, {  261, 446, 126, 161 }, {  403, 445, 145, 162 }, {  574, 443, 130, 164 },
        {  720, 445, 145, 162 }, {  894, 442, 127, 165 }, { 1053, 445, 128, 162 }, { 1198, 445, 141, 162 }
    };
    static const Rectangle atk[8] = {
        {   91, 660, 149, 173 }, {  270, 665, 137, 168 }, {  448, 664, 132, 169 }, {  615, 668, 179, 165 },
        {  806, 669, 167, 164 }, {  985, 669, 155, 164 }, { 1171, 668, 153, 165 }, { 1345, 659, 150, 174 }
    };
    static const Rectangle death[7] = {
        {   83, 885, 187, 166 }, {  290, 889, 188, 162 }, {  498, 903, 192, 152 }, {  698, 925, 201, 134 },
        {  906, 910, 199, 161 }, { 1112, 939, 200, 125 }, { 1316, 955, 201, 108 }
    };

    const Rectangle *arr = idle;
    int count = 6;
    if (state == ANIM_WALK) { arr = walk; count = 8; }
    else if (state == ANIM_ATTACK) { arr = atk; count = 8; }
    else if (state == ANIM_DEATH) { arr = death; count = 7; }

    if (outFrameCount) *outFrameCount = count;
    int idx = ((frameIndex % count) + count) % count;
    if (state == ANIM_DEATH && frameIndex >= count) idx = count - 1;
    return arr[idx];
}

Rectangle GetKingIdleFrame(int frameIndex, int *outFrameCount) {
    static const Rectangle idle[8] = {
        {  26, 325, 167, 117 }, { 198, 328, 167, 116 }, { 369, 333, 152, 111 }, {  524, 325, 148, 115 },
        { 676, 314, 150, 126 }, { 829, 320, 151, 121 }, { 984, 323, 162, 119 }, { 1152, 325, 167, 116 }
    };
    int count = 8;
    if (outFrameCount) *outFrameCount = count;
    return idle[((frameIndex % count) + count) % count];
}

Rectangle GetGuardFrame(AnimState state, int frameIndex, int *outFrameCount) {
    static const Rectangle idle[6] = {
        {  76, 230, 108, 211 }, { 189, 230, 108, 211 }, { 303, 230, 108, 211 },
        { 417, 230, 108, 211 }, { 531, 230, 108, 211 }, { 645, 230, 108, 211 }
    };
    static const Rectangle walk[8] = {
        {  86, 464,  99, 213 }, { 189, 464,  86, 213 }, { 285, 464, 100, 213 }, { 391, 464,  85, 213 },
        { 484, 464,  93, 213 }, { 588, 464,  88, 213 }, { 686, 464,  86, 213 }, { 782, 464,  99, 213 }
    };
    static const Rectangle atk[8] = {
        {   87, 688,  93, 198 }, { 202, 715, 105, 165 }, { 306, 715, 160, 165 }, { 484, 755, 175, 126 },
        {  655, 755, 162, 126 }, { 818, 708, 190, 178 }, { 998, 688,  95, 198 }, { 1101, 688,  93, 198 }
    };
    static const Rectangle death[8] = {
        {  79, 904, 119, 129 }, { 230, 939, 108, 127 }, { 377, 951, 117, 115 }, {  521, 963, 131,  99 },
        { 668, 967, 136,  93 }, { 816, 970, 136,  87 }, { 963, 981, 137,  76 }, { 1111, 982, 137,  74 }
    };

    const Rectangle *arr = idle;
    int count = 6;
    if (state == ANIM_WALK) { arr = walk; count = 8; }
    else if (state == ANIM_ATTACK) { arr = atk; count = 8; }
    else if (state == ANIM_DEATH) { arr = death; count = 8; }

    if (outFrameCount) *outFrameCount = count;
    int idx = ((frameIndex % count) + count) % count;
    if (state == ANIM_DEATH && frameIndex >= count) idx = count - 1;
    return arr[idx];
}

Rectangle GetSkeletonFrame(AnimState state, int frameIndex, int *outFrameCount) {
    static const Rectangle idle[6] = {
        { 65, 270, 143, 137 }, { 219, 272, 143, 135 }, { 374, 265, 143, 142 },
        { 527, 270, 143, 137 }, { 682, 265, 143, 142 }, { 835, 270, 144, 137 }
    };
    static const Rectangle walk[8] = {
        {  66, 467, 151, 145 }, { 225, 457, 130, 155 }, { 373, 466, 145, 146 }, {  534, 456, 123, 153 },
        { 670, 468, 151, 144 }, { 829, 457, 129, 155 }, { 994, 461, 115, 151 }, { 1123, 467, 151, 145 }
    };
    static const Rectangle atk[8] = {
        {  69, 652, 149, 143 }, { 231, 638, 152, 157 }, {  390, 627, 158, 168 }, {  567, 650, 136, 145 },
        { 711, 655, 160, 140 }, { 881, 648, 159, 147 }, { 1045, 655, 145, 141 }, { 1200, 653, 149, 142 }
    };
    static const Rectangle death[8] = {
        {  56, 835, 188, 174 }, {  276, 820, 171, 189 }, {  488, 824, 172, 184 }, {  691, 839, 182, 174 },
        { 895, 852, 196, 158 }, { 1105, 880, 195, 131 }, { 1319, 892, 192, 119 }, { 1529, 896, 193, 115 }
    };

    const Rectangle *arr = idle;
    int count = 6;
    if (state == ANIM_WALK) { arr = walk; count = 8; }
    else if (state == ANIM_ATTACK) { arr = atk; count = 8; }
    else if (state == ANIM_DEATH) { arr = death; count = 8; }

    if (outFrameCount) *outFrameCount = count;
    int idx = ((frameIndex % count) + count) % count;
    if (state == ANIM_DEATH && frameIndex >= count) idx = count - 1;
    return arr[idx];
}

Rectangle GetWitchFrame(AnimState state, int frameIndex, int *outFrameCount) {
    static const Rectangle idle[6] = {
        { 51, 282, 176, 147 }, { 231, 283, 176, 147 }, { 412, 275, 176, 149 },
        { 590, 282, 176, 147 }, { 772, 277, 176, 149 }, { 950, 282, 177, 147 }
    };
    static const Rectangle walk[8] = {
        {  53, 476, 162, 136 }, { 225, 467, 152, 145 }, {  385, 473, 162, 138 }, {  557, 465, 154, 147 },
        { 718, 475, 161, 137 }, { 890, 465, 153, 147 }, { 1056, 464, 154, 147 }, { 1215, 476, 162, 136 }
    };
    static const Rectangle atk[8] = {
        {  57, 672, 162, 135 }, { 234, 669, 155, 131 }, {  404, 658, 173, 142 }, {  590, 667, 167, 132 },
        { 772, 667, 159, 132 }, { 948, 667, 161, 132 }, { 1118, 673, 170, 134 }, { 1297, 673, 162, 134 }
    };
    static const Rectangle death[8] = {
        {  56, 853, 190, 153 }, {  265, 851, 185, 154 }, {  469, 871, 181, 149 }, {  658, 890, 188, 133 },
        { 863, 914, 180, 108 }, { 1061, 925, 180,  98 }, { 1260, 933, 180,  91 }, { 1461, 937, 178,  87 }
    };

    const Rectangle *arr = idle;
    int count = 6;
    if (state == ANIM_WALK) { arr = walk; count = 8; }
    else if (state == ANIM_ATTACK) { arr = atk; count = 8; }
    else if (state == ANIM_DEATH) { arr = death; count = 8; }

    if (outFrameCount) *outFrameCount = count;
    int idx = ((frameIndex % count) + count) % count;
    if (state == ANIM_DEATH && frameIndex >= count) idx = count - 1;
    return arr[idx];
}

Rectangle GetMinotaurFrame(AnimState state, int frameIndex, int *outFrameCount) {
    static const Rectangle idle[6] = {
        {  52, 231, 212, 181 }, { 270, 230, 211, 181 }, {  490, 228, 212, 182 },
        { 708, 231, 212, 181 }, { 926, 232, 211, 180 }, { 1145, 231, 211, 181 }
    };
    static const Rectangle walk[8] = {
        {  53, 437, 190, 149 }, {  246, 422, 189, 164 }, {  439, 435, 189, 151 }, {  632, 433, 190, 153 },
        { 825, 434, 188, 152 }, { 1018, 430, 189, 156 }, { 1210, 434, 189, 151 }, { 1403, 436, 189, 150 }
    };
    static const Rectangle atk[8] = {
        {  57, 656, 183, 142 }, {  252, 621, 177, 180 }, {  444, 609, 176, 190 }, {  640, 621, 197, 178 },
        { 839, 638, 192, 178 }, { 1041, 651, 186, 160 }, { 1231, 643, 169, 167 }, { 1420, 656, 181, 142 }
    };
    static const Rectangle death[7] = {
        {  69, 823, 191, 172 }, {  273, 834, 185, 170 }, {  476, 866, 168, 189 }, {  679, 893, 177, 170 },
        { 876, 908, 191, 154 }, { 1077, 917, 193, 145 }, { 1277, 924, 195, 137 }
    };

    const Rectangle *arr = idle;
    int count = 6;
    if (state == ANIM_WALK) { arr = walk; count = 8; }
    else if (state == ANIM_ATTACK) { arr = atk; count = 8; }
    else if (state == ANIM_DEATH) { arr = death; count = 7; }

    if (outFrameCount) *outFrameCount = count;
    int idx = ((frameIndex % count) + count) % count;
    if (state == ANIM_DEATH && frameIndex >= count) idx = count - 1;
    return arr[idx];
}

Rectangle GetChestFrame(int frameIndex) {
    static const Rectangle frames[4] = {
        {  242, 456, 263, 248 },
        {  615, 442, 265, 265 },
        {  988, 405, 278, 306 },
        { 1360, 387, 291, 324 }
    };
    if (frameIndex < 0) frameIndex = 0;
    if (frameIndex > 3) frameIndex = 3;
    return frames[frameIndex];
}

Rectangle GetCoinFrame(int frameIndex) {
    static const Rectangle frames[6] = {
        {  251, 448, 212, 218 }, {  515, 448, 182, 218 }, {  791, 448, 116, 218 },
        { 1073, 448,  44, 218 }, { 1282, 448, 116, 218 }, { 1498, 448, 182, 218 }
    };
    return frames[((frameIndex % 6) + 6) % 6];
}

Rectangle GetKeyFrame(int keyIndex) {
    static const Rectangle keys[8] = {
        {  281, 182, 246, 302 }, {  670, 177, 179, 312 }, { 1024, 171, 180, 319 }, { 1369, 171, 201, 319 },
        {  331, 571, 146, 312 }, {  669, 565, 180, 318 }, { 1025, 565, 179, 318 }, { 1402, 571, 135, 312 }
    };
    return keys[((keyIndex % 8) + 8) % 8];
}

Rectangle GetHeartFrame(bool full) {
    if (full) return (Rectangle){ 58, 24, 86, 87 };
    return (Rectangle){ 496, 150, 86, 87 };
}

Rectangle GetRedLifeBarFrame(void) {
    return (Rectangle){ 124, 306, 948, 50 };
}

Rectangle GetPotionFrame(int sizeIndex) {
    static const Rectangle pots[3] = {
        { 421, 502, 185, 282 },
        { 794, 367, 288, 423 },
        { 1220, 251, 387, 563 }
    };
    if (sizeIndex < 0) sizeIndex = 0;
    if (sizeIndex > 2) sizeIndex = 2;
    return pots[sizeIndex];
}

Rectangle GetDialogueBoxFrame(void) {
    return (Rectangle){ 69, 115, 597, 260 };
}

Rectangle GetWeaponFxFrame(int frameIndex) {
    static const Rectangle fx[8] = {
        {  207, 467,  45, 101 }, {  319, 421, 141, 246 }, {  528, 411, 150, 263 }, {  725, 408, 172, 271 },
        {  925, 400, 194, 285 }, { 1156, 402, 177, 280 }, { 1392, 420, 140, 245 }, { 1675, 475,  51, 133 }
    };
    return fx[((frameIndex % 8) + 8) % 8];
}

Rectangle GetDeathFxFrame(int frameIndex) {
    static const Rectangle fx[8] = {
        {  124, 497, 179, 245 }, {  346, 470, 178, 271 }, {  551, 438, 187, 302 }, {  770, 427, 189, 313 },
        {  986, 402, 186, 335 }, { 1212, 407, 174, 327 }, { 1429, 415, 171, 305 }, { 1663, 452, 136, 224 }
    };
    return fx[((frameIndex % 8) + 8) % 8];
}

Rectangle GetMinotaurFxFrame(int frameIndex) {
    static const Rectangle fx[8] = {
        {  132, 507, 116, 106 }, {  275, 472, 170, 177 }, {  467, 447, 217, 228 }, {  701, 434, 251, 253 },
        {  971, 454, 203, 211 }, { 1196, 466, 192, 192 }, { 1413, 471, 182, 185 }, { 1621, 482, 162, 164 }
    };
    return fx[((frameIndex % 8) + 8) % 8];
}
