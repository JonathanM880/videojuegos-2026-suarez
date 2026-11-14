#include <SDL.h>
#include <iostream>
#include <cmath>
#include <algorithm>

const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;
const int DRAW_SIZE = 50;
const int SPRITE_FRAME_SIZE = 256;
const float NORMAL_SPEED = 250.0f;

int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);

    SDL_Window* window = SDL_CreateWindow("Tarea 3 - Entrada Jugador", 
                                          SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 
                                          WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_SHOWN);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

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

        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
        }

        const Uint8* state = SDL_GetKeyboardState(NULL);
        float dir_x = 0.0f, dir_y = 0.0f;

        if (state[SDL_SCANCODE_W]) { dir_y -= 1.0f; animation_row = 3; }
        if (state[SDL_SCANCODE_S]) { dir_y += 1.0f; animation_row = 2; }
        if (state[SDL_SCANCODE_A]) { dir_x -= 1.0f; animation_row = 1; }
        if (state[SDL_SCANCODE_D]) { dir_x += 1.0f; animation_row = 0; }

        float magnitud = std::sqrt(dir_x * dir_x + dir_y * dir_y);
        float norm_x = 0.0f, norm_y = 0.0f;
        bool is_moving = (magnitud > 0.0f);

        if (is_moving) {
            bool is_ctrl_pressed = state[SDL_SCANCODE_LCTRL] || state[SDL_SCANCODE_RCTRL];

            if (is_ctrl_pressed) {
                norm_x = dir_x;
                norm_y = dir_y;
            } else {
                norm_x = dir_x / magnitud;
                norm_y = dir_y / magnitud;
            }

            pos_x += norm_x * NORMAL_SPEED * delta_time;
            pos_y += norm_y * NORMAL_SPEED * delta_time;
            
            float dot_product = (norm_x * 0.0f) + (norm_y * -1.0f);
            
            std::cout << "Magnitud: " << (is_ctrl_pressed ? magnitud : 1.0f) 
                      << " | Vector: (" << norm_x << ", " << norm_y << ")"
                      << " | Producto Punto: " << dot_product << std::endl;

            frame_timer += delta_time;
            if (frame_timer >= 0.1f) {
                current_frame = (current_frame + 1) % 4;
                frame_timer = 0.0f;
            }
        } else {
            current_frame = 0;
        }

        pos_x = std::clamp(pos_x, 0.0f, (float)(WINDOW_WIDTH - DRAW_SIZE));
        pos_y = std::clamp(pos_y, 0.0f, (float)(WINDOW_HEIGHT - DRAW_SIZE));

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        SDL_Rect srcRect = {current_frame * SPRITE_FRAME_SIZE, animation_row * SPRITE_FRAME_SIZE, SPRITE_FRAME_SIZE, SPRITE_FRAME_SIZE};
        SDL_Rect destRect = {(int)pos_x, (int)pos_y, DRAW_SIZE, DRAW_SIZE};
        
        SDL_RenderCopy(renderer, texture, &srcRect, &destRect);
        SDL_RenderPresent(renderer);
    }

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}