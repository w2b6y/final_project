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
#include "recommend.h"  // 组员 C：generateRecommendations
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
/*User页*/


void showUserActivityTab(AppState *state)
{
    static int scrollIdx = 0;
    static int activeIdx = -1;
    static char tipMsg[128] = "Select a record on the left to edit.";
    static char listBuf[MAX_RATINGS * 128];
    int offset = 0;
    listBuf[0] = '\0';

    for (int i = 0; i < state->ratingCount; i++) {
        const Rating *r = &state->ratings[i];
        const char *fb = (r->feedback == 1) ? "Like"
                       : (r->feedback == -1 ? "Dislike" : "None");

        /* 如果专辑库有数据就查名字，暂时为空就显示 Album #ID */
        int aIdx = findAlbumIndexById(state->albums, state->albumCount, r->albumId);
        const char *name = (aIdx >= 0) ? state->albums[aIdx].title : "Album";

        if (offset < (int)sizeof(listBuf) - 1) {
            offset += snprintf(listBuf + offset, sizeof(listBuf) - offset,
                               "%s#%d %s | S:%d | %s | %s | %s",
                               (i == 0 ? "" : ";"),
                               r->albumId, name, r->score,
                               r->isFavorite ? "Fav" : "-",
                               r->listened ? "Listened" : "Unread",
                               fb);
        }
    }

    if (activeIdx >= state->ratingCount) activeIdx = -1;
    GuiListView((Rectangle){ 30, 120, 450, 440 }, listBuf, &scrollIdx, &activeIdx);
    GuiGroupBox((Rectangle){ 500, 120, 270, 440 }, "Edit Selected Record");

    if (activeIdx >= 0 && activeIdx < state->ratingCount) {
        const Rating *sel = &state->ratings[activeIdx];
        const char *fb = (sel->feedback == 1) ? "Like"
                       : (sel->feedback == -1 ? "Dislike" : "None");

        /* 当前详情 */
        DrawText(TextFormat("Album ID: %d", sel->albumId),             518, 145, 20, DARKBLUE);
        DrawText(TextFormat("Score: %d / 5", sel->score),              518, 178, 18, DARKGRAY);
        DrawText(TextFormat("Favorite: %s", sel->isFavorite ? "YES" : "NO"), 518, 204, 18, DARKGRAY);
        DrawText(TextFormat("Listened: %s", sel->listened ? "YES" : "NO"),   518, 230, 18, DARKGRAY);
        DrawText(TextFormat("Feedback: %s", fb),                       518, 256, 18, DARKGRAY);

        /* 功能 1：给专辑评分（用 5 个小按钮代替输入框，绝不会输错！） */
        DrawText("Rate (1~5):", 518, 294, 18, DARKGRAY);
        for (int s = 1; s <= 5; s++) {
            Rectangle btn = { 518 + (s - 1) * 48, 320, 42, 34 };
            if (GuiButton(btn, TextFormat("%d", s))) {
                // TODO(组员 B): setAlbumScore(state->albums, state->albumCount, state->ratings, &state->ratingCount, MAX_RATINGS, sel->albumId, s);
                // TODO(组员 B): buildUserProfile(state->albums, state->albumCount, state->ratings, state->ratingCount, &state->profile);
                snprintf(tipMsg, sizeof(tipMsg), "TODO: Set Album #%d score -> %d", sel->albumId, s);
            }
        }

        /* 功能 2：收藏 / 取消收藏 */
        if (GuiButton((Rectangle){ 518, 372, 234, 38 },
                      sel->isFavorite ? "Remove Favorite" : "Add to Favorite")) {
            // TODO(组员 B): toggleAlbumFavorite(state->albums, state->albumCount, state->ratings, &state->ratingCount, MAX_RATINGS, sel->albumId);
            // TODO(组员 B): buildUserProfile(state->albums, state->albumCount, state->ratings, state->ratingCount, &state->profile);
            snprintf(tipMsg, sizeof(tipMsg), "TODO: Toggle favorite for Album #%d", sel->albumId);
        }

        /* 功能 3：修改已听状态 */
        if (GuiButton((Rectangle){ 518, 420, 234, 38 },
                      sel->listened ? "Mark as Unlistened" : "Mark as Listened")) {
            // TODO(组员 B): setAlbumListened(state->albums, state->albumCount, state->ratings, &state->ratingCount, MAX_RATINGS, sel->albumId, !sel->listened);
            // TODO(组员 B): buildUserProfile(state->albums, state->albumCount, state->ratings, state->ratingCount, &state->profile);
            snprintf(tipMsg, sizeof(tipMsg), "TODO: Toggle listened for Album #%d", sel->albumId);
        }

        /* 功能 4：推荐反馈（Like / None / Dislike） */
        DrawText("Feedback:", 518, 470, 18, DARKGRAY);
        if (GuiButton((Rectangle){ 518, 496, 74, 36 }, "Like")) {
            // TODO(组员 B): setAlbumFeedback(state->albums, state->albumCount, state->ratings, &state->ratingCount, MAX_RATINGS, sel->albumId, 1);
            // TODO(组员 B): buildUserProfile(state->albums, state->albumCount, state->ratings, state->ratingCount, &state->profile);
            snprintf(tipMsg, sizeof(tipMsg), "TODO: Feedback Like for #%d", sel->albumId);
        }
        if (GuiButton((Rectangle){ 598, 496, 74, 36 }, "None")) {
            // TODO(组员 B): setAlbumFeedback(state->albums, state->albumCount, state->ratings, &state->ratingCount, MAX_RATINGS, sel->albumId, 0);
            // TODO(组员 B): buildUserProfile(state->albums, state->albumCount, state->ratings, state->ratingCount, &state->profile);
            snprintf(tipMsg, sizeof(tipMsg), "TODO: Clear feedback for #%d", sel->albumId);
        }
        if (GuiButton((Rectangle){ 678, 496, 74, 36 }, "Skip")) {
            // TODO(组员 B): setAlbumFeedback(state->albums, state->albumCount, state->ratings, &state->ratingCount, MAX_RATINGS, sel->albumId, -1);
            // TODO(组员 B): buildUserProfile(state->albums, state->albumCount, state->ratings, state->ratingCount, &state->profile);
            snprintf(tipMsg, sizeof(tipMsg), "TODO: Feedback Dislike for #%d", sel->albumId);
        }
    } else {
        DrawText("Click a row on the left", 530, 290, 18, GRAY);
    }

    DrawText(TextFormat("Records: %d | %s", state->ratingCount, tipMsg), 30, 585, 18, DARKGRAY);
}

void showUserProfileTab(AppState *state)
{
    GuiGroupBox((Rectangle){ 30, 120, 740, 440 }, "User Preference Profile (0.00 ~ 1.00)");

    /* 刷新画像按钮（调用组员 B 已实现的 buildUserProfile） */
    if (GuiButton((Rectangle){ 590, 580, 180, 38 }, "Refresh Profile")) {
        buildUserProfile(state->albums, state->albumCount,
                         state->ratings, state->ratingCount,
                         &state->profile);
    }

    if (!state->profile.hasData) {
        DrawText("No preference data yet.", 260, 280, 22, GRAY);
        DrawText("(Need loaded albums + user ratings to build profile)", 140, 320, 18, LIGHTGRAY);
        return;
    }

    /* 左侧：11 种风格偏好进度条 */
    DrawText("Genre Preferences", 55, 145, 20, DARKBLUE);
    for (int g = 0; g < GENRE_COUNT; g++) {
        int y = 180 + g * 32;
        double val = state->profile.genrePref[g];
        DrawText(GetGenreNameEn(g), 55, y, 17, DARKGRAY);

        /* 底槽 + 蓝色填充条 */
        DrawRectangle(175, y + 2, 160, 16, LIGHTGRAY);
        DrawRectangle(175, y + 2, (int)(160 * val), 16, SKYBLUE);
        DrawText(TextFormat("%.2f", val), 345, y, 17, DARKBLUE);
    }

    /* 右侧：5 种情绪偏好进度条 */
    DrawText("Mood Preferences", 440, 145, 20, DARKGREEN);
    for (int m = 0; m < MOOD_COUNT; m++) {
        int y = 180 + m * 46;
        double val = state->profile.moodPref[m];
        DrawText(GetMoodNameEn(m), 440, y, 17, DARKGRAY);

        DrawRectangle(545, y + 2, 150, 16, LIGHTGRAY);
        DrawRectangle(545, y + 2, (int)(150 * val), 16, GREEN);
        DrawText(TextFormat("%.2f", val), 705, y, 17, DARKGREEN);
    }
}


void DrawUserPage(AppState *state)
{
    static int activeTab = 0;
    /* 顶部标题 + 返回按钮 */
    DrawText("Page 2 - User Activity & Profile", 30, 24, 24, DARKBLUE);
    if (GuiButton((Rectangle){ 650, 20, 120, 36 }, "< Back")) {
        state->currentPage = PAGE_MAIN_MENU;
    }

    /* 两个 Tab 切换按钮 + 底部蓝色选中指示线 */
    if (GuiButton((Rectangle){ 30, 68, 200, 34 }, "1. Activity & Edit")) {
        activeTab = 0;
    }
    if (GuiButton((Rectangle){ 242, 68, 220, 34 }, "2. Preference Profile")) {
        activeTab = 1;
        /* 每次切过来自动刷新一次画像 */
        buildUserProfile(state->albums, state->albumCount,
                         state->ratings, state->ratingCount,
                         &state->profile);
    }
    DrawRectangle(activeTab == 0 ? 30 : 242, 102, activeTab == 0 ? 200 : 220, 3, DARKBLUE);

    /* 根据当前 Tab 画出对应内容 */
    if (activeTab == 0) {
        showUserActivityTab(state);
    } else {
        showUserProfileTab(state);
    }
}

void DrawAlbumsPage(AppState *state)
{
    static int scrollIdx = 0;
    static int activeIdx = -1;
    static char tipMsg[128] = "Waiting for Group A to finish album.c interfaces.";

    DrawText("Page 1 - Album Library", 30, 24, 24, DARKBLUE);
    if (GuiButton((Rectangle){ 650, 20, 120, 36 }, "< Back")) {
        state->currentPage = PAGE_MAIN_MENU;
    }

    static char listBuf[MAX_ALBUMS * 160];
    int offset = 0;
    listBuf[0] = '\0';
    for (int i = 0; i < state->albumCount; i++) {
        const Album *a = &state->albums[i];
        if (offset < (int)sizeof(listBuf) - 1) {
            offset += snprintf(listBuf + offset, sizeof(listBuf) - offset,
                               "%s%d | %s - %s (%d)",
                               (i == 0 ? "" : ";"), a->id, a->title, a->artist, a->year);
        }
    }
    if (activeIdx >= state->albumCount) activeIdx = -1;

    GuiListView((Rectangle){ 30, 80, 520, 480 }, listBuf, &scrollIdx, &activeIdx);

    GuiGroupBox((Rectangle){ 570, 80, 200, 190 }, "Selected Album");
    if (activeIdx >= 0 && activeIdx < state->albumCount) {
        const Album *sel = &state->albums[activeIdx];
        DrawText(TextFormat("ID: %d", sel->id),                       585, 110, 18, DARKBLUE);
        DrawText(TextFormat("Year: %d", sel->year),                   585, 140, 18, DARKGRAY);
        DrawText(TextFormat("Genre: %s", GetGenreNameEn(sel->genre)), 585, 170, 18, DARKGRAY);
        DrawText(TextFormat("Mood: %s", GetMoodNameEn(sel->mood)),    585, 200, 18, DARKGREEN);
    } else {
        DrawText("No selection", 612, 165, 18, GRAY);
    }

    if (GuiButton((Rectangle){ 570, 290, 200, 42 }, "+ Add Album"))   snprintf(tipMsg, sizeof(tipMsg), "TODO(A): Add album");
    if (GuiButton((Rectangle){ 570, 344, 200, 42 }, "Edit Selected")) snprintf(tipMsg, sizeof(tipMsg), "TODO(A): Edit album");
    if (GuiButton((Rectangle){ 570, 398, 200, 42 }, "Delete"))        snprintf(tipMsg, sizeof(tipMsg), "TODO(A): Delete album");
    if (GuiButton((Rectangle){ 570, 452, 200, 42 }, "Sort / Filter")) snprintf(tipMsg, sizeof(tipMsg), "TODO(A): Sort / Filter");
    if (GuiButton((Rectangle){ 570, 506, 200, 42 }, "Album Stats"))   snprintf(tipMsg, sizeof(tipMsg), "TODO(A): Album stats");

    DrawText(TextFormat("Albums: %d | %s", state->albumCount, tipMsg), 30, 585, 17, DARKGRAY);
}

void DrawRecommendationsPage(AppState *state)
{
    static char tipMsg[128] = "Click 'Generate Top-5' to compute recommendations.";

    DrawText("Page 3 - Recommendations", 30, 24, 24, DARKBLUE);
    if (GuiButton((Rectangle){ 650, 20, 120, 36 }, "< Back")) {
        state->currentPage = PAGE_MAIN_MENU;
    }

    DrawText(TextFormat("Weights: Genre %.2f | Mood %.2f", state->genreWeight, state->moodWeight),
             30, 80, 18, DARKGRAY);

    if (GuiButton((Rectangle){ 550, 72, 220, 38 }, "Generate Top-5")) {
        buildUserProfile(state->albums, state->albumCount,
                         state->ratings, state->ratingCount, &state->profile);
        state->resultCount = generateRecommendations(
            state->albums, state->albumCount, state->ratings, state->ratingCount,
            &state->profile, state->genreWeight, state->moodWeight,
            state->results, TOP_RECOMMEND
        );
        snprintf(tipMsg, sizeof(tipMsg),
                 state->resultCount > 0 ? "Generated %d recommendations." : "No candidates yet.",
                 state->resultCount);
    }

    if (state->resultCount <= 0) {
        GuiGroupBox((Rectangle){ 30, 126, 740, 440 }, "Recommendation Results");
        DrawText("No recommendations yet.", 275, 325, 22, GRAY);
    } else {
        for (int i = 0; i < state->resultCount; i++) {
            const RecommendResult *rec = &state->results[i];
            int aIdx = findAlbumIndexById(state->albums, state->albumCount, rec->albumId);
            int y = 126 + i * 88;

            DrawRectangleRec((Rectangle){ 30, y, 740, 78 }, WHITE);
            DrawRectangleLines(30, y, 740, 78, LIGHTGRAY);

            if (aIdx >= 0) {
                const Album *a = &state->albums[aIdx];
                DrawText(TextFormat("#%d [%d] %s - %s", i + 1, a->id, a->title, a->artist),
                         46, y + 12, 19, DARKBLUE);
                DrawText(TextFormat("%s / %s | G:%.2f  M:%.2f  Total:%.2f",
                                    GetGenreNameEn(a->genre), GetMoodNameEn(a->mood),
                                    rec->genreScore, rec->moodScore, rec->totalScore),
                         46, y + 44, 16, DARKGRAY);
            } else {
                DrawText(TextFormat("#%d Album #%d | Total: %.2f", i + 1, rec->albumId, rec->totalScore),
                         46, y + 26, 19, DARKBLUE);
            }

            if (GuiButton((Rectangle){ 592, y + 20, 78, 36 }, "Like")) {
                if (recordFeedback(state->albums, state->albumCount,
                                   state->ratings, &state->ratingCount, MAX_RATINGS, rec->albumId, 1) == USER_OK) {
                    buildUserProfile(state->albums, state->albumCount,
                                     state->ratings, state->ratingCount, &state->profile);
                    snprintf(tipMsg, sizeof(tipMsg), "Liked #%d", rec->albumId);
                }
            }
            if (GuiButton((Rectangle){ 678, y + 20, 78, 36 }, "Skip")) {
                if (recordFeedback(state->albums, state->albumCount,
                                   state->ratings, &state->ratingCount, MAX_RATINGS, rec->albumId, -1) == USER_OK) {
                    buildUserProfile(state->albums, state->albumCount,
                                     state->ratings, state->ratingCount, &state->profile);
                    snprintf(tipMsg, sizeof(tipMsg), "Skipped #%d", rec->albumId);
                }
            }
        }
    }

    DrawText(tipMsg, 30, 588, 17, DARKGRAY);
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
