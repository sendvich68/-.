#include "raylib.h"
#include "raymath.h"
#include <cmath>
#include <cstdio>

// ---------- Конфигурация машин ----------
struct CarSpec {
    const char* name;
    Color       bodyColor;
    float       maxSpeed;
    float       accel;
    float       turn;
};

static const CarSpec SPECS[3] = {
    {"Красная Молния", (Color){220, 40, 40, 255},  22.0f, 14.0f, 1.6f},
    {"Синий Танк",     (Color){40,  80, 220,255},  12.0f,  7.0f, 2.6f},
    {"Зелёный Жук",    (Color){40, 180,  60,255},  16.0f, 10.0f, 2.0f},
};

// ---------- Препятствия ----------
struct Box {
    Vector3 center;
    Vector3 size;
    Color   color;
};

static Box obstacles[] = {
    {{ 15, 1.0f, 15}, {4, 2, 4}, {150,100,50,255}},
    {{-20, 1.5f,-10}, {5, 3, 5}, {150,100,50,255}},
    {{ 30, 2.0f,-20}, {6, 4, 6}, {150,100,50,255}},
    {{-35, 1.0f, 25}, {3, 2, 8}, {150,100,50,255}},
    {{  0, 1.0f, 40}, {10,2, 3}, {150,100,50,255}},
};
static const int OBSTACLE_COUNT = sizeof(obstacles) / sizeof(obstacles[0]);

const float MAP_HALF = 60.0f;

// ---------- Машина ----------
struct Car {
    Vector3 pos   = {0, 0, 0};
    float   yaw   = 0;
    float   speed = 0;
    int     type  = 2;
};

enum GameState { STATE_MENU, STATE_PLAY };
static GameState gameState = STATE_MENU;
static Car       car;

// ---------- Проверка столкновений ----------
bool CollidesObstacles(Vector3 pos) {
    const float carR = 1.6f;
    for (int i = 0; i < OBSTACLE_COUNT; i++) {
        const Box& b = obstacles[i];
        if (fabsf(pos.x - b.center.x) < b.size.x * 0.5f + carR &&
            fabsf(pos.z - b.center.z) < b.size.z * 0.5f + carR) {
            return true;
        }
    }
    return false;
}

// ---------- Отрисовка машины ----------
void DrawCarModel(Vector3 pos, float yaw, Color color, float scale = 1.0f) {
    rlPushMatrix();
    rlTranslatef(pos.x, pos.y, pos.z);
    rlRotatef(yaw * RAD2DEG, 0, 1, 0);
    rlScalef(scale, scale, scale);

    // корпус
    DrawCube((Vector3){0, 0.5f, 0}, 1.8f, 0.7f, 3.4f, color);
    // кабина
    DrawCube((Vector3){0, 1.0f, 0.2f}, 1.4f, 0.5f, 1.6f, Fade(color, 0.85f));
    // стёкла
    Color glass = {150, 200, 255, 220};
    DrawCube((Vector3){0, 1.1f, 0.95f}, 1.2f, 0.35f, 0.1f, glass);
    DrawCube((Vector3){0, 1.1f,-0.55f}, 1.2f, 0.35f, 0.1f, glass);
    // колёса
    Color wheel = {30, 30, 30, 255};
    DrawCube((Vector3){-1.0f, 0.4f, 1.1f}, 0.35f, 0.7f, 0.7f, wheel);
    DrawCube((Vector3){ 1.0f, 0.4f, 1.1f}, 0.35f, 0.7f, 0.7f, wheel);
    DrawCube((Vector3){-1.0f, 0.4f,-1.1f}, 0.35f, 0.7f, 0.7f, wheel);
    DrawCube((Vector3){ 1.0f, 0.4f,-1.1f}, 0.35f, 0.7f, 0.7f, wheel);
    // фары
    DrawCube((Vector3){-0.6f, 0.6f, 1.75f}, 0.3f, 0.2f, 0.1f, YELLOW);
    DrawCube((Vector3){ 0.6f, 0.6f, 1.75f}, 0.3f, 0.2f, 0.1f, YELLOW);

    rlPopMatrix();
}

// ---------- Отрисовка мира ----------
void DrawWorld() {
    DrawPlane((Vector3){0, 0, 0}, (Vector2){MAP_HALF * 2, MAP_HALF * 2},
              (Color){60, 120, 60, 255});

    // сетка
    for (int i = -60; i <= 60; i += 10) {
        DrawLine3D((Vector3){(float)i, 0.01f, -60}, (Vector3){(float)i, 0.01f, 60},
                   (Color){40, 80, 40, 255});
        DrawLine3D((Vector3){-60, 0.01f, (float)i}, (Vector3){60, 0.01f, (float)i},
                   (Color){40, 80, 40, 255});
    }

    // препятствия
    for (int i = 0; i < OBSTACLE_COUNT; i++) {
        const Box& b = obstacles[i];
        DrawCube(b.center, b.size.x, b.size.y, b.size.z, b.color);
        DrawCubeWires(b.center, b.size.x, b.size.y, b.size.z, DARKBROWN);
    }

    // границы
    Color wall = {100, 100, 100, 255};
    DrawCube((Vector3){0, 2, -MAP_HALF}, MAP_HALF * 2, 4, 2, wall);
    DrawCube((Vector3){0, 2,  MAP_HALF}, MAP_HALF * 2, 4, 2, wall);
    DrawCube((Vector3){-MAP_HALF, 2, 0}, 2, 4, MAP_HALF * 2, wall);
    DrawCube((Vector3){ MAP_HALF, 2, 0}, 2, 4, MAP_HALF * 2, wall);
}

// ---------- Кнопки управления ----------
Rectangle GetButtonRect(int index, int sw, int sh) {
    float sz     = 100.0f;
    float margin = 25.0f;
    float y      = sh - sz - margin;
    switch (index) {
        case 0: return {margin, y, sz, sz};                                     // влево
        case 1: return {margin + sz + 15, y, sz, sz};                           // вправо
        case 2: return {sw - sz - margin, y, sz, sz};                           // газ
        case 3: return {sw - sz * 2 - margin - 15, y, sz, sz};                  // тормоз
    }
    return {0, 0, 0, 0};
}

void ReadInput(int sw, int sh, bool& gas, bool& brake, int& steer) {
    gas   = false;
    brake = false;
    steer = 0;

    int tc = GetTouchPointCount();
    for (int i = 0; i < tc; i++) {
        Vector2 p = GetTouchPosition(i);
        if (CheckCollisionPointRec(p, GetButtonRect(0, sw, sh))) steer = -1;
        if (CheckCollisionPointRec(p, GetButtonRect(1, sw, sh))) steer =  1;
        if (CheckCollisionPointRec(p, GetButtonRect(2, sw, sh))) gas    = true;
        if (CheckCollisionPointRec(p, GetButtonRect(3, sw, sh))) brake  = true;
    }

    // управление клавиатурой (для тестов на ПК)
    if (IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A)) steer = -1;
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) steer =  1;
    if (IsKeyDown(KEY_UP)    || IsKeyDown(KEY_W)) gas    = true;
    if (IsKeyDown(KEY_DOWN)  || IsKeyDown(KEY_S)) brake  = true;
}

// ---------- main ----------
int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "Драйв 3D");
    SetTargetFPS(60);

    Camera3D camera = {0};
    camera.up         = (Vector3){0, 1, 0};
    camera.fovy       = 60.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        int   sw = GetScreenWidth();
        int   sh = GetScreenHeight();

        // ================= МЕНЮ =================
        if (gameState == STATE_MENU) {
            for (int i = 0; i < 3; i++) {
                float bw = 300, bh = 80;
                float bx = sw / 2.0f - bw / 2;
                float by = sh / 2.0f - 100 + i * 100;
                Rectangle r = {bx, by, bw, bh};

                bool clicked = false;
                for (int t = 0; t < GetTouchPointCount(); t++)
                    if (CheckCollisionPointRec(GetTouchPosition(t), r)) clicked = true;
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                    CheckCollisionPointRec(GetMousePosition(), r)) clicked = true;

                if (clicked) {
                    car.type  = i;
                    car.pos   = (Vector3){0, 0, 0};
                    car.yaw   = 0;
                    car.speed = 0;
                    gameState = STATE_PLAY;
                }
            }

            BeginDrawing();
            ClearBackground((Color){25, 30, 45, 255});

            const char* title = "ДРАЙВ 3D";
            int tw = MeasureText(title, 60);
            DrawText(title, sw / 2 - tw / 2, 70, 60, RAYWHITE);

            const char* sub = "Выбери машину";
            tw = MeasureText(sub, 28);
            DrawText(sub, sw / 2 - tw / 2, 160, 28, LIGHTGRAY);

            for (int i = 0; i < 3; i++) {
                float bw = 300, bh = 80;
                float bx = sw / 2.0f - bw / 2;
                float by = sh / 2.0f - 100 + i * 100;

                DrawRectangleRounded({bx, by, bw, bh}, 0.3f, 8,
                                     Fade(SPECS[i].bodyColor, 0.85f));
                DrawRectangleLinesEx({bx, by, bw, bh}, 3, WHITE);

                const char* name = SPECS[i].name;
                int nw = MeasureText(name, 28);
                DrawText(name, bx + bw / 2 - nw / 2, by + bh / 2 - 14, 28, WHITE);
            }

            EndDrawing();
            continue;
        }

        // ================= ИГРА =================
        bool gas = false, brake = false;
        int  steer = 0;
        ReadInput(sw, sh, gas, brake, steer);

        const CarSpec& spec = SPECS[car.type];

        // ускорение / торможение / трение
        if (gas)        car.speed += spec.accel * dt;
        else if (brake) car.speed -= spec.accel * dt;
        else {
            float f = 8.0f * dt;
            if (car.speed >  f) car.speed -= f;
            else if (car.speed < -f) car.speed += f;
            else car.speed = 0;
        }
        car.speed = Clamp(car.speed, -spec.maxSpeed * 0.4f, spec.maxSpeed);

        // поворот (зависит от направления движения)
        if (fabsf(car.speed) > 0.2f) {
            car.yaw += steer * spec.turn * dt * (car.speed / spec.maxSpeed);
        }

        // движение
        Vector3 forward = { sinf(car.yaw), 0, cosf(car.yaw) };
        Vector3 newPos  = {
            car.pos.x + forward.x * car.speed * dt,
            0,
            car.pos.z + forward.z * car.speed * dt
        };

        // границы карты
        newPos.x = Clamp(newPos.x, -MAP_HALF + 3, MAP_HALF - 3);
        newPos.z = Clamp(newPos.z, -MAP_HALF + 3, MAP_HALF - 3);

        // столкновения
        if (CollidesObstacles(newPos)) car.speed *= 0.2f;
        else                           car.pos = newPos;

        // камера от 3-го лица
        camera.position = (Vector3){
            car.pos.x - forward.x * 10,
            car.pos.y + 7,
            car.pos.z - forward.z * 10
        };
        camera.target = (Vector3){
            car.pos.x + forward.x * 3,
            car.pos.y + 1,
            car.pos.z + forward.z * 3
        };

        // ---------- отрисовка ----------
        BeginDrawing();
        ClearBackground((Color){135, 206, 235, 255});

        BeginMode3D(camera);
        DrawWorld();
        DrawCarModel(car.pos, car.yaw, spec.bodyColor);
        EndMode3D();

        // HUD
        char speedText[64];
        snprintf(speedText, sizeof(speedText), "%.0f км/ч", car.speed * 5.0f);
        DrawText(speedText, sw - 200, 30, 32, RAYWHITE);
        DrawText(spec.name, 20, 30, 24, RAYWHITE);

        // кнопки управления
        const char* labels[4] = {"<", ">", "ГАЗ", "ТОРМ"};
        for (int i = 0; i < 4; i++) {
            Rectangle r = GetButtonRect(i, sw, sh);
            DrawRectangleRounded(r, 0.35f, 8, Fade(BLACK, 0.45f));
            DrawRectangleLinesEx(r, 3, WHITE);
            int lw = MeasureText(labels[i], 30);
            DrawText(labels[i], r.x + r.width / 2 - lw / 2,
                     r.y + r.height / 2 - 15, 30, WHITE);
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
