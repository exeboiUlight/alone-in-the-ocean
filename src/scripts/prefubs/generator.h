#include <mirulit.h>

void CreateExplosion(MIR_Vec2 position, MIR_Color colors[]) {
    for (int i = 0; i < 50; i++) {
        float angle = MIR_Math_RandomRange(0, 2 * 3.14159);
        float speed = MIR_Math_RandomRange(100, 300);
        
        MIR_Vec2 vel = {
            cosf(angle) * speed,
            sinf(angle) * speed
        };
        
        MIR_Color color = colors[rand() % 3];
        
        MIR_EmitParticle(
            position, 
            vel, 
            color,
            MIR_Math_RandomRange(2, 5),
            MIR_Math_RandomRange(0.5, 1.5)
        );
    }
}

typedef struct Generator {
    MIR_Entity* entity;
    int score;
    void (*update_func)(struct Generator*, float dt);
} Generator;

void GeneratorEntityUpdate(MIR_Entity* entity, float dt);
void GeneratorStart(Generator* gen, MIR_Entity* player);
void GeneratorUpdate(Generator* gen, float dt);

void GeneratorStart(Generator* gen, MIR_Entity* player) {
    if (!gen || !player) return;
    
    gen->score = 100;
    gen->update_func = GeneratorUpdate;
    
    gen->entity = MIR_CreateEntity("generator");
    if (!gen->entity) {
        printf("[ERROR] Failed to create generator entity\n");
        return;
    }

    gen->entity->transform.position = (MIR_Vec2){
        player->transform.position.x + 40, 
        player->transform.position.y
    };
    gen->entity->transform.scale = (MIR_Vec2){40, 40};

    gen->entity->sprite.texture = MIR_LoadTexture("./engine/textures/gen/full.bmp");
    if (!gen->entity->sprite.texture) {
        printf("[WARNING] Failed to load generator texture, using fallback color\n");
        gen->entity->sprite.color = (MIR_Color){89, 150, 43, 255};  // Зеленый цвет
    }
    
    gen->entity->visible = true;
    gen->entity->active = true;
    
    gen->entity->user_data = gen;
    
    gen->entity->update = GeneratorEntityUpdate;
    
    printf("[INFO] Generator created at (%.2f, %.2f)\n", 
           gen->entity->transform.position.x, 
           gen->entity->transform.position.y);
}

void GeneratorUpdate(Generator* gen, float dt) {
    if (!gen || !gen->entity) return;
    
    static float timer = 0;
    timer += dt;
    
    if (timer >= 0.1f) {
        timer = 0;
        
        MIR_Color colors[] = {
            {89, 150, 43, 255},
            {150, 89, 43, 255},
            {43, 150, 89, 255}
        };
        
        CreateExplosion(gen->entity->transform.position, colors);
        
        printf("[INFO] Generator explosion at (%.2f, %.2f)\n", 
               gen->entity->transform.position.x, 
               gen->entity->transform.position.y);
    }
}

void GeneratorEntityUpdate(MIR_Entity* entity, float dt) {
    if (!entity || !entity->user_data) return;
    
    Generator* gen = (Generator*)entity->user_data;
    if (gen && gen->update_func) {
        gen->update_func(gen, dt);
    }
}
