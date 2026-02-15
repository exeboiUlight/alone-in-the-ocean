#include <mirulit.h>
#include "src/scripts/Island.h"
#include "src/scripts/background_ocean.h"
#include "src/scripts/prefubs/generator.h"
#include <mir++.h>

MIR_Entity* player = NULL;

void UpdatePlayer(MIR_Entity* entity, float delta) {
    float speed = 200.0f;
    MIR_Vec2 movement = {0, 0};
    
    // Собираем ввод
    if (MIR_IsKeyDown(SDLK_W)) movement.y -= 1.0f;
    if (MIR_IsKeyDown(SDLK_S)) movement.y += 1.0f;
    if (MIR_IsKeyDown(SDLK_A)) movement.x -= 1.0f;
    if (MIR_IsKeyDown(SDLK_D)) movement.x += 1.0f;
    
    // Нормализуем диагональное движение
    if (movement.x != 0 && movement.y != 0) {
        movement = MIR_Math_Normalize(movement);
    }
    
    // Применяем скорость
    movement.x *= speed * delta;
    movement.y *= speed * delta;
    
    // Сохраняем старую позицию
    MIR_Vec2 old_pos = entity->transform.position;
    MIR_Vec2 new_pos = old_pos;
    
    // Двигаем по X
    if (movement.x != 0) {
        new_pos.x += movement.x;
        
        MIR_Rect new_rect = {
            new_pos.x - PLAYER_SIZE/2,
            old_pos.y - PLAYER_SIZE/2,
            PLAYER_SIZE, PLAYER_SIZE
        };
        
        if (!CheckCollisionWithAnyWall(new_rect, entity)) {
            entity->transform.position.x = new_pos.x;
        } else {
            new_pos.x = old_pos.x; // Откатываем X
        }
    }
    
    // Двигаем по Y
    if (movement.y != 0) {
        new_pos.y += movement.y;
        
        MIR_Rect new_rect = {
            entity->transform.position.x - PLAYER_SIZE/2,
            new_pos.y - PLAYER_SIZE/2,
            PLAYER_SIZE, PLAYER_SIZE
        };
        
        if (!CheckCollisionWithAnyWall(new_rect, entity)) {
            entity->transform.position.y = new_pos.y;
        }
    }
    
    // Обновляем коллайдер
    entity->collider.bounds.x = entity->transform.position.x - PLAYER_SIZE/2;
    entity->collider.bounds.y = entity->transform.position.y - PLAYER_SIZE/2;
    
    MIR_SetCameraTarget(entity->transform.position);
    UpdateOceanOffset(delta);
}

int main() {
    if (!MIR_Init("Alone in the ocean", 800, 600))
        return 1;
    
    printf("=== Alone in the ocean ===\n");
    printf("Generating island with Perlin noise...\n");
    
    InitOceanTexture();

    CreateMap();
    PrintMap();
    
    // Помещаем игрока в центр острова
    float offset_x = -(MAX_WIDTH_MAP * TILE_SIZE) / 2.0f;
    float offset_y = -(MAX_HEIGHT_MAP * TILE_SIZE) / 2.0f;
    float center_x = (MAX_WIDTH_MAP / 2) * TILE_SIZE - TILE_SIZE/2 + offset_x;
    float center_y = (MAX_HEIGHT_MAP / 2) * TILE_SIZE - TILE_SIZE/2 + offset_y;
    
    SDL_Texture* player_texture = MIR_LoadTexture("./engine/textures/player.bmp");
    
    player = MIR_CreateEntity("player");
    player->transform.position = (MIR_Vec2){center_x, center_y};
    player->transform.scale = (MIR_Vec2){PLAYER_SIZE, PLAYER_SIZE};
    player->sprite.texture = player_texture;
    player->update = UpdatePlayer;
    
    // Включаем коллайдер игрока
    player->collider.enabled = true;
    player->collider.bounds = (MIR_Rect){
        player->transform.position.x - PLAYER_SIZE/2,
        player->transform.position.y - PLAYER_SIZE/2,
        PLAYER_SIZE, PLAYER_SIZE
    };
    player->collider.on_collision = CollisionOnForOceanInIsland;

    Generator generator;
    memset(&generator, 0, sizeof(Generator));
    GeneratorStart(&generator, player);
    
    // MIR_SetTargetFPS(60);
    MIR_SetCameraZoom(2.0f);
    
    MIR_ResolveCollisions();

    while (MIR_IsRunning()) {
        MIR_ProcessEvents();
        MIR_BeginFrame();
        
        RenderInfiniteOcean();

        MIR_UpdateEntities();
        MIR_UpdateParticles();
        
        MIR_DrawEntities();
        MIR_DrawParticles();
        
        MIR_EndFrame();
    }
    
    MIR_Shutdown();
    return 0;
}
