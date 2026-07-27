#include <cstdio>
#include <vector>
#include <cstring>

#include <SDL2/SDL.h>
#include <GL/glew.h>

#include <ft2build.h>
#include FT_FREETYPE_H
#include <libusb.h>

#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_opengl3.h"

int main(int argc, char** argv) {
    // Keep FreeType and libusb linked/initialized for future use, unused otherwise
    FT_Library ft;
    if (FT_Init_FreeType(&ft) == 0) {
        printf("[FreeType] linked OK\n");
        FT_Done_FreeType(ft);
    }

    libusb_context* usb_ctx = nullptr;
    if (libusb_init(&usb_ctx) == 0) {
        printf("[libusb] linked OK\n");
        libusb_exit(usb_ctx);
    }

    SDL_Init(SDL_INIT_VIDEO);

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);

    int W = 640, H = 480;
    SDL_Window* window = SDL_CreateWindow("Simple Draw",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, W, H,
        SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);

    SDL_GLContext gl_ctx = SDL_GL_CreateContext(window);

    glewExperimental = GL_TRUE;
    glewInit();

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplSDL2_InitForOpenGL(window, gl_ctx);
    ImGui_ImplOpenGL3_Init("#version 330");

    glViewport(0, 0, W, H);
    glClearColor(0.15f, 0.15f, 0.18f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glBegin(GL_TRIANGLES);
        glColor3f(1.0f, 0.2f, 0.2f); glVertex2f( 0.0f,  0.6f);
        glColor3f(0.2f, 1.0f, 0.2f); glVertex2f(-0.6f, -0.6f);
        glColor3f(0.2f, 0.2f, 1.0f); glVertex2f( 0.6f, -0.6f);
    glEnd();

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();

    ImGui::Begin("FreeLED Test Panel");
    ImGui::Text("Hello from ImGui + GLEW!");
    ImGui::Button("Click me");
    static float value = 0.5f;
    ImGui::SliderFloat("Value", &value, 0.0f, 1.0f);
    static bool checked = true;
    ImGui::Checkbox("Enabled", &checked);
    ImGui::End();

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    SDL_GL_SwapWindow(window);

    std::vector<unsigned char> pixels(W * H * 4);
    glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());

    std::vector<unsigned char> flipped(W * H * 4);
    for (int y = 0; y < H; y++)
        memcpy(&flipped[y * W * 4], &pixels[(H - 1 - y) * W * 4], W * 4);

    FILE* f = fopen("screenshot.ppm", "wb");
    fprintf(f, "P6\n%d %d\n255\n", W, H);
    for (int i = 0; i < W * H; i++)
        fwrite(&flipped[i * 4], 1, 3, f);
    fclose(f);

    printf("Saved screenshot.ppm (%dx%d)\n", W, H);

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DeleteContext(gl_ctx);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
