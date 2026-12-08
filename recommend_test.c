#include <stdio.h>
#include <string.h>
#include <math.h>
#include "common.h"
#include "recommend.h"
#include "album.h"
#include "user.h"

int loadTestAlbums(const char *filename, Album albums[],int maxCount, int *albumCount)
{
    FILE *file;
    char line[512];
    Album a;
    int count=0;

    if(albumCount==NULL)
    {
        return 0; // 无效参数
    }
    *albumCount=0;

    if(filename==NULL || albums==NULL || maxCount<=0)
    {
        return 0; // 无效参数
    }
    file=fopen(filename,"r");
    if(file==NULL)
    {
        printf("无法打开文件: %s\n", filename);
        return 0; // 文件打开失败
    }

    while(count<maxCount && fgets(line,sizeof(line),file)!=NULL)
    {
        line[strcspn(line, "\r\n")] = 0; // 去除换行符
        if(sscanf(line, "%d|%127[^|]|%127[^|]|%d|%d|%d", &a.id, a.title, a.artist, &a.genre, &a.mood, &a.year) != 6)
        {
            printf("文件格式错误: %s\n", line);
            continue; // 跳过格式错误的行
        }
        if(a.genre<0 || a.genre>=GENRE_COUNT || a.mood<0 || a.mood>=MOOD_COUNT)
        {
            printf("无效的曲风或情绪值: %s\n", line);
            continue; // 跳过无效的曲风或情绪值
        }
        if(findAlbumIndexById(albums, count, a.id) >=0 )
        {
            printf("重复的专辑ID: %d\n", a.id);
            continue; // 跳过重复的专辑ID
        }
        albums[count++] = a;
    }
    fclose(file);
    *albumCount=count;
    return count;
}

void analyzeRecommendationDiversity(const Album albums[],int albumCount,const RecommendResult results[],int resultCount,int *genreKinds,int *moodKinds)
{
    int i,index;
    int seenGenres[GENRE_COUNT]={0};
    int seenMoods[MOOD_COUNT]={0};

    *genreKinds=0;
    *moodKinds=0;

    for(i=0;i<resultCount;i++)
    {
        index=findAlbumIndexById(albums,albumCount,results[i].albumId);
        if(index<0)
        {
            continue; // 未找到专辑，跳过
        }
        if(albums[index].genre>=0 && albums[index].genre<GENRE_COUNT )
        {
            seenGenres[albums[index].genre]=1;
        }
        if(albums[index].mood>=0 && albums[index].mood<MOOD_COUNT )
        {
            seenMoods[albums[index].mood]=1;
        }
    }
    for(i=0;i<GENRE_COUNT;i++)
    {
        if(seenGenres[i]==1)
        {
            (*genreKinds)++;
        }
    }
    for(i=0;i<MOOD_COUNT;i++)
    {
        if(seenMoods[i]==1)
        {
            (*moodKinds)++;
        }
    }

}

int main(void)
{
    Album albums[MAX_ALBUMS];
    Rating ratings[MAX_RATINGS];
    UserProfile profile;
    RecommendResult results[TOP_RECOMMEND];
    RecommendResult diversityResults[TOP_RECOMMEND];
    int diversityGenreCount=0, diversityMoodCount=0;
    int diversityResultCount=0;                                                                                                   

    int albumCount=0, ratingCount=0;
    int resultCount;
    Rating emptyRatings[1]={{0,0,0,0,0}}; // 用于初始化空评分数组
    UserProfile coldStartProfile={{0}, {0}, 0}; // 用于初始化冷启动用户画像
    int coldStartResultCount;
    RecommendResult coldStartResults[TOP_RECOMMEND];
    Rating filterTestRatings[2]={
        {115, 2, -1, 1, 0}, // 负反馈但尚未听过
        {116, 4, 0, 0, 1} // 已听过但负无反馈
    };
    UserProfile filterTestProfile={{0}, {0}, 0}; 
    RecommendResult filterTestResults[TOP_RECOMMEND];
    int filterTestCount;
    

    printf("======== 音乐推荐系统测试程序 ========\n");

    loadTestAlbums(FILE_ALBUMS, albums, MAX_ALBUMS, &albumCount);
    printf("已加载 %d 张专辑。\n", albumCount);

    loadRatings(FILE_RATINGS, ratings, MAX_RATINGS, &ratingCount);
    printf("已加载 %d 条评分数据。\n", ratingCount);

    buildUserProfile(albums, albumCount, ratings, ratingCount, &profile);

    printf("用户画像状态: %s\n", profile.hasData ? "有有效偏好数据" : "暂无有效偏好数据");


    resultCount = generateRecommendations(albums, albumCount, ratings, ratingCount, &profile,
                                          DEFAULT_GENRE_WEIGHT, DEFAULT_MOOD_WEIGHT, results, TOP_RECOMMEND);
    
    printf("生成了 %d 条推荐结果。\n", resultCount);
    printf("\n========= 推荐结果展示 =========\n");
    
    showRecommendations(albums, albumCount, results, resultCount);

    printf("\n========= 多样性推荐测试 =========\n");
    diversityResultCount = generateRecommendations(albums, albumCount, ratings, ratingCount, &profile,
                                          DEFAULT_GENRE_WEIGHT, DEFAULT_MOOD_WEIGHT, diversityResults, TOP_RECOMMEND);
    analyzeRecommendationDiversity(albums, albumCount, diversityResults, diversityResultCount, &diversityGenreCount, &diversityMoodCount);
    printf("多样性测试推荐数量：%d\n",diversityResultCount);
    printf("覆盖的不同曲风数量：%d\n", diversityGenreCount);
    printf("覆盖的不同情绪数量：%d\n", diversityMoodCount);
    showRecommendations(albums, albumCount, diversityResults, diversityResultCount);                                      
                                          
    printf("\n========= 冷启动测试 =========\n");
    buildUserProfile(albums, albumCount, emptyRatings, 0 , &coldStartProfile);
    printf("用户画像推荐: %s\n", coldStartProfile.hasData ? "有有效用户画像" : "暂无有效偏好数据");

    coldStartResultCount = generateRecommendations(albums, albumCount, emptyRatings, 0, &coldStartProfile,
                                          DEFAULT_GENRE_WEIGHT, DEFAULT_MOOD_WEIGHT, coldStartResults, TOP_RECOMMEND);
    printf("冷启动推荐数量: %d\n", coldStartResultCount);
    showRecommendations(albums, albumCount, coldStartResults, coldStartResultCount);
    
    printf("\n=========负反馈与已听专辑过滤测试=========\n");
    buildUserProfile(albums,albumCount,filterTestRatings,0,&filterTestProfile);
    filterTestCount=generateRecommendations(albums,albumCount,filterTestRatings,2,&filterTestProfile,
                                          DEFAULT_GENRE_WEIGHT,DEFAULT_MOOD_WEIGHT,filterTestResults,TOP_RECOMMEND);
    printf("过滤测试推荐数量： %d\n",filterTestCount);
    showRecommendations(albums,albumCount,filterTestResults,filterTestCount);

    printf("\n========= 异常输入与边界测试 =========\n");
    /* 测试1: 空专辑数组*/
    printf("空专辑数组测试: %d\n", generateRecommendations(NULL, albumCount, ratings, ratingCount, &profile,
                                          DEFAULT_GENRE_WEIGHT, DEFAULT_MOOD_WEIGHT, results, TOP_RECOMMEND));
    /* 测试2: 空用户画像*/
    printf("空用户画像测试: %d\n", generateRecommendations(albums, albumCount, ratings, ratingCount, NULL,
                                          DEFAULT_GENRE_WEIGHT, DEFAULT_MOOD_WEIGHT, results, TOP_RECOMMEND));
    /* 测试3: 空结果数组*/
    printf("空结果数组测试: %d\n", generateRecommendations(albums, albumCount, ratings, ratingCount, &profile,
                                          DEFAULT_GENRE_WEIGHT, DEFAULT_MOOD_WEIGHT, NULL, TOP_RECOMMEND));
    /* 测试4: 专辑数量为0*/
    printf("专辑数量为0测试: %d\n", generateRecommendations(albums, 0, ratings, ratingCount, &profile,
                                          DEFAULT_GENRE_WEIGHT, DEFAULT_MOOD_WEIGHT, results, TOP_RECOMMEND));                                                                                                                          
    /* 测试5：负数评分数量 */
    printf("负数评分数量测试: %d\n", generateRecommendations(albums, albumCount, ratings, -1, &profile,
                                          DEFAULT_GENRE_WEIGHT, DEFAULT_MOOD_WEIGHT, results, TOP_RECOMMEND));
    /* 测试6：评分数量大于0但评分数组为空 */
    printf("评分数组为空测试: %d\n", generateRecommendations(albums, albumCount, NULL, 1 , &profile,
                                          DEFAULT_GENRE_WEIGHT, DEFAULT_MOOD_WEIGHT, results, TOP_RECOMMEND));
    /* 测试7：最大推荐数量为0 */
    printf("最大推荐数量为0测试: %d\n", generateRecommendations(albums, albumCount, ratings, ratingCount, &profile,
                                          DEFAULT_GENRE_WEIGHT, DEFAULT_MOOD_WEIGHT, results, 0)); 
    /* 测试8：负曲风权重 */
    printf("负曲风权重测试: %d\n", generateRecommendations(albums, albumCount, ratings, ratingCount, &profile,
                                          -0.5, 0.3, results, TOP_RECOMMEND));
    /* 测试9：两个权重均为0 */
    printf("两个权重均为0测试: %d\n", generateRecommendations(albums, albumCount, ratings, ratingCount, &profile,
                                           0.0, 0.0, results, TOP_RECOMMEND));
    /* 测试10：NaN权重 */
    printf("NaN权重测试: %d\n", generateRecommendations(albums, albumCount, ratings, ratingCount, &profile,
                                           NAN, 0.3, results, TOP_RECOMMEND));
    /* 测试11：无穷大权重 */
    printf("无穷大权重测试: %d\n", generateRecommendations(albums, albumCount, ratings, ratingCount, &profile,
                                           INFINITY, 0.3, results, TOP_RECOMMEND));
    /* 测试12：最大推荐数量大于专辑总数 */
    int largeResultCount = generateRecommendations(albums, albumCount, ratings, ratingCount, &profile,
                                          DEFAULT_GENRE_WEIGHT, DEFAULT_MOOD_WEIGHT, results, MAX_ALBUMS);
    printf("最大推荐数量大于专辑总数测试: %d\n", largeResultCount);
    return 0;
}