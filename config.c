#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "config.h"

/* 内部辅助：清空标准输入缓冲区 */
static void clearConfigInputBuffer(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {}
}

/* 校验两个权重是否合法（均在 [0.0, 1.0] 且和为 1.0，允许 1e-6 浮点误差） */
static int isValidWeights(double gWeight, double mWeight) {
    if (gWeight < -1e-6 || gWeight > 1.0 + 1e-6) return 0;
    if (mWeight < -1e-6 || mWeight > 1.0 + 1e-6) return 0;
    if (fabs((gWeight + mWeight) - 1.0) > 1e-4) return 0;
    return 1;
}

/* 读取推荐权重配置文件；文件不存在或数据非法时恢复默认值并返回 0，成功返回 1 */
int loadConfig(const char *filename, double *genreWeight, double *moodWeight) {
    if (genreWeight == NULL || moodWeight == NULL) {
        return 0;
    }

    *genreWeight = DEFAULT_GENRE_WEIGHT;
    *moodWeight = DEFAULT_MOOD_WEIGHT;

    if (filename == NULL) {
        return 0;
    }

    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        return 0;
    }

    double g = 0.0, m = 0.0;
    int readCount = fscanf(fp, "%lf %lf", &g, &m);
    fclose(fp);

    if (readCount == 2 && isValidWeights(g, m)) {
        if (g < 0.0) g = 0.0;
        if (g > 1.0) g = 1.0;
        *genreWeight = g;
        *moodWeight = 1.0 - g;
        return 1;
    }

    *genreWeight = DEFAULT_GENRE_WEIGHT;
    *moodWeight = DEFAULT_MOOD_WEIGHT;
    return 0;
}

/* 保存推荐权重到配置文件；成功返回 1，失败返回 0 */
int saveConfig(const char *filename, double genreWeight, double moodWeight) {
    if (filename == NULL) {
        return 0;
    }

    if (!isValidWeights(genreWeight, moodWeight)) {
        genreWeight = DEFAULT_GENRE_WEIGHT;
        moodWeight = DEFAULT_MOOD_WEIGHT;
    }

    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        return 0;
    }

    fprintf(fp, "%.2f %.2f\n", genreWeight, moodWeight);
    fclose(fp);
    return 1;
}
