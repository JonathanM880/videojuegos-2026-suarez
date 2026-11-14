#include <SDL.h>
#include <iostream>
#include <cmath>
#include <algorithm>

const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;
const float BASE_SIZE = 50.0f;
const int SPRITE_FRAME_SIZE = 256;
const float NORMAL_SPEED = 250.0f;
const float ROTATION_SPEED = 180.0f;
const float SCALE_SPEED = 1.5f;

int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);

    SDL_Window* window = SDL_CreateWindow("Tarea 4 - Transformaciones 2D",
                                          SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                          WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_SHOWN);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    // Cargar sprite y quitar fondo blanco
    SDL_Surface* surface = SDL_LoadBMP("sprite_sheet_movimiento.bmp");
    if (!surface) {
        std::cout << "Error al cargar BMP: " << SDL_GetError() << std::endl;
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SDL_SetColorKey(surface, SDL_TRUE, SDL_MapRGB(surface->format, 255, 255, 255));
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_FreeSurface(surface);

    float pos_x = 400.0f;
    float pos_y = 300.0f;
    double angle = 0.0;
    bool is_rotating = false;
    float scale = 1.0f;

    int current_frame = 0;
    int animation_row = 0;
    float frame_timer = 0.0f;

    Uint32 last_time = SDL_GetTicks();
    bool running = true;
    SDL_Event event;

    while (running) {
        Uint32 current_time = SDL_GetTicks();
        float delta_time = (current_time - last_time) / 1000.0f;
        last_time = current_time;

        // Eventos para cerrar ventana y teclas J / K
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
            if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.scancode == SDL_SCANCODE_J) {
                    is_rotating = true;
                }
                if (event.key.keysym.scancode == SDL_SCANCODE_K) {
                    is_rotating = false;
                    angle = 0.0;
                }
            }
        }

        // Lectura continua de WASD
        const Uint8* state = SDL_GetKeyboardState(NULL);
        float dir_x = 0.0f;
        float dir_y = 0.0f;

        if (state[SDL_SCANCODE_W]) { dir_y -= 1.0f; animation_row = 3; }
        if (state[SDL_SCANCODE_S]) { dir_y += 1.0f; animation_row = 2; }
        if (state[SDL_SCANCODE_A]) { dir_x -= 1.0f; animation_row = 1; }
        if (state[SDL_SCANCODE_D]) { dir_x += 1.0f; animation_row = 0; }

        // Escalado con L e I (limites 0.3x a 3.0x)
        if (state[SDL_SCANCODE_L]) {
            scale += SCALE_SPEED * delta_time;
        }
        if (state[SDL_SCANCODE_I]) {
            scale -= SCALE_SPEED * delta_time;
        }
        scale = std::clamp(scale, 0.3f, 3.0f);

        // Rotacion continua
        if (is_rotating) {
            angle += ROTATION_SPEED * delta_time;
            if (angle >= 360.0) {
                angle -= 360.0;
            }
        }

        // Normalizacion y movimiento
        float magnitud = std::sqrt(dir_x * dir_x + dir_y * dir_y);
        if (magnitud > 0.0f) {
            float norm_x = dir_x / magnitud;
            float norm_y = dir_y / magnitud;

            pos_x += norm_x * NORMAL_SPEED * delta_time;
            pos_y += norm_y * NORMAL_SPEED * delta_time;

            frame_timer += delta_time;
            if (frame_timer >= 0.1f) {
                current_frame = (current_frame + 1) % 4;
                frame_timer = 0.0f;
            }
        } else {
            current_frame = 0;
        }

        // Clamping ajustado al tamano escalado
        float current_width = BASE_SIZE * scale;
        float current_height = BASE_SIZE * scale;

        pos_x = std::clamp(pos_x, 0.0f, (float)WINDOW_WIDTH - current_width);
        pos_y = std::clamp(pos_y, 0.0f, (float)WINDOW_HEIGHT - current_height);

        // Dibujar en pantalla
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        SDL_Rect srcRect = {current_frame * SPRITE_FRAME_SIZE, animation_row * SPRITE_FRAME_SIZE, SPRITE_FRAME_SIZE, SPRITE_FRAME_SIZE};
        SDL_Rect destRect = {(int)pos_x, (int)pos_y, (int)current_width, (int)current_height};

        SDL_RenderCopyEx(renderer, texture, &srcRect, &destRect, angle, NULL, SDL_FLIP_NONE);
        SDL_RenderPresent(renderer);
    }

    // Liberar memoria
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}