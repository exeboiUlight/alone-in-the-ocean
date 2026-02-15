#ifndef ISLAND_COLLISIONS_H
#define ISLAND_COLLISIONS_H

#include <mirulit.h>

// Проверка коллизии с любым тайлом песка
bool CheckCollisionWithAnyWall(MIR_Rect player_rect, MIR_Entity* ignore_entity) {
    for (int i = 0; i < _mir->entity_count; i++) {
        MIR_Entity* e = _mir->entities[i];
        
        // Пропускаем себя и неактивные коллайдеры
        if (!e || e == ignore_entity || !e->collider.enabled) continue;
        
        // Проверяем только тайлы с песком
        if (strncmp(e->tag, "tile_", 5) == 0) {
            if (player_rect.x < e->collider.bounds.x + e->collider.bounds.w &&
                player_rect.x + player_rect.w > e->collider.bounds.x &&
                player_rect.y < e->collider.bounds.y + e->collider.bounds.h &&
                player_rect.y + player_rect.h > e->collider.bounds.y) {
                return true;
            }
        }
    }
    return false;
}

// Обработка коллизии
void CollisionOnForOceanInIsland(MIR_Entity* a, MIR_Entity* b) {
    // Определяем кто игрок
    MIR_Entity* player_entity = NULL;
    MIR_Entity* obstacle = NULL;
    
    if (strcmp(a->tag, "player") == 0) {
        player_entity = a;
        obstacle = b;
    } else if (strcmp(b->tag, "player") == 0) {
        player_entity = b;
        obstacle = a;
    } else {
        return;
    }
    
    // Проверяем что это коллизия игрока с тайлом
    if (strncmp(obstacle->tag, "tile_", 5) != 0) return;
    
    // Получаем прямоугольники
    MIR_Rect player_rect = {
        player_entity->transform.position.x - PLAYER_SIZE/2,
        player_entity->transform.position.y - PLAYER_SIZE/2,
        PLAYER_SIZE, PLAYER_SIZE
    };
    
    MIR_Rect obstacle_rect = obstacle->collider.bounds;
    
    // Вычисляем перекрытие
    float overlap_left = player_rect.x + player_rect.w - obstacle_rect.x;
    float overlap_right = obstacle_rect.x + obstacle_rect.w - player_rect.x;
    float overlap_top = player_rect.y + player_rect.h - obstacle_rect.y;
    float overlap_bottom = obstacle_rect.y + obstacle_rect.h - player_rect.y;
    
    // Находим наименьшее перекрытие
    float min_overlap = overlap_left;
    float push_x = -overlap_left;
    float push_y = 0;
    
    if (overlap_right < min_overlap) {
        min_overlap = overlap_right;
        push_x = overlap_right;
        push_y = 0;
    }
    if (overlap_top < min_overlap) {
        min_overlap = overlap_top;
        push_x = 0;
        push_y = -overlap_top;
    }
    if (overlap_bottom < min_overlap) {
        min_overlap = overlap_bottom;
        push_x = 0;
        push_y = overlap_bottom;
    }
    
    // Отталкиваем игрока
    player_entity->transform.position.x += push_x;
    player_entity->transform.position.y += push_y;
    
    // Обновляем коллайдер
    player_entity->collider.bounds.x = player_entity->transform.position.x - PLAYER_SIZE/2;
    player_entity->collider.bounds.y = player_entity->transform.position.y - PLAYER_SIZE/2;
}

#endif // ISLAND_COLLISIONS_H