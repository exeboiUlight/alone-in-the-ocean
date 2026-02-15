#ifndef BACKGROUND_OCEAN_H
#define BACKGROUND_OCEAN_H

#define OCEAN_TILE_SIZE 50.0f
#define OCEAN_RENDER_RADIUS 20 // Количество тайлов за пределами экрана

static SDL_Texture* ocean_texture = NULL;
static MIR_Vec2 ocean_offset = {0, 0};

// Инициализация текстур океана
void InitOceanTexture() {
    if (!ocean_texture) {
        ocean_texture = MIR_LoadTexture("./engine/textures/water.png");
    }
}

// Обновление смещения для анимации воды
void UpdateOceanOffset(float delta) {
    ocean_offset.x += delta * 5.0f; // Медленное движение
    ocean_offset.y += delta * 3.0f;
    
    // Зацикливание
    if (ocean_offset.x >= OCEAN_TILE_SIZE) ocean_offset.x -= OCEAN_TILE_SIZE;
    if (ocean_offset.y >= OCEAN_TILE_SIZE) ocean_offset.y -= OCEAN_TILE_SIZE;
}

// Рендеринг бесконечного океана
void RenderInfiniteOcean() {
    if (!_mir_initialized || !_mir) return;
    
    // Вычисляем видимую область в мировых координатах
    float world_left = _mir->camera.position.x - (_mir->width / 2.0f) / _mir->camera.zoom;
    float world_right = _mir->camera.position.x + (_mir->width / 2.0f) / _mir->camera.zoom;
    float world_top = _mir->camera.position.y - (_mir->height / 2.0f) / _mir->camera.zoom;
    float world_bottom = _mir->camera.position.y + (_mir->height / 2.0f) / _mir->camera.zoom;
    
    // Расширяем область рендера на OCEAN_RENDER_RADIUS тайлов
    world_left -= OCEAN_TILE_SIZE * OCEAN_RENDER_RADIUS;
    world_right += OCEAN_TILE_SIZE * OCEAN_RENDER_RADIUS;
    world_top -= OCEAN_TILE_SIZE * OCEAN_RENDER_RADIUS;
    world_bottom += OCEAN_TILE_SIZE * OCEAN_RENDER_RADIUS;
    
    // Вычисляем границы в координатах тайлов
    int start_x = (int)floorf(world_left / OCEAN_TILE_SIZE) - 1;
    int start_y = (int)floorf(world_top / OCEAN_TILE_SIZE) - 1;
    int end_x = (int)ceilf(world_right / OCEAN_TILE_SIZE) + 1;
    int end_y = (int)ceilf(world_bottom / OCEAN_TILE_SIZE) + 1;
    
    // Получаем границы карты острова
    float map_left = -(MAX_WIDTH_MAP * TILE_SIZE) / 2.0f;
    float map_right = (MAX_WIDTH_MAP * TILE_SIZE) / 2.0f;
    float map_top = -(MAX_HEIGHT_MAP * TILE_SIZE) / 2.0f;
    float map_bottom = (MAX_HEIGHT_MAP * TILE_SIZE) / 2.0f;
    
    // Рендерим тайлы океана
    for (int y = start_y; y < end_y; y++) {
        for (int x = start_x; x < end_x; x++) {
            float tile_x = x * OCEAN_TILE_SIZE + OCEAN_TILE_SIZE/2;
            float tile_y = y * OCEAN_TILE_SIZE + OCEAN_TILE_SIZE/2;
            
            // Проверяем, находится ли этот тайл за пределами карты острова
            bool is_outside_map = 
                tile_x < map_left || 
                tile_x > map_right || 
                tile_y < map_top || 
                tile_y > map_bottom;
            
            if (is_outside_map) {
                // Конвертируем в экранные координаты
                float screen_x = (tile_x - _mir->camera.position.x) * _mir->camera.zoom + _mir->width / 2.0f;
                float screen_y = (tile_y - _mir->camera.position.y) * _mir->camera.zoom + _mir->height / 2.0f;
                
                // Проверяем, видим ли тайл на экране
                if (screen_x + OCEAN_TILE_SIZE * _mir->camera.zoom < 0 || 
                    screen_x - OCEAN_TILE_SIZE * _mir->camera.zoom > _mir->width ||
                    screen_y + OCEAN_TILE_SIZE * _mir->camera.zoom < 0 || 
                    screen_y - OCEAN_TILE_SIZE * _mir->camera.zoom > _mir->height) {
                    continue;
                }
                
                SDL_FRect dest_rect = {
                    screen_x - OCEAN_TILE_SIZE * _mir->camera.zoom / 2,
                    screen_y - OCEAN_TILE_SIZE * _mir->camera.zoom / 2,
                    OCEAN_TILE_SIZE * _mir->camera.zoom,
                    OCEAN_TILE_SIZE * _mir->camera.zoom
                };
                
                if (ocean_texture) {
                    // Анимированная текстура с UV-смещением
                    SDL_FRect src_rect = {
                        ocean_offset.x, ocean_offset.y,
                        OCEAN_TILE_SIZE, OCEAN_TILE_SIZE
                    };
                    
                    // Модуляция цвета для глубины
                    float depth_factor = 1.0f;
                    float dist_from_map = fminf(
                        fminf(fabsf(tile_x - map_left), fabsf(tile_x - map_right)),
                        fminf(fabsf(tile_y - map_top), fabsf(tile_y - map_bottom))
                    );
                    depth_factor = MIR_Math_Clamp(dist_from_map / 500.0f, 0.3f, 1.0f);
                    
                    SDL_SetTextureColorMod(ocean_texture, 
                        64 * depth_factor, 
                        64 * depth_factor, 
                        255 * depth_factor);
                    SDL_SetTextureAlphaMod(ocean_texture, 255);
                    
                    SDL_RenderTexture(_mir->renderer, ocean_texture, &src_rect, &dest_rect);
                } else {
                    // Запасной вариант - цветной прямоугольник
                    SDL_SetRenderDrawColor(_mir->renderer, 20, 40, 180, 255);
                    SDL_RenderFillRect(_mir->renderer, &dest_rect);
                }
                
                _mir->draw_calls++;
            }
        }
    }
}

#endif // BACKGROUND_OCEAN_H