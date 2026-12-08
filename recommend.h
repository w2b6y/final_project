#ifndef RECOMMEND_H
#define RECOMMEND_H

#include "common.h"

/* 生成个性化推荐 */
int generateRecommendations(const Album albums[], int albumCount,
                            const Rating ratings[], int ratingCount,
                            const UserProfile *profile,
                            double genreWeight, double moodWeight,
                            RecommendResult results[], int maxResults);

/* 展示推荐结果 */
void showRecommendations(const Album albums[], int albumCount,
                         const RecommendResult results[], int resultCount);

#endif
