// ==================== МОДУЛЬ ТЕКСТА И ВВОДА (SDL3_ttf) ====================
// Файл: mirulit_textinput.h

#ifndef MIRULIT_TEXTINPUT_H
#define MIRULIT_TEXTINPUT_H

// ==================== СТРУКТУРЫ ====================

// Текстовый объект для сущности
typedef struct {
    char* text;                    // Текст
    TTF_Font* font;                 // Шрифт
    SDL_Color color;                // Цвет текста (SDL_Color для TTF функций)
    SDL_Color background_color;      // Цвет фона
    float font_size;                 // Размер шрифта (float в SDL3_ttf)
    bool centered;                   // Центрировать текст
    bool wrap;                       // Перенос слов
    int wrap_length;                  // Длина переноса в пикселях
    SDL_Surface* surface;            // Поверхность с текстом
    SDL_Texture* texture;             // Текстура из поверхности
    bool texture_dirty;               // Нужно ли обновить текстуру
    MIR_Rect bounds;                  // Границы текста
} MIR_TextObject;

// Объект ввода текста
typedef struct MIR_TextInput MIR_TextInput;

struct MIR_TextInput {
    char* text;                       // Текущий текст
    char* placeholder;                 // Текст-подсказка
    int max_length;                    // Максимальная длина
    int cursor_pos;                    // Позиция курсора
    int selection_start;                // Начало выделения
    int selection_end;                  // Конец выделения
    bool active;                        // Активно ли поле ввода
    bool password_mode;                 // Режим пароля
    char password_char;                 // Символ для пароля
    
    // Шрифт и цвета
    TTF_Font* font;                     // Шрифт
    SDL_Color text_color;                // Цвет текста
    SDL_Color placeholder_color;          // Цвет подсказки
    SDL_Color background_color;           // Цвет фона
    SDL_Color border_color;               // Цвет рамки
    SDL_Color cursor_color;               // Цвет курсора
    SDL_Color selection_color;            // Цвет выделения
    int border_width;                     // Толщина рамки
    int padding;                          // Внутренний отступ
    int cursor_width;                     // Ширина курсора
    float cursor_blink_time;              // Время мигания курсора
    
    // Положение и размеры
    MIR_Rect rect;                        // Прямоугольник поля ввода
    MIR_Rect text_rect;                   // Область для текста
    
    // Кэшированные текстуры
    SDL_Surface* text_surface;            // Поверхность с текстом
    SDL_Surface* placeholder_surface;      // Поверхность с подсказкой
    SDL_Texture* text_texture;             // Текстура текста
    SDL_Texture* placeholder_texture;       // Текстура подсказки
    bool texture_dirty;                    // Нужно ли обновить текстуру
    
    // Курсор
    float cursor_timer;                    // Таймер для мигания
    bool cursor_visible;                   // Видимость курсора
    int scroll_offset;                      // Смещение при прокрутке
    
    // Callback'и (используем void* для избежания проблем с типами)
    void* on_text_changed;
    void* on_enter_pressed;
    void* on_focus_gained;
    void* on_focus_lost;
};

// ==================== ФУНКЦИИ ДЛЯ ТЕКСТА ====================

// Создание текстового объекта для сущности
static void MIR_TextInit(MIR_Entity* entity, const char* text, TTF_Font* font, MIR_Color color) {
    if (!entity) return;
    
    // Выделяем память для текста
    entity->text.content = (char*)calloc(1, 256);
    if (text) {
        strncpy(entity->text.content, text, 255);
    }
    
    entity->text.color = color;
    entity->text.font_size = 16;
    entity->text.visible = true;
    entity->text.on_text_changed = NULL;
    
    // Создаем текстовый объект
    MIR_TextObject* text_obj = (MIR_TextObject*)calloc(1, sizeof(MIR_TextObject));
    text_obj->text = entity->text.content;
    text_obj->font = font;
    text_obj->color = (SDL_Color){color.r, color.g, color.b, color.a};
    text_obj->background_color = (SDL_Color){0, 0, 0, 0};
    text_obj->font_size = TTF_GetFontSize(font);
    text_obj->centered = false;
    text_obj->wrap = false;
    text_obj->wrap_length = 0;
    text_obj->surface = NULL;
    text_obj->texture = NULL;
    text_obj->texture_dirty = true;
    
    entity->components[entity->component_count++] = text_obj;
}

// Установка текста сущности
static void MIR_SetText(MIR_Entity* entity, const char* text) {
    if (!entity || !entity->text.content || !text) return;
    
    strncpy(entity->text.content, text, 255);
    
    // Помечаем для обновления
    for (int i = 0; i < entity->component_count; i++) {
        MIR_TextObject* text_obj = (MIR_TextObject*)entity->components[i];
        if (text_obj && text_obj->text == entity->text.content) {
            text_obj->texture_dirty = true;
            break;
        }
    }
    
    if (entity->text.on_text_changed) {
        entity->text.on_text_changed(entity);
    }
}

// Отрисовка текста сущности
static void MIR_DrawText(MIR_Entity* entity) {
    if (!_mir_initialized || !_mir || !entity || !entity->visible || !entity->text.visible) {
        return;
    }
    
    // Находим текстовый объект
    MIR_TextObject* text_obj = NULL;
    for (int i = 0; i < entity->component_count; i++) {
        text_obj = (MIR_TextObject*)entity->components[i];
        if (text_obj && text_obj->text == entity->text.content) {
            break;
        }
        text_obj = NULL;
    }
    
    if (!text_obj || !text_obj->font) return;
    
    // Обновляем текстуру если нужно
    if (text_obj->texture_dirty || !text_obj->texture) {
        if (text_obj->texture) {
            SDL_DestroyTexture(text_obj->texture);
            text_obj->texture = NULL;
        }
        if (text_obj->surface) {
            SDL_DestroySurface(text_obj->surface);
            text_obj->surface = NULL;
        }
        
        // Создаем поверхность с текстом
        size_t text_len = strlen(text_obj->text);
        
        if (text_obj->wrap && text_obj->wrap_length > 0) {
            text_obj->surface = TTF_RenderText_Blended_Wrapped(
                text_obj->font, text_obj->text, text_len, text_obj->color, text_obj->wrap_length);
        } else {
            text_obj->surface = TTF_RenderText_Blended(
                text_obj->font, text_obj->text, text_len, text_obj->color);
        }
        
        if (text_obj->surface) {
            text_obj->texture = SDL_CreateTextureFromSurface(_mir->renderer, text_obj->surface);
            text_obj->bounds.w = text_obj->surface->w;
            text_obj->bounds.h = text_obj->surface->h;
            SDL_DestroySurface(text_obj->surface);
            text_obj->surface = NULL;
            text_obj->texture_dirty = false;
        }
    }
    
    if (!text_obj->texture) return;
    
    // Позиция с учетом камеры
    float world_x = (entity->transform.position.x - _mir->camera.position.x) * 
                    _mir->camera.zoom + _mir->width / 2.0f;
    float world_y = (entity->transform.position.y - _mir->camera.position.y) * 
                    _mir->camera.zoom + _mir->height / 2.0f;
    
    SDL_FRect dest_rect;
    if (text_obj->centered) {
        dest_rect.x = world_x - (text_obj->bounds.w * _mir->camera.zoom) / 2;
        dest_rect.y = world_y - (text_obj->bounds.h * _mir->camera.zoom) / 2;
    } else {
        dest_rect.x = world_x;
        dest_rect.y = world_y;
    }
    dest_rect.w = text_obj->bounds.w * _mir->camera.zoom;
    dest_rect.h = text_obj->bounds.h * _mir->camera.zoom;
    
    // Рисуем фон если нужно
    if (text_obj->background_color.a > 0) {
        SDL_SetRenderDrawColor(_mir->renderer, 
                              text_obj->background_color.r,
                              text_obj->background_color.g,
                              text_obj->background_color.b,
                              text_obj->background_color.a);
        SDL_RenderFillRect(_mir->renderer, &dest_rect);
    }
    
    // Рисуем текст
    SDL_RenderTexture(_mir->renderer, text_obj->texture, NULL, &dest_rect);
    _mir->draw_calls++;
}

// ==================== ФУНКЦИИ ДЛЯ ПОЛЯ ВВОДА ====================

// Создание поля ввода
static MIR_TextInput* MIR_CreateTextInput(TTF_Font* font, MIR_Rect rect) {
    MIR_TextInput* input = (MIR_TextInput*)calloc(1, sizeof(MIR_TextInput));
    if (!input) return NULL;
    
    input->text = (char*)calloc(1, 256);
    input->placeholder = (char*)calloc(1, 256);
    input->max_length = 255;
    input->cursor_pos = 0;
    input->selection_start = -1;
    input->selection_end = -1;
    input->active = false;
    input->password_mode = false;
    input->password_char = '*';
    
    input->font = font;
    input->text_color = (SDL_Color){255, 255, 255, 255};
    input->placeholder_color = (SDL_Color){128, 128, 128, 255};
    input->background_color = (SDL_Color){40, 40, 40, 255};
    input->border_color = (SDL_Color){100, 100, 100, 255};
    input->cursor_color = (SDL_Color){255, 255, 255, 255};
    input->selection_color = (SDL_Color){80, 120, 200, 128};
    input->border_width = 2;
    input->padding = 5;
    input->cursor_width = 2;
    input->cursor_blink_time = 0.5f;
    
    input->rect = rect;
    input->text_rect.x = rect.x + input->padding;
    input->text_rect.y = rect.y + input->padding;
    input->text_rect.w = rect.w - input->padding * 2;
    input->text_rect.h = rect.h - input->padding * 2;
    
    input->cursor_timer = 0;
    input->cursor_visible = true;
    input->scroll_offset = 0;
    input->texture_dirty = true;
    
    // Инициализируем callback'и
    input->on_text_changed = NULL;
    input->on_enter_pressed = NULL;
    input->on_focus_gained = NULL;
    input->on_focus_lost = NULL;
    
    return input;
}

// Уничтожение поля ввода
static void MIR_DestroyTextInput(MIR_TextInput* input) {
    if (!input) return;
    
    if (input->text) free(input->text);
    if (input->placeholder) free(input->placeholder);
    
    if (input->text_surface) SDL_DestroySurface(input->text_surface);
    if (input->placeholder_surface) SDL_DestroySurface(input->placeholder_surface);
    if (input->text_texture) SDL_DestroyTexture(input->text_texture);
    if (input->placeholder_texture) SDL_DestroyTexture(input->placeholder_texture);
    
    free(input);
}

// Установка текста
static void MIR_SetInputText(MIR_TextInput* input, const char* text) {
    if (!input || !text) return;
    
    strncpy(input->text, text, input->max_length);
    input->cursor_pos = strlen(input->text);
    input->selection_start = -1;
    input->selection_end = -1;
    input->texture_dirty = true;
}

// Установка подсказки
static void MIR_SetPlaceholder(MIR_TextInput* input, const char* text) {
    if (!input || !text) return;
    strncpy(input->placeholder, text, 255);
    input->texture_dirty = true;
}

// Вставка символа
static void MIR_InputInsertChar(MIR_TextInput* input, char c) {
    if (!input || !input->text) return;
    
    int len = strlen(input->text);
    if (len >= input->max_length) return;
    
    // Если есть выделение, удаляем его
    if (input->selection_start != -1 && input->selection_end != -1) {
        int start = input->selection_start;
        int end = input->selection_end;
        if (start > end) {
            int temp = start;
            start = end;
            end = temp;
        }
        
        // Сдвигаем текст
        for (int i = end; i <= len; i++) {
            input->text[i - (end - start)] = input->text[i];
        }
        input->cursor_pos = start;
        input->selection_start = -1;
        input->selection_end = -1;
        len = strlen(input->text);
    }
    
    // Вставляем символ
    for (int i = len; i >= input->cursor_pos; i--) {
        input->text[i + 1] = input->text[i];
    }
    input->text[input->cursor_pos] = c;
    input->cursor_pos++;
    input->texture_dirty = true;
}

// Удаление символа (backspace)
static void MIR_InputBackspace(MIR_TextInput* input) {
    if (!input || !input->text) return;
    
    int len = strlen(input->text);
    if (len == 0) return;
    
    // Если есть выделение, удаляем его
    if (input->selection_start != -1 && input->selection_end != -1) {
        int start = input->selection_start;
        int end = input->selection_end;
        if (start > end) {
            int temp = start;
            start = end;
            end = temp;
        }
        
        for (int i = end; i <= len; i++) {
            input->text[i - (end - start)] = input->text[i];
        }
        input->cursor_pos = start;
        input->selection_start = -1;
        input->selection_end = -1;
        input->texture_dirty = true;
    } 
    // Иначе удаляем символ перед курсором
    else if (input->cursor_pos > 0) {
        for (int i = input->cursor_pos - 1; i < len; i++) {
            input->text[i] = input->text[i + 1];
        }
        input->cursor_pos--;
        input->texture_dirty = true;
    }
}

// Удаление символа (delete)
static void MIR_InputDelete(MIR_TextInput* input) {
    if (!input || !input->text) return;
    
    int len = strlen(input->text);
    if (input->cursor_pos < len) {
        for (int i = input->cursor_pos; i < len; i++) {
            input->text[i] = input->text[i + 1];
        }
        input->texture_dirty = true;
    }
}

// Обработка событий для поля ввода
static bool MIR_HandleTextInputEvent(MIR_TextInput* input, SDL_Event* event) {
    if (!input) return false;
    
    switch (event->type) {
        case SDL_EVENT_MOUSE_BUTTON_DOWN: {
            // Проверяем клик по полю ввода
            float mouse_x = event->button.x;
            float mouse_y = event->button.y;
            
            bool inside = (mouse_x >= input->rect.x && mouse_x <= input->rect.x + input->rect.w &&
                          mouse_y >= input->rect.y && mouse_y <= input->rect.y + input->rect.h);
            
            if (inside) {
                if (!input->active) {
                    input->active = true;
                    input->cursor_timer = 0;
                    input->cursor_visible = true;
                    SDL_StartTextInput(_mir->window);
                    
                    // Вызываем callback если есть
                    if (input->on_focus_gained) {
                        void (*func)(MIR_TextInput*) = input->on_focus_gained;
                        func(input);
                    }
                }
            } else {
                if (input->active) {
                    input->active = false;
                    input->selection_start = -1;
                    input->selection_end = -1;
                    SDL_StopTextInput(_mir->window);
                    
                    // Вызываем callback если есть
                    if (input->on_focus_lost) {
                        void (*func)(MIR_TextInput*) = input->on_focus_lost;
                        func(input);
                    }
                }
            }
            return inside;
        }
        
        case SDL_EVENT_KEY_DOWN: {
            if (!input->active) return false;
            
            SDL_Keymod mod = SDL_GetModState();
            bool ctrl = (mod & SDL_KMOD_CTRL) != 0;
            SDL_Keycode key = event->key.key;
            
            if (key == SDLK_BACKSPACE) {
                MIR_InputBackspace(input);
                return true;
            }
            
            if (key == SDLK_DELETE) {
                MIR_InputDelete(input);
                return true;
            }
            
            if (key == SDLK_LEFT) {
                if (input->cursor_pos > 0) {
                    input->cursor_pos--;
                }
                input->selection_start = -1;
                input->selection_end = -1;
                return true;
            }
            
            if (key == SDLK_RIGHT) {
                if (input->cursor_pos < (int)strlen(input->text)) {
                    input->cursor_pos++;
                }
                input->selection_start = -1;
                input->selection_end = -1;
                return true;
            }
            
            if (key == SDLK_HOME) {
                input->cursor_pos = 0;
                input->selection_start = -1;
                input->selection_end = -1;
                return true;
            }
            
            if (key == SDLK_END) {
                input->cursor_pos = strlen(input->text);
                input->selection_start = -1;
                input->selection_end = -1;
                return true;
            }
            
            if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
                if (input->on_enter_pressed) {
                    void (*func)(MIR_TextInput*, const char*) = input->on_enter_pressed;
                    func(input, input->text);
                }
                return true;
            }
            
            if (key == SDLK_A && ctrl) {
                input->selection_start = 0;
                input->selection_end = strlen(input->text);
                return true;
            }
            
            if (key == SDLK_C && ctrl) {
                if (input->selection_start != -1 && input->selection_end != -1) {
                    int start = input->selection_start;
                    int end = input->selection_end;
                    if (start > end) {
                        int temp = start;
                        start = end;
                        end = temp;
                    }
                    
                    int len = end - start;
                    char* selected = (char*)malloc(len + 1);
                    strncpy(selected, input->text + start, len);
                    selected[len] = '\0';
                    SDL_SetClipboardText(selected);
                    free(selected);
                }
                return true;
            }
            
            if (key == SDLK_V && ctrl) {
                char* clipboard = SDL_GetClipboardText();
                if (clipboard) {
                    for (int i = 0; clipboard[i] != '\0'; i++) {
                        MIR_InputInsertChar(input, clipboard[i]);
                    }
                    SDL_free(clipboard);
                }
                return true;
            }
            
            if (key == SDLK_X && ctrl) {
                if (input->selection_start != -1 && input->selection_end != -1) {
                    int start = input->selection_start;
                    int end = input->selection_end;
                    if (start > end) {
                        int temp = start;
                        start = end;
                        end = temp;
                    }
                    
                    int len = end - start;
                    char* selected = (char*)malloc(len + 1);
                    strncpy(selected, input->text + start, len);
                    selected[len] = '\0';
                    SDL_SetClipboardText(selected);
                    free(selected);
                    
                    // Удаление выделенного текста
                    int text_len = strlen(input->text);
                    for (int i = end; i <= text_len; i++) {
                        input->text[i - (end - start)] = input->text[i];
                    }
                    input->cursor_pos = start;
                    input->selection_start = -1;
                    input->selection_end = -1;
                    input->texture_dirty = true;
                }
                return true;
            }
            
            break;
        }
        
        case SDL_EVENT_TEXT_INPUT: {
            if (!input->active) return false;
            
            const char* text = event->text.text;
            for (int i = 0; text[i] != '\0'; i++) {
                MIR_InputInsertChar(input, text[i]);
            }
            
            // Вызываем callback изменения текста
            if (input->on_text_changed) {
                void (*func)(MIR_TextInput*, const char*) = input->on_text_changed;
                func(input, input->text);
            }
            return true;
        }
    }
    
    return false;
}

// Обновление поля ввода
static void MIR_UpdateTextInput(MIR_TextInput* input, float delta_time) {
    if (!input) return;
    
    if (input->active) {
        input->cursor_timer += delta_time;
        if (input->cursor_timer >= input->cursor_blink_time) {
            input->cursor_timer = 0;
            input->cursor_visible = !input->cursor_visible;
        }
    } else {
        input->cursor_visible = false;
    }
}

// Получение отображаемого текста
static const char* MIR_GetDisplayText(MIR_TextInput* input) {
    if (!input) return "";
    
    if (input->password_mode && strlen(input->text) > 0) {
        static char password_buf[256];
        int len = strlen(input->text);
        for (int i = 0; i < len && i < 255; i++) {
            password_buf[i] = input->password_char;
        }
        password_buf[len] = '\0';
        return password_buf;
    }
    
    return input->text;
}

// Отрисовка поля ввода
static void MIR_DrawTextInput(MIR_TextInput* input) {
    if (!_mir_initialized || !_mir || !input) return;
    
    // Рисуем фон
    SDL_SetRenderDrawColor(_mir->renderer, 
                          input->background_color.r,
                          input->background_color.g,
                          input->background_color.b,
                          input->background_color.a);
    
    SDL_FRect bg_rect = {input->rect.x, input->rect.y, input->rect.w, input->rect.h};
    SDL_RenderFillRect(_mir->renderer, &bg_rect);
    
    // Рисуем рамку
    if (input->border_width > 0) {
        SDL_SetRenderDrawColor(_mir->renderer,
                              input->border_color.r,
                              input->border_color.g,
                              input->border_color.b,
                              input->border_color.a);
        
        // Верхняя линия
        SDL_FRect border_top = {input->rect.x, input->rect.y, input->rect.w, input->border_width};
        SDL_RenderFillRect(_mir->renderer, &border_top);
        
        // Нижняя линия
        SDL_FRect border_bottom = {input->rect.x, input->rect.y + input->rect.h - input->border_width, 
                                   input->rect.w, input->border_width};
        SDL_RenderFillRect(_mir->renderer, &border_bottom);
        
        // Левая линия
        SDL_FRect border_left = {input->rect.x, input->rect.y, input->border_width, input->rect.h};
        SDL_RenderFillRect(_mir->renderer, &border_left);
        
        // Правая линия
        SDL_FRect border_right = {input->rect.x + input->rect.w - input->border_width, input->rect.y, 
                                  input->border_width, input->rect.h};
        SDL_RenderFillRect(_mir->renderer, &border_right);
    }
    
    // Подготовка текста для отображения
    const char* display_text = MIR_GetDisplayText(input);
    bool has_text = strlen(display_text) > 0;
    
    // Обновляем текстуры если нужно
    if (input->texture_dirty) {
        // Очищаем старые текстуры
        if (input->text_texture) {
            SDL_DestroyTexture(input->text_texture);
            input->text_texture = NULL;
        }
        if (input->placeholder_texture) {
            SDL_DestroyTexture(input->placeholder_texture);
            input->placeholder_texture = NULL;
        }
        if (input->text_surface) {
            SDL_DestroySurface(input->text_surface);
            input->text_surface = NULL;
        }
        if (input->placeholder_surface) {
            SDL_DestroySurface(input->placeholder_surface);
            input->placeholder_surface = NULL;
        }
        
        // Создаем поверхность для текста
        if (has_text) {
            size_t text_len = strlen(display_text);
            input->text_surface = TTF_RenderText_Blended(
                input->font, display_text, text_len, input->text_color);
            if (input->text_surface) {
                input->text_texture = SDL_CreateTextureFromSurface(_mir->renderer, input->text_surface);
            }
        }
        
        // Создаем поверхность для подсказки
        if (!has_text && strlen(input->placeholder) > 0) {
            size_t placeholder_len = strlen(input->placeholder);
            input->placeholder_surface = TTF_RenderText_Blended(
                input->font, input->placeholder, placeholder_len, input->placeholder_color);
            if (input->placeholder_surface) {
                input->placeholder_texture = SDL_CreateTextureFromSurface(_mir->renderer, input->placeholder_surface);
            }
        }
        
        input->texture_dirty = false;
    }
    
    // Выбираем текстуру для отрисовки
    SDL_Texture* texture = NULL;
    if (has_text) {
        texture = input->text_texture;
    } else {
        texture = input->placeholder_texture;
    }
    
    if (texture) {
        float tex_width, tex_height;
        SDL_GetTextureSize(texture, &tex_width, &tex_height);
        
        // Проверяем, нужно ли скроллить
        if (has_text && tex_width > input->text_rect.w) {
            // Вычисляем позицию курсора для скролла
            float cursor_x = 0;
            if (input->active && input->cursor_pos > 0) {
                char before_cursor[256];
                strncpy(before_cursor, display_text, input->cursor_pos);
                before_cursor[input->cursor_pos] = '\0';
                
                size_t before_len = strlen(before_cursor);
                SDL_Surface* measure = TTF_RenderText_Blended(
                    input->font, before_cursor, before_len, input->text_color);
                if (measure) {
                    cursor_x = measure->w;
                    SDL_DestroySurface(measure);
                }
            }
            
            // Корректируем скролл
            if (cursor_x - input->scroll_offset > input->text_rect.w) {
                input->scroll_offset = cursor_x - input->text_rect.w + 10;
            } else if (cursor_x - input->scroll_offset < 0) {
                input->scroll_offset = cursor_x - 10;
                if (input->scroll_offset < 0) input->scroll_offset = 0;
            }
            
            float max_scroll = tex_width - input->text_rect.w;
            if (max_scroll < 0) max_scroll = 0;
            if (input->scroll_offset > max_scroll) input->scroll_offset = max_scroll;
        } else {
            input->scroll_offset = 0;
        }
        
        // Область отрисовки
        SDL_FRect src_rect = {input->scroll_offset, 0, 
                             (input->text_rect.w < tex_width ? input->text_rect.w : tex_width), 
                             tex_height};
        SDL_FRect dest_rect = {input->text_rect.x, input->text_rect.y, src_rect.w, src_rect.h};
        
        SDL_RenderTexture(_mir->renderer, texture, &src_rect, &dest_rect);
    }
    
    // Рисуем курсор
    if (input->active && input->cursor_visible) {
        // Вычисляем позицию курсора
        float cursor_x = input->text_rect.x - input->scroll_offset;
        if (input->cursor_pos > 0) {
            const char* display_text = MIR_GetDisplayText(input);
            char before_cursor[256];
            strncpy(before_cursor, display_text, input->cursor_pos);
            before_cursor[input->cursor_pos] = '\0';
            
            size_t before_len = strlen(before_cursor);
            SDL_Surface* measure = TTF_RenderText_Blended(
                input->font, before_cursor, before_len, input->text_color);
            if (measure) {
                cursor_x += measure->w;
                SDL_DestroySurface(measure);
            }
        }
        
        // Ограничиваем курсор областью ввода
        if (cursor_x >= input->text_rect.x && cursor_x <= input->text_rect.x + input->text_rect.w) {
            SDL_SetRenderDrawColor(_mir->renderer,
                                  input->cursor_color.r,
                                  input->cursor_color.g,
                                  input->cursor_color.b,
                                  input->cursor_color.a);
            
            SDL_FRect cursor_rect = {cursor_x, input->text_rect.y, 
                                    input->cursor_width, input->text_rect.h};
            SDL_RenderFillRect(_mir->renderer, &cursor_rect);
        }
    }
    
    _mir->draw_calls++;
}

// ==================== ДОПОЛНИТЕЛЬНЫЕ ФУНКЦИИ ====================

// Создание простой текстовой метки (Label)
static MIR_Entity* MIR_CreateLabel(const char* text, TTF_Font* font, MIR_Color color, MIR_Vec2 position) {
    MIR_Entity* entity = MIR_CreateEntity("label");
    if (!entity) return NULL;
    
    MIR_TextInit(entity, text, font, color);
    entity->transform.position = position;
    
    return entity;
}

// Создание кнопки с текстом
static MIR_Entity* MIR_CreateTextButton(const char* text, TTF_Font* font, MIR_Rect rect, 
                                        MIR_Color text_color, MIR_Color bg_color,
                                        void (*on_click)(MIR_Entity*)) {
    MIR_Entity* entity = MIR_CreateEntity("button");
    if (!entity) return NULL;
    
    entity->transform.position.x = rect.x + rect.w / 2;
    entity->transform.position.y = rect.y + rect.h / 2;
    entity->transform.scale.x = rect.w;
    entity->transform.scale.y = rect.h;
    
    entity->sprite.color = bg_color;
    
    MIR_TextInit(entity, text, font, text_color);
    entity->on_click = on_click;
    
    // Добавляем коллайдер для кнопки
    entity->collider.enabled = true;
    entity->collider.bounds = rect;
    
    return entity;
}


#endif // MIRULIT_TEXTINPUT_H