#define MAX_WIDTH_MAP 50
#define MAX_HEIGHT_MAP 50
#define TILE_SIZE 16.0f
#define PLAYER_SIZE 20.0f

#define TILE_WATER 0
#define TILE_SAND 1
#define TILE_LAB 3

#include "island_colisions.h"
#include "perlin.h"

uint8_t _map_beach[MAX_WIDTH_MAP * MAX_HEIGHT_MAP];

void GenerateIslandWithPerlin() {
    printf("[ISLAND] Generating island with Perlin noise...\n");
    
    float center_x = MAX_WIDTH_MAP / 2.0f;
    float center_y = MAX_HEIGHT_MAP / 2.0f;
    float max_distance = sqrtf(center_x * center_x + center_y * center_y);
    
    SEED = rand() % 256;
    
    for (int y = 0; y < MAX_HEIGHT_MAP; y++) {
        for (int x = 0; x < MAX_WIDTH_MAP; x++) {
            int index = y * MAX_WIDTH_MAP + x;
            
            float dx = (x - center_x) / center_x;
            float dy = (y - center_y) / center_y;
            float distance = sqrtf(dx * dx + dy * dy);
            
            float noise = perlin2d(x * 0.3f, y * 0.3f, 0.5f, 4);
            
            float value = noise * 0.6f + (1.0f - distance * 0.8f) * 0.4f;
            
            if (value > 0.45f && distance < 1.2f) {
                _map_beach[index] = TILE_SAND;
            } else {
                _map_beach[index] = TILE_WATER;
            }
            
            if (x == (int)center_x && y == (int)center_y) {
                _map_beach[index] = TILE_SAND;
            }
            
            if (x == 0 || x == MAX_WIDTH_MAP - 1 || y == 0 || y == MAX_HEIGHT_MAP - 1) {
                _map_beach[index] = TILE_WATER;
            }
        }
    }
    
    // Сглаживание: убираем одиночные тайлы песка
    for (int y = 1; y < MAX_HEIGHT_MAP - 1; y++) {
        for (int x = 1; x < MAX_WIDTH_MAP - 1; x++) {
            int index = y * MAX_WIDTH_MAP + x;
            
            if (_map_beach[index] == TILE_SAND) {
                int water_count = 0;
                for (int dy = -1; dy <= 1; dy++) {
                    for (int dx = -1; dx <= 1; dx++) {
                        if (dx == 0 && dy == 0) continue;
                        int ni = (y + dy) * MAX_WIDTH_MAP + (x + dx);
                        if (_map_beach[ni] == TILE_WATER) {
                            water_count++;
                        }
                    }
                }
                // Если почти все соседи - вода, делаем этот тайл водой
                if (water_count > 6) {
                    _map_beach[index] = TILE_WATER;
                }
            }
        }
    }
    
    printf("[ISLAND] Generation complete!\n");
}

void CreateMap() {
    GenerateIslandWithPerlin();
    
    SDL_Texture* water_texture = MIR_LoadTexture("./engine/textures/water.png");
    SDL_Texture* sand_texture = MIR_LoadTexture("./engine/textures/sand.png");
    
    float offset_x = -(MAX_WIDTH_MAP * TILE_SIZE) / 2.0f;
    float offset_y = -(MAX_HEIGHT_MAP * TILE_SIZE) / 2.0f;
    
    for (int i = 0; i < MAX_WIDTH_MAP * MAX_HEIGHT_MAP; i++) {
        int x = i % MAX_WIDTH_MAP;
        int y = i / MAX_WIDTH_MAP;
        
        char tag[32];
        sprintf(tag, "tile_%d", i);
        
        MIR_Entity* tile = MIR_CreateEntity(tag);
        
        tile->transform.position = (MIR_Vec2){
            x * TILE_SIZE + TILE_SIZE/2 + offset_x,
            y * TILE_SIZE + TILE_SIZE/2 + offset_y
        };
        tile->transform.scale = (MIR_Vec2){TILE_SIZE, TILE_SIZE};
        
        tile->collider.bounds = (MIR_Rect){
            tile->transform.position.x - TILE_SIZE/2,
            tile->transform.position.y - TILE_SIZE/2,
            TILE_SIZE, TILE_SIZE
        };
        
        if (_map_beach[i] == TILE_SAND) {
            tile->sprite.texture = sand_texture;
            tile->collider.enabled = false;
        } else {
            tile->sprite.texture = water_texture;
            tile->collider.enabled = false;
            tile->collider.on_collision = CollisionOnForOceanInIsland;
            tile->sprite.color = (MIR_Color){0, 14, 81, 255};
        }
        
        if (!tile->sprite.texture) {
            if (_map_beach[i] == TILE_SAND) {
                tile->sprite.color = (MIR_Color){255, 255, 100, 255};
            } else {
                tile->sprite.color = (MIR_Color){0, 12, 69, 255};
            }
        }
    }
    
    float center_tile_x = MAX_WIDTH_MAP / 2.0f;
    float center_tile_y = MAX_HEIGHT_MAP / 2.0f;
    
    int lab_tile_x = (int)(center_tile_x - 2);
    int lab_tile_y = (int)center_tile_y;
    
    printf("[ISLAND] Map created: %d x %d tiles\n", MAX_WIDTH_MAP, MAX_HEIGHT_MAP);
}

void PrintMap() {
    printf("\n[ISLAND MAP]\n");
    for (int y = 0; y < MAX_HEIGHT_MAP; y++) {
        for (int x = 0; x < MAX_WIDTH_MAP; x++) {
            int index = y * MAX_WIDTH_MAP + x;
            if (_map_beach[index] == TILE_SAND) {
                printf("# ");
            } else {
                printf("~ ");
            }
        }
        printf("\n");
    }
    printf("\n");
}