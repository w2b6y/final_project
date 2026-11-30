#include <raylib.h>
#define RAYGUI_IMPLEMENTATION
#include <raygui.h>
#include <stdbool.h>
#include <math.h>
#include "common.h"

float genreWeight = 0.5f;

const char *labels[] = {
    "1. Album Library",
    "2. Users",
    "3. Recommendations",
    "4. Settings",
    "5. Statistics"
};

void DrawSettingsPage(AppPage *current_page, float *genre_weight)
{
    GuiPanel((Rectangle){ 100, 60, 600, 360 }, "Page 4 - Settings");
    DrawText("Inside Settings.", 140, 140, 20, DARKGRAY);
    if (GuiButton((Rectangle){ 300, 320, 200, 48 }, "< Back")) {
        *current_page = PAGE_MAIN_MENU;
    }
    GuiSlider((Rectangle){ 260, 210, 260, 24 }, "0.0", "1.0", genre_weight, 0.0f, 1.0f);
    DrawText(TextFormat("Genre: %.2f | Mood: %.2f", *genre_weight, 1.0f - *genre_weight), 140, 250, 20, DARKGRAY);

}

void DrawMainMenu(AppPage *current_page, bool *should_exit)
{
    DrawText("Main Menu", 320, 80, 28, DARKBLUE);
    for(int i = 0; i < 4; i++) {
        if (GuiButton((Rectangle){ 270, 180 + i * 60, 260, 50 }, labels[i])) {
            *current_page = (AppPage)(i + 1);
        }
    }
    if(GuiButton((Rectangle){ 270, 180 + 4 * 60, 260, 50 }, "0. Save & Exit")) {
        *should_exit = true;
    }
}



int main()
{
    InitWindow(800,500,"test");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);
    GuiSetStyle(DEFAULT,TEXT_SIZE,20);
    AppPage currentPage = PAGE_MAIN_MENU;
    bool should_exit = false;

    while (!WindowShouldClose()&&!should_exit) {
        /* 快捷键：非主菜单时按 Backspace 返回 */
        if (currentPage != PAGE_MAIN_MENU && IsKeyPressed(KEY_ESCAPE)) {
            currentPage = PAGE_MAIN_MENU;
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);

        switch (currentPage) {
        case PAGE_MAIN_MENU:
            DrawMainMenu(&currentPage, &should_exit);
            break;

        case PAGE_ALBUMS:
            GuiPanel((Rectangle){ 100, 60, 600, 360 }, "Page 1 - Album Library");
            DrawText("Inside Album Library.", 140, 140, 20, DARKGRAY);
            if (GuiButton((Rectangle){ 300, 320, 200, 48 }, "< Back")) {
                currentPage = PAGE_MAIN_MENU;
            }
            break;

        case PAGE_USER:
            GuiPanel((Rectangle){ 100, 60, 600, 360 }, "Page 2 - Users");
            DrawText("Inside Users.", 140, 140, 20, DARKGRAY);
            if (GuiButton((Rectangle){ 300, 320, 200, 48 }, "< Back")) {
                currentPage = PAGE_MAIN_MENU;
            }
            break;

        case PAGE_RECOMMENDATIONS:
            GuiPanel((Rectangle){ 100, 60, 600, 360 }, "Page 3 - Recommendations");
            DrawText("Inside Recommendations.", 140, 140, 20, DARKGRAY);
            if (GuiButton((Rectangle){ 300, 320, 200, 48 }, "< Back")) {
                currentPage = PAGE_MAIN_MENU;
            }
            break;

        case PAGE_SETTINGS:
            DrawSettingsPage(&currentPage, &genreWeight);
            break;
        }

    EndDrawing();
    }
    CloseWindow();
    saveConfig("data/config.txt", genreWeight, 1.0f - genreWeight);
    return 0;

}