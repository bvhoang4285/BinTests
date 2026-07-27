#include <cstdio>
#include <cstdlib>

// FreeType
#include <ft2build.h>
#include FT_FREETYPE_H

// SDL2
#include <SDL2/SDL.h>

// GLEW (must come before any GL header)
#include <GL/glew.h>

// libusb
#include <libusb.h>

// Dear ImGui
#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_opengl3.h"

static bool test_freetype() {
    FT_Library ft;
    if (FT_Init_FreeType(&ft)) {
        printf("[FreeType] FAILED to init\n");
        return false;
    }
    FT_Int major, minor, patch;
    FT_Library_Version(ft, &major, &minor, &patch);
    printf("[FreeType] OK - version %d.%d.%d\n", major, minor, patch);
    FT_Done_FreeType(ft);
    return true;
}

static bool test_libusb() {
    libusb_context* ctx = nullptr;
    int rc = libusb_init(&ctx);
    if (rc != 0) {
        printf("[libusb] FAILED to init: %s\n", libusb_error_name(rc));
        return false;
    }
    libusb_device** list;
    ssize_t count = libusb_get_device_list(ctx, &list);
    printf("[libusb] OK - found %zd USB devices\n", count);
    libusb_free_device_list(list, 1);
    libusb_exit(ctx);
    return true;
}

int main(int argc, char** argv) {
    printf("=== FreeLED macOS ARM64 dependency test ===\n\n");

    bool ok = true;

    ok &= test_freetype();
    ok &= test_libusb();

    // SDL2 + GL + GLEW + ImGui chain
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("[SDL2] FAILED to init: %s\n", SDL_GetError());
        return 1;
    }
    printf("[SDL2] OK - initialized (compiled version %d.%d.%d)\n",
           SDL_COMPILEDVERSION / 1000000, (SDL_COMPILEDVERSION / 100) % 100, SDL_COMPILEDVERSION % 100);

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    SDL_Window* window = SDL_CreateWindow(
        "FreeLED Test",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        640, 480,
        SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN
    );
    if (!window) {
        printf("[SDL2] FAILED to create window: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    printf("[SDL2] OK - window created (hidden)\n");

    SDL_GLContext gl_ctx = SDL_GL_CreateContext(window);
    if (!gl_ctx) {
        printf("[SDL2] FAILED to create GL context: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    printf("[SDL2] OK - GL context created\n");

    glewExperimental = GL_TRUE;
    GLenum glew_status = glewInit();
    if (glew_status != GLEW_OK) {
        printf("[GLEW] FAILED to init: %s\n", glewGetErrorString(glew_status));
    } else {
        printf("[GLEW] OK - version %s\n", glewGetString(GLEW_VERSION));
        printf("       GL_VENDOR:   %s\n", glGetString(GL_VENDOR));
        printf("       GL_RENDERER: %s\n", glGetString(GL_RENDERER));
        printf("       GL_VERSION:  %s\n", glGetString(GL_VERSION));
    }

    // ImGui init
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;

    if (!ImGui_ImplSDL2_InitForOpenGL(window, gl_ctx)) {
        printf("[ImGui] FAILED SDL2 backend init\n");
    } else if (!ImGui_ImplOpenGL3_Init("#version 330")) {
        printf("[ImGui] FAILED OpenGL3 backend init\n");
    } else {
        printf("[ImGui] OK - version %s\n", IMGUI_VERSION);

        // Render exactly one frame to prove the full pipeline works
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();
        ImGui::Begin("Test");
        ImGui::Text("Hello from CI");
        ImGui::End();
        ImGui::Render();

        glViewport(0, 0, 640, 480);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);

        printf("[ImGui] OK - single frame rendered successfully\n");
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();

    SDL_GL_DeleteContext(gl_ctx);
    SDL_DestroyWindow(window);
    SDL_Quit();

    printf("\n=== All checks complete ===\n");
    return ok ? 0 : 1;
}
