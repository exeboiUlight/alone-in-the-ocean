
#define MAX_WIDTH_MAP 10
#define MAX_HEIGHT_MAP 10
#define TILE_SIZE 64.0f
#define PLAYER_SIZE 50.0f

bool CheckCollisionWithAnyWall(MIR_Rect player_rect, MIR_Entity* ignore_entity) {
    for (int i = 0; i < _mir->entity_count; i++) {
        MIR_Entity* e = _mir->entities[i];
        if (e != ignore_entity && strncmp(e->tag, "floor_", 6) == 0) {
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

void CollisionOnForOceanInIsland(MIR_Entity* a, MIR_Entity* b) {
    MIR_Entity* player_entity = (strcmp(a->tag, "player") == 0) ? a : b;
    MIR_Entity* obstacle = (strcmp(a->tag, "player") == 0) ? b : a;
    
    if (strcmp(player_entity->tag, "player") == 0 && 
        strncmp(obstacle->tag, "floor_", 6) == 0) {
        
        MIR_Rect player_rect = player_entity->collider.bounds;
        MIR_Rect obstacle_rect = obstacle->collider.bounds;
        
        // Вычисляем перекрытие по каждой оси
        float overlap_left = (player_rect.x + player_rect.w) - obstacle_rect.x;
        float overlap_right = (obstacle_rect.x + obstacle_rect.w) - player_rect.x;
        float overlap_top = (player_rect.y + player_rect.h) - obstacle_rect.y;
        float overlap_bottom = (obstacle_rect.y + obstacle_rect.h) - player_rect.y;
        
        // Находим наименьшее перекрытие
        float min_overlap = overlap_left;
        MIR_Vec2 push_direction = {-1, 0};
        
        if (overlap_right < min_overlap) {
            min_overlap = overlap_right;
            push_direction = (MIR_Vec2){1, 0};
        }
        if (overlap_top < min_overlap) {
            min_overlap = overlap_top;
            push_direction = (MIR_Vec2){0, -1};
        }
        if (overlap_bottom < min_overlap) {
            min_overlap = overlap_bottom;
            push_direction = (MIR_Vec2){0, 1};
        }
        
        // Пробуем сначала оттолкнуть по оси с наименьшим перекрытием
        MIR_Vec2 new_position = player_entity->transform.position;
        new_position.x += push_direction.x * min_overlap;
        new_position.y += push_direction.y * min_overlap;
        
        MIR_Rect new_rect = {
            new_position.x - PLAYER_SIZE/2,
            new_position.y - PLAYER_SIZE/2,
            PLAYER_SIZE, PLAYER_SIZE
        };
        
        // Если после отталкивания нет коллизий, применяем его
        if (!CheckCollisionWithAnyWall(new_rect, player_entity)) {
            player_entity->transform.position = new_position;
        } else {
            // Иначе пробуем оттолкнуть только по X
            MIR_Vec2 new_position_x = player_entity->transform.position;
            new_position_x.x += push_direction.x * min_overlap;
            
            MIR_Rect new_rect_x = {
                new_position_x.x - PLAYER_SIZE/2,
                player_entity->transform.position.y - PLAYER_SIZE/2,
                PLAYER_SIZE, PLAYER_SIZE
            };
            
            if (!CheckCollisionWithAnyWall(new_rect_x, player_entity)) {
                player_entity->transform.position = new_position_x;
            } else {
                // Или только по Y
                MIR_Vec2 new_position_y = player_entity->transform.position;
                new_position_y.y += push_direction.y * min_overlap;
                
                MIR_Rect new_rect_y = {
                    player_entity->transform.position.x - PLAYER_SIZE/2,
                    new_position_y.y - PLAYER_SIZE/2,
                    PLAYER_SIZE, PLAYER_SIZE
                };
                
                if (!CheckCollisionWithAnyWall(new_rect_y, player_entity)) {
                    player_entity->transform.position = new_position_y;
                }
            }
        }
        
        // Обновляем коллайдер
        player_entity->collider.bounds.x = player_entity->transform.position.x - PLAYER_SIZE/2;
        player_entity->collider.bounds.y = player_entity->transform.position.y - PLAYER_SIZE/2;
    }
}

uint8_t _map_beach[MAX_WIDTH_MAP * MAX_HEIGHT_MAP] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 
    1, 1, 1, 2, 2, 2, 2, 1, 1, 1, 
    1, 1, 1, 2, 2, 2, 2, 1, 1, 1, 
    1, 1, 1, 2, 2, 2, 2, 1, 1, 1, 
    1, 1, 1, 2, 2, 2, 2, 1, 1, 1, 
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 
};

void CreateMap() {
    SDL_Texture* floor_texture = MIR_LoadTexture("./engine/textures/floor.png");
    
    for (int i = 0; i < MAX_WIDTH_MAP * MAX_HEIGHT_MAP; i++) {
        if (_map_beach[i] == 1) {
            int x = i % MAX_WIDTH_MAP;
            int y = i / MAX_WIDTH_MAP;
            
            char tag[32];
            sprintf(tag, "floor_%d", i);
            
            MIR_Entity* floor_entity = MIR_CreateEntity(tag);
            
            floor_entity->sprite.texture = floor_texture;
            
            floor_entity->transform.position = (MIR_Vec2){
                x * TILE_SIZE + TILE_SIZE/2 - (TILE_SIZE*MAX_WIDTH_MAP)/2, 
                y * TILE_SIZE + TILE_SIZE/2 - (TILE_SIZE*MAX_HEIGHT_MAP)/2
            };
            floor_entity->transform.scale = (MIR_Vec2){TILE_SIZE, TILE_SIZE};

            floor_entity->collider.bounds = (MIR_Rect){
                x * TILE_SIZE, 
                y * TILE_SIZE, 
                TILE_SIZE, 
                TILE_SIZE
            };
            floor_entity->collider.on_collision = CollisionOnForOceanInIsland;
            
            if (!floor_entity->sprite.texture) {
                floor_entity->sprite.color = MIR_COLOR_GRAY;
            }
        }
    }
}
