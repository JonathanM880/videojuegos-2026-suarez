#include <SDL2/SDL.h>
#include <iostream>

const float MS_PER_UPDATE = 16.666f;

int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("Laboratorio 2 - DeltaTime vs FixedStep", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 600, 0);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    SDL_Surface* surface = SDL_LoadBMP("sprite.bmp");
    if (!surface) surface = SDL_LoadBMP("labs/s02_tiempo_fijo/sprite.bmp");
    if (!surface) surface = SDL_LoadBMP("../../labs/s02_tiempo_fijo/sprite.bmp");

    if (!surface) {
        std::cout << "Error critico al cargar la imagen: " << SDL_GetError() << std::endl;
        return 1;
    }
    
    SDL_SetColorKey(surface, SDL_TRUE, SDL_MapRGB(surface->format, 255, 255, 255));
    SDL_Texture* spriteTexture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_FreeSurface(surface);

    float posX_fijo = 50.0f;     
    float posX_variable = 50.0f;
    
    int direccion_fija = 1;
    int direccion_variable = 1;
    float velocidadPixelesPorSegundo = 300.0f;
    float vel_fija_por_update = velocidadPixelesPorSegundo * (MS_PER_UPDATE / 1000.0f);

    const int FRAME_WIDTH = 256;
    const int FRAME_HEIGHT = 256;

    int frame_fijo = 0;
    int frame_variable = 0;
    float timer_anim_fijo = 0.0f;
    float timer_anim_variable = 0.0f;
    const float TIEMPO_POR_FRAME = 100.0f;

    Uint64 previousTime = SDL_GetPerformanceCounter();
    float lag = 0.0f;
    int retardoFPS = 0;
    bool mostrarSprites = false;
    bool isRunning = true;
    SDL_Event event;

    while (isRunning) {
        Uint64 currentTime = SDL_GetPerformanceCounter();
        float deltaTime = (currentTime - previousTime) * 1000.0f / SDL_GetPerformanceFrequency();
        previousTime = currentTime;
        lag += deltaTime;

        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) isRunning = false;
            
            if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_1) retardoFPS = 0;  
                if (event.key.keysym.sym == SDLK_2) retardoFPS = 33;
                if (event.key.keysym.sym == SDLK_3) retardoFPS = 66;
                
                if (event.key.keysym.sym == SDLK_t) mostrarSprites = true;  
                if (event.key.keysym.sym == SDLK_r) mostrarSprites = false;
            }
        }

        const Uint8* teclas = SDL_GetKeyboardState(NULL);

        while (lag >= MS_PER_UPDATE) {
            if (teclas[SDL_SCANCODE_F]) {
                posX_fijo += (vel_fija_por_update * direccion_fija);
                
                timer_anim_fijo += MS_PER_UPDATE;
                if (timer_anim_fijo >= TIEMPO_POR_FRAME) {
                    frame_fijo = (frame_fijo + 1) % 4;
                    timer_anim_fijo = 0.0f;
                }

                if (posX_fijo > 736.0f) { 
                    posX_fijo = 736.0f; 
                    direccion_fija = -1; 
                } 
                else if (posX_fijo < 0.0f) { 
                    posX_fijo = 0.0f; 
                    direccion_fija = 1;  
                }
            } else {
                frame_fijo = 0;
            }
            lag -= MS_PER_UPDATE;
        }

        if (teclas[SDL_SCANCODE_V]) {
            posX_variable += (velocidadPixelesPorSegundo * (deltaTime / 1000.0f) * direccion_variable);
            
            timer_anim_variable += deltaTime;
            if (timer_anim_variable >= TIEMPO_POR_FRAME) {
                frame_variable = (frame_variable + 1) % 4;
                timer_anim_variable = 0.0f;
            }

            if (posX_variable > 736.0f) { 
                posX_variable = 736.0f; 
                direccion_variable = -1; 
            } 
            else if (posX_variable < 0.0f) { 
                posX_variable = 0.0f; 
                direccion_variable = 1;  
            }
        } else {
            frame_variable = 0;
        }

        SDL_SetRenderDrawColor(renderer, 30, 30, 30, 255);
        SDL_RenderClear(renderer);

        SDL_Rect destFijo = { (int)posX_fijo, 200, 64, 64 };
        SDL_Rect destVariable = { (int)posX_variable, 350, 64, 64 };

        if (mostrarSprites) {
            int index_fijo = frame_fijo + (direccion_fija == -1 ? 4 : 0);
            int index_variable = frame_variable + (direccion_variable == -1 ? 4 : 0);

            SDL_Rect srcRectFijo = { index_fijo * FRAME_WIDTH, 0, FRAME_WIDTH, FRAME_HEIGHT };
            SDL_Rect srcRectVariable = { index_variable * FRAME_WIDTH, 0, FRAME_WIDTH, FRAME_HEIGHT };
           
            SDL_RenderCopy(renderer, spriteTexture, &srcRectFijo, &destFijo);
            SDL_RenderCopy(renderer, spriteTexture, &srcRectVariable, &destVariable);
        } else {
            SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
            SDL_RenderFillRect(renderer, &destFijo);

            SDL_SetRenderDrawColor(renderer, 0, 0, 255, 255);
            SDL_RenderFillRect(renderer, &destVariable);
        }

        SDL_RenderPresent(renderer);

        if (retardoFPS > 0) {
            SDL_Delay(retardoFPS);
        }
    }

    if (spriteTexture) SDL_DestroyTexture(spriteTexture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}