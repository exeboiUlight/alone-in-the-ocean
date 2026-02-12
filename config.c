#include <mirulit.h>
#include "src/scripts/Island.h"

MIR_Entity* player = NULL;

void UpdatePlayer(MIR_Entity* entity, float delta) {
    float speed = 200.0f;
    MIR_Vec2 movement = {0, 0};
    
    // Собираем ввод
    if (MIR_IsKeyDown(SDLK_W))
        movement.y -= 1.0f;
    if (MIR_IsKeyDown(SDLK_S))
        movement.y += 1.0f;
    if (MIR_IsKeyDown(SDLK_A))
        movement.x -= 1.0f;
    if (MIR_IsKeyDown(SDLK_D))
        movement.x += 1.0f;
    
    // Нормализуем диагональное движение
    if (movement.x != 0 && movement.y != 0) {
        movement = MIR_Math_Normalize(movement);
    }
    
    // Применяем скорость
    movement.x *= speed * delta;
    movement.y *= speed * delta;
    
    // Двигаемся сначала по X, потом по Y для лучшего скольжения
    // Пробуем движение по X
    if (movement.x != 0) {
        MIR_Vec2 new_position = entity->transform.position;
        new_position.x += movement.x;
        
        MIR_Rect new_rect = {
            new_position.x - PLAYER_SIZE/2,
            entity->transform.position.y - PLAYER_SIZE/2,
            PLAYER_SIZE, PLAYER_SIZE
        };
        
        if (!CheckCollisionWithAnyWall(new_rect, entity)) {
            entity->transform.position.x = new_position.x;
        }
    }
    
    // Пробуем движение по Y
    if (movement.y != 0) {
        MIR_Vec2 new_position = entity->transform.position;
        new_position.y += movement.y;
        
        MIR_Rect new_rect = {
            entity->transform.position.x - PLAYER_SIZE/2,
            new_position.y - PLAYER_SIZE/2,
            PLAYER_SIZE, PLAYER_SIZE
        };
        
        if (!CheckCollisionWithAnyWall(new_rect, entity)) {
            entity->transform.position.y = new_position.y;
        }
    }
    
    // Обновляем коллайдер
    entity->collider.bounds.x = entity->transform.position.x - PLAYER_SIZE/2;
    entity->collider.bounds.y = entity->transform.position.y - PLAYER_SIZE/2;
    
    MIR_SetCameraTarget(entity->transform.position);
}

int main() {
    if (!MIR_Init("Alone in the ocean", 800, 600))
        return 1;
    
    CreateMap();

    player = MIR_CreateEntity("player");
    player->transform.position = (MIR_Vec2){0, 0};
    player->transform.scale = (MIR_Vec2){PLAYER_SIZE, PLAYER_SIZE};
    player->sprite.color = MIR_COLOR_GREEN;
    player->update = UpdatePlayer;

    player->collider.bounds = (MIR_Rect){
        player->transform.position.x - PLAYER_SIZE/2,
        player->transform.position.y - PLAYER_SIZE/2,
        PLAYER_SIZE, PLAYER_SIZE
    };
    
    MIR_SetTargetFPS(60);
    
    while (MIR_IsRunning()) {
        MIR_ProcessEvents();
        MIR_BeginFrame();
        
        MIR_UpdateEntities();
        MIR_UpdateParticles();
        
        MIR_DrawEntities();
        MIR_DrawParticles();

        MIR_ResolveCollisions();

        MIR_EndFrame();
    }
    
    MIR_Shutdown();
    return 0;
}