#include <stdio.h>      
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <math.h>

#include <raylib.h>
#define RAYGUI_IMPLEMENTATION   // 只能写在 main.c 里且必须在 raygui.h 前面
#include <raygui.h>

#include "common.h"     // 全组结构体、常量、文件路径宏（FILE_ALBUMS 等）
#include "album.h"      // 组员 A（GitHub 已提交部分：findAlbumIndexById / getGenreName / getMoodName 等）
#include "user.h"       // 组员 B（GitHub 已完整提交：loadRatings / saveRatings / buildUserProfile / getRatingStats）
// #include "recommend.h"  // TODO(组员 C): GitHub 尚未提交 recommend.h / recommend.c
#include "config.h"     // 组员 D：loadConfig / saveConfig


const char *labels[] = {
    "1. Album Library",
    "2. Users",
    "3. Recommendations",
    "4. Settings",
    "5. Statistics"
};


typedef enum {
    PAGE_MAIN_MENU = 0,
    PAGE_ALBUMS,
    PAGE_USER,
    PAGE_RECOMMENDATIONS,
    PAGE_SETTINGS,
    PAGE_STATISTICS
} AppPage;

typedef struct {
    Album albums[MAX_ALBUMS];               // 专辑库（组员 A 操作）
    int albumCount;

    Rating ratings[MAX_RATINGS];            // 用户行为（组员 B 操作）
    int ratingCount;

    UserProfile profile;                    // 用户偏好画像（B 计算，C 读取）

    RecommendResult results[TOP_RECOMMEND]; // Top-5 推荐结果（C 生成）
    int resultCount;

    double genreWeight;                     // 风格权重（注意用 double！）
    double moodWeight;                      // 情绪权重

    AppPage currentPage;                    // 当前页面
    bool shouldExit;                        // 是否退出循环
} AppState;

//==================== 数据加载与保存 ====================
void LoadAllData(AppState *state)
{
    /* 1. 全部清零，防止未初始化的脏数据 */
    memset(state, 0, sizeof(AppState));
    state->currentPage = PAGE_MAIN_MENU;
    state->shouldExit = false;

    /* 2. 依次读取 3 个文件（文件不存在时底层会自动设为 0 或默认值，不会崩溃） */
    // loadAlbums(FILE_ALBUMS, state->albums, MAX_ALBUMS, &state->albumCount);  // TODO(组员 A): GitHub 上 album.c 尚未实现 loadAlbums
    loadRatings(FILE_RATINGS, state->ratings, MAX_RATINGS, &state->ratingCount);
    loadConfig(FILE_CONFIG, &state->genreWeight, &state->moodWeight);

    /* 3. 根据刚加载的专辑和行为，立即计算一次用户偏好画像 */
    buildUserProfile(state->albums, state->albumCount,
                     state->ratings, state->ratingCount,
                     &state->profile);
}

void SaveAllData(AppState *state)
{
    // saveAlbums(FILE_ALBUMS, state->albums, state->albumCount);  // TODO(组员 A): GitHub 上 album.c 尚未实现 saveAlbums
    saveRatings(FILE_RATINGS, state->ratings, state->ratingCount);
    saveConfig(FILE_CONFIG, state->genreWeight, state->moodWeight);
}
//==================== 处理中文 ====================
const char *GetGenreNameEn(int genre)
{
    static const char *names[GENRE_COUNT] = {
        "Pop", "Rock", "Jazz", "Classical", "Electronic",
        "Hip-Hop", "R&B", "Folk", "Metal", "Soundtrack", "Other"
    };
    return (genre >= 0 && genre < GENRE_COUNT) ? names[genre] : "Unknown";
}

const char *GetMoodNameEn(int mood)
{
    static const char *names[MOOD_COUNT] = {
        "Happy", "Sad", "Relaxed", "Energetic", "Romantic"
    };
    return (mood >= 0 && mood < MOOD_COUNT) ? names[mood] : "Unknown";
}

//==================== GUI 页面绘制函数 ====================
void DrawSettingsPage(AppState *state)
{

    GuiPanel((Rectangle){ 100, 60, 600, 360 }, "Page 4 - Settings");
    DrawText("Inside Settings.", 140, 140, 20, DARKGRAY);
    if (GuiButton((Rectangle){ 300, 320, 200, 48 }, "< Back")) {
        state->currentPage = PAGE_MAIN_MENU;
    }
    float gw = (float)state->genreWeight;
    GuiSlider((Rectangle){ 260, 210, 260, 24 }, "0.0", "1.0", &gw, 0.0f, 1.0f);
    state->genreWeight = (double)gw;
    state->moodWeight = 1.0 - state->genreWeight;
    DrawText(TextFormat("Genre: %.2f | Mood: %.2f", state->genreWeight, 1.0f - state->genreWeight), 140, 250, 20, DARKGRAY);
    DrawText(TextFormat("Recommended: %.2f | %.2f", DEFAULT_GENRE_WEIGHT, DEFAULT_MOOD_WEIGHT), 140, 280, 20, GRAY);
}

void DrawUserPage(AppState *state)
{
    GuiPanel((Rectangle){ 100, 60, 600, 360 }, "Page 2 - Users");
    DrawText("Inside Users.", 140, 140, 20, DARKGRAY);
    if (GuiButton((Rectangle){ 300, 320, 200, 48 }, "< Back")) {
        state->currentPage = PAGE_MAIN_MENU;
    }
}

void DrawAlbumsPage(AppState *state)
{
    GuiPanel((Rectangle){ 100, 60, 600, 360 }, "Page 1 - Album Library");
    DrawText("Inside Album Library.", 140, 140, 20, DARKGRAY);
    if (GuiButton((Rectangle){ 300, 320, 200, 48 }, "< Back")) {
        state->currentPage = PAGE_MAIN_MENU;
    }
static int scrollIdx = 0;
static int activeIdx = -1;

/* 1. 把 albums[] 拼成以 ';' 分隔的字符串 */
static char listBuf[MAX_ALBUMS * 160];
int offset = 0;
listBuf[0] = '\0';

for (int i = 0; i < state->albumCount; i++) {
    offset += snprintf(listBuf + offset, sizeof(listBuf) - offset,"%s%d | %s - %s (%d)",
    (i == 0 ? "" : ";"),state->albums[i].id, state->albums[i].title, state->albums[i].artist, state->albums[i].year);
}

/* 2. 画列表 */
GuiListView((Rectangle){ 120, 90, 560, 300 }, listBuf, &scrollIdx, &activeIdx);

/* 3. 点选某行后，配合右侧按钮操作该专辑 */
if (activeIdx >= 0 && activeIdx < state->albumCount) {
    if (GuiButton((Rectangle){ 580, 90, 160, 44 }, "Delete")) {
        /* 用 albums[activeIdx].id 删除 */
        activeIdx = -1;   // 删完重置选中项，防止越界
    }
}
}

void DrawRecommendationsPage(AppState *state)
{
    GuiPanel((Rectangle){ 100, 60, 600, 360 }, "Page 3 - Recommendations");
    DrawText("Inside Recommendations.", 140, 140, 20, DARKGRAY);
    if (GuiButton((Rectangle){ 300, 320, 200, 48 }, "< Back")) {
        state->currentPage = PAGE_MAIN_MENU;
    }
    GuiGroupBox((Rectangle){ 260, 190, 260, 40 }, TextFormat(" AlbumID Score ")); 
    GuiGroupBox((Rectangle){ 260, 240, 260, 24 }, TextFormat("2.AlbumID Score")); 
    GuiGroupBox((Rectangle){ 260, 270, 260, 24 }, TextFormat("3.AlbumID Score"));
}

void DrawMainMenu(AppState *state)
{
    DrawText("Main Menu", 320, 60, 28, DARKBLUE);
    for(int i = 0; i < 5; i++) {
        if (GuiButton((Rectangle){ 270, 150 + i * 70, 260, 60 }, labels[i])) {
            state->currentPage = (AppPage)(i + 1);
        }
    }
    if(GuiButton((Rectangle){ 270, 150 + 5 * 70, 260, 60 }, "0. Save & Exit")) {
        state->shouldExit = true;
    }
}

void DrawStatisticsPage(AppState *state)
{
    int ratedCount = 0;
    int favoriteCount = 0;
    int listenedCount = 0;
    getRatingStats(state->ratings, state->ratingCount,
                   &ratedCount, &favoriteCount, &listenedCount);
    GuiPanel((Rectangle){ 100, 60, 600, 360 }, "Page 5 - Statistics");
    DrawText(TextFormat("Total: %d",     state->albumCount), 140, 100, 20, DARKBLUE);
    DrawText(TextFormat("Scored: %d",    ratedCount),        140, 130, 20, DARKBLUE);
    DrawText(TextFormat("Collected: %d", favoriteCount),     140, 160, 20, DARKBLUE);
    DrawText(TextFormat("Listened: %d",  listenedCount),     140, 190, 20, DARKBLUE);
    DrawText(TextFormat("Weights: Genre %.2f | Mood %.2f",
                    state->genreWeight, state->moodWeight), 140, 220, 20, DARKGRAY);
    if (GuiButton((Rectangle){ 300, 320, 200, 48 }, "< Back")) {
        state->currentPage = PAGE_MAIN_MENU;
    }
}



int main(void)
{
    InitWindow(800, 650, "Music Recommendation System");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);
    GuiSetStyle(LISTVIEW, LIST_ITEMS_HEIGHT, 32);
    GuiSetStyle(DEFAULT, TEXT_SIZE, 20);

    /* 声明全局状态并加载数据 */
    AppState state;
    LoadAllData(&state);

    while (!WindowShouldClose() && !state.shouldExit) {
        if (state.currentPage != PAGE_MAIN_MENU && IsKeyPressed(KEY_ESCAPE)) {
            state.currentPage = PAGE_MAIN_MENU;
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);

        switch (state.currentPage) {
            case PAGE_MAIN_MENU:       DrawMainMenu(&state);            break;
            case PAGE_ALBUMS:          DrawAlbumsPage(&state);          break;
            case PAGE_USER:            DrawUserPage(&state);            break;
            case PAGE_RECOMMENDATIONS: DrawRecommendationsPage(&state); break;
            case PAGE_SETTINGS:        DrawSettingsPage(&state);        break;
            case PAGE_STATISTICS:      DrawStatisticsPage(&state);      break;
        }

        EndDrawing();
    }
    SaveAllData(&state);

    CloseWindow();
    return 0;
}