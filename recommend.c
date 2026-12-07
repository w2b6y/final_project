#include <stddef.h>
#include <stdio.h>
#include <math.h>

#include "recommend.h"
#include "album.h"
#include "user.h"
#define GENRE_PENALTY 0.10
#define MOOD_PENALTY 0.05


static double calculateTotalScore(double genreScore, double moodScore,double genreWeight, double moodWeight)
{
    double totalScore = (genreScore * genreWeight) + (moodScore * moodWeight);
    return totalScore;
}


static double calculateCategoryRarity(int category,const int categoryCounts[],int categorySize,int validCount)
{
    if(categoryCounts==NULL || categorySize<=0 || validCount<=0)
    {
        return 0.0; // 无效参数
    }
    if(category<0 || category>=categorySize)
    {
        return 0.0; // 无效类别
    }
    return 1.0 - ((double)categoryCounts[category] / validCount);
}


static double calculatePreferenceConcentration(const double preferences[],int count)
{
    int i;
    double sum=0.0, maxValue=0.0,average,concentration;
    if(preferences==NULL || count<=0)
    {
        return 0.0; // 无效参数
    }

    for(i=0; i<count; i++)
    {
        double value=preferences[i];
        if(value<0.0)
        {
            value=0.0; // 忽略负值
        }
        if(value>1.0)
        {
            value=1.0; // 限制最大值为1.0
        }
        sum+=value;
        if(value>maxValue)
        {
            maxValue=value;
        }
    }
    average=sum/count;
    
    if(average>=1.0)
    {
        return 0.0; // 避免除以零
    }
    concentration=(maxValue-average)/(1.0-average);

    if(concentration<0.0)
    {
        concentration=0.0; // 限制最小值为0.0
    }
    else if(concentration>1.0)
    {
        concentration=1.0; // 限制最大值为1.0
    }
    return concentration;
}


static void calculateAdaptiveWeights(const UserProfile *profile, double baseGenreWeight, double baseMoodWeight, double *adaptiveGenreWeight, double *adaptiveMoodWeight)
{
    double genreConcentration, moodConcentration,adjustedGenreWeight, adjustedMoodWeight;
    double originalTotalWeight = baseGenreWeight + baseMoodWeight;
    double adjustedTotalWeight;

    if(profile==NULL || adaptiveGenreWeight==NULL || adaptiveMoodWeight==NULL)
    {
        return; // 无效参数
    }
    if(baseGenreWeight<0.0 || baseMoodWeight<0.0 || originalTotalWeight<=0.0)
    {
        *adaptiveGenreWeight=0.0;
        *adaptiveMoodWeight=0.0;
        return; // 无效权重
    }
    genreConcentration=calculatePreferenceConcentration(profile->genrePref,GENRE_COUNT);
    moodConcentration=calculatePreferenceConcentration(profile->moodPref,MOOD_COUNT);
    adjustedGenreWeight=baseGenreWeight*(1.0+genreConcentration);
    adjustedMoodWeight=baseMoodWeight*(1.0+moodConcentration);
    adjustedTotalWeight=adjustedGenreWeight+adjustedMoodWeight;

    if(adjustedTotalWeight<=0.0)
    {
        *adaptiveGenreWeight=baseGenreWeight;
        *adaptiveMoodWeight=baseMoodWeight;
        return; // 避免除以零
    }
    *adaptiveGenreWeight=adjustedGenreWeight * originalTotalWeight / adjustedTotalWeight;
    *adaptiveMoodWeight=adjustedMoodWeight * originalTotalWeight / adjustedTotalWeight;
}


static void generateRecommendationReason(const Album *album, const RecommendResult *result)
{
    if(album==NULL || result==NULL)
    {
        printf("无推荐理由\n");
        return; // 无效参数
    }
    
    printf("推荐理由：专辑《%s》由%s演唱，曲风得分为%.2f，情绪得分为%.2f，总得分为%.2f。\n",
           album->title, album->artist, result->genreScore, result->moodScore, result->totalScore);
    
    if(result->genreScore >=0.8 && result->moodScore >=0.8)
    {
        printf("该专辑的曲风和情绪都与用户偏好高度匹配，推荐指数极高。\n");
    }
    else if(result->genreScore >=0.8)
    {
        printf("该专辑的%s曲风与用户偏好高度匹配，推荐指数较高。\n", getGenreName(album->genre));
    }
    else if(result->moodScore >=0.8)
    {
        printf("该专辑的%s情绪与用户偏好高度匹配，推荐指数较高。\n", getMoodName(album->mood));
    }
    else if(result->genreScore >=0.5 && result->moodScore >=0.5)
    {
        printf("该专辑的曲风和情绪与用户偏好均有一定匹配度，推荐指数较高。\n");
    }
    else if(result->totalScore >=0.0)
    {
        printf("该专辑与用户现有偏好具有一定综合匹配度。\n");
    }
    else
    {
        printf("该专辑作为多样化推荐候选，为用户提供多类型音乐选择\n");
    }
}


static int filterCandidates(const Album albums[],int albumCount,const Rating ratings[],int ratingCount,Album candidates[])
{
    int i,index;
    int count=0;

    for(i=0;i<albumCount;i++)
    {
       index = findRatingIndexByAlbumId(ratings,ratingCount,albums[i].id);

       if(index==-1)
       {
        candidates[count]=albums[i];
        count++;
       }
       else if(ratings[index].feedback!= -1 && ratings[index].listened!=1)
       {
        candidates[count]=albums[i];
        count++;
       }
       
    }
    return count;
}


static double calculateDiversityPenalty(const Album *candidate, const Album selectedAlbums[],int selectedCount)
{
    int i;
    double penalty=0.0;
    int genreRepeated=0,moodRepeated=0;

    if(candidate==NULL|| selectedCount<=0 || selectedAlbums==NULL)
    {
        return 0;
    }

    for(i=0;i< selectedCount;i++)
    {
        if(candidate->genre>=0 && candidate->genre< GENRE_COUNT &&candidate->genre== selectedAlbums[i].genre)
        {
            genreRepeated=1;
        }
        if(candidate->mood>=0 && candidate->mood<MOOD_COUNT && candidate->mood==selectedAlbums[i].mood)
        {
            moodRepeated=1;
        }
        if(genreRepeated && moodRepeated)
        {
            break;
        }
    } 
    
    if(genreRepeated)
    {
        penalty+=GENRE_PENALTY;
    }
    if(moodRepeated)
    {
        penalty+=MOOD_PENALTY;
    }
    return penalty;
}


static double calculateCoverageBonus(const Album *candidate,const Album selectedAlbums[],int selectedCount)
{
    int i;
    double bonus=0.0;
    int genreCovered=0,moodCovered=0;

    if(candidate==NULL || (selectedAlbums==NULL && selectedCount>0) || selectedCount<0)
    {
        return 0.0; // 无效参数
    }

    for(i=0;i<selectedCount;i++)
    {
        if(candidate->genre==selectedAlbums[i].genre)
        {
            genreCovered=1;
        }
        if(candidate->mood==selectedAlbums[i].mood)
        {
            moodCovered=1;
        }
    }
    if(candidate->genre>=0 && candidate->genre<GENRE_COUNT && !genreCovered)
    {
        bonus+=0.08;
    }
    if(candidate->mood>=0 && candidate->mood<MOOD_COUNT && !moodCovered)
    {
        bonus+=0.05;
    }
    return bonus;
}


static int selectDiverseRecommendations(const Album candidates[], int candidateCount,
                                const RecommendResult candidateResults[], RecommendResult results[], int maxResults)
{
    int selectedFlags[MAX_ALBUMS] = {0}; // 标记已选择的专辑
    Album selectedAlbums[MAX_ALBUMS];
    int i, selectedCount = 0;
    int bestIndex;
    double bestAdjustedScore,adjustedScore,diversityPenalty,coverageBonus;

    if(candidates == NULL || candidateResults == NULL || results == NULL || candidateCount <= 0 || maxResults <= 0 || candidateCount > MAX_ALBUMS )
    {
        return 0; // 无候选专辑或最大推荐数量为0
    }
    if(candidateCount<maxResults)
    {
        maxResults=candidateCount;
    }
    while(selectedCount < maxResults)
    {
        bestIndex = -1;
        bestAdjustedScore = -1.0;

        for(i=0; i<candidateCount; i++)
        {
            if(selectedFlags[i])
            {
                continue; // 已选择的专辑跳过
            }
            diversityPenalty = calculateDiversityPenalty(&candidates[i], selectedAlbums, selectedCount);
            coverageBonus = calculateCoverageBonus(&candidates[i], selectedAlbums, selectedCount);
            adjustedScore = candidateResults[i].totalScore - diversityPenalty + coverageBonus;
            if(bestIndex==-1 || adjustedScore > bestAdjustedScore)
            {
                bestAdjustedScore = adjustedScore;
                bestIndex = i;
            }
        }

        if(bestIndex == -1)
        {
            break; // 没有更多可选择的专辑
        }

        selectedFlags[bestIndex] = 1;
        selectedAlbums[selectedCount] = candidates[bestIndex];
        results[selectedCount] = candidateResults[bestIndex];
        selectedCount++;
    }
    return selectedCount;
}
    

int generateRecommendations(const Album albums[], int albumCount,
                            const Rating ratings[], int ratingCount,
                            const UserProfile *profile,
                            double genreWeight, double moodWeight,
                            RecommendResult results[], int maxResults)
{
    Album candidates[MAX_ALBUMS];
    RecommendResult allResults[MAX_ALBUMS];
    Album scoredCandidates[MAX_ALBUMS];
    int i, candidateCount, resultCount = 0;
    int genreCount[GENRE_COUNT] = {0}, moodCount[MOOD_COUNT] = {0};
    int validGenreCount = 0, validMoodCount = 0;
    double genreScore, moodScore, totalScore;
    double adaptiveGenreWeight=genreWeight, adaptiveMoodWeight=moodWeight;

    if(albums == NULL || profile == NULL || results == NULL || albumCount <= 0 || albumCount > MAX_ALBUMS || ratingCount < 0 || ratingCount > MAX_RATINGS || (ratingCount > 0 && ratings == NULL) || maxResults <= 0 || !isfinite(genreWeight) || !isfinite(moodWeight) || genreWeight < 0.0 || moodWeight < 0.0 || !isfinite(genreWeight + moodWeight) || genreWeight + moodWeight <= 0.0)
    {
        return 0; // 无效参数
    }
    if(profile->hasData==1)
    {
        calculateAdaptiveWeights(profile, genreWeight, moodWeight, &adaptiveGenreWeight, &adaptiveMoodWeight);
    }
    else
    {
        adaptiveGenreWeight=genreWeight;
        adaptiveMoodWeight=moodWeight;
    }

    candidateCount = filterCandidates(albums, albumCount, ratings, ratingCount, candidates);
           
    for(i=0; i<candidateCount; i++)
    {
        if(candidates[i].genre >= 0 && candidates[i].genre < GENRE_COUNT)
        {
            genreCount[candidates[i].genre]++;
            validGenreCount++;
        }
        if(candidates[i].mood >= 0 && candidates[i].mood < MOOD_COUNT)
        {
            moodCount[candidates[i].mood]++;
            validMoodCount++;
        }
    }
    for(i=0;i<candidateCount;i++)
    {
        if(profile->hasData==1)
        {
            if(candidates[i].genre<0 || candidates[i].genre>=GENRE_COUNT || candidates[i].mood<0 || candidates[i].mood>=MOOD_COUNT)
            {
                continue; // 无效类别，跳过
            }
            genreScore=profile->genrePref[candidates[i].genre];
            moodScore=profile->moodPref[candidates[i].mood];
            totalScore=calculateTotalScore(genreScore, moodScore, adaptiveGenreWeight, adaptiveMoodWeight);
        }
        else
        {
            genreScore=calculateCategoryRarity(candidates[i].genre, genreCount, GENRE_COUNT, validGenreCount);
            moodScore=calculateCategoryRarity(candidates[i].mood, moodCount, MOOD_COUNT, validMoodCount);
            totalScore=calculateTotalScore(genreScore, moodScore, adaptiveGenreWeight, adaptiveMoodWeight);
        }
        scoredCandidates[resultCount]=candidates[i];
        allResults[resultCount].albumId=candidates[i].id;
        allResults[resultCount].genreScore=genreScore;
        allResults[resultCount].moodScore=moodScore;
        allResults[resultCount].totalScore=totalScore;
        resultCount++;
    }
      
    return selectDiverseRecommendations(scoredCandidates, resultCount, allResults, results, maxResults);
}  


void showRecommendations(const Album albums[], int albumCount,
                         const RecommendResult results[], int resultCount)
{
    int i;
    int albumIndex;
    if(albums == NULL || results == NULL || albumCount <= 0 || resultCount <= 0)
    {
        printf("无推荐结果或专辑数据。\n");
        return;
    }
    printf("推荐结果：\n");
    for(i=0; i<resultCount; i++)
    {
        albumIndex = findAlbumIndexById(albums, albumCount, results[i].albumId);
        if(albumIndex != -1)
        {
            printf("专辑ID: %d, 名称: %s, 艺术家: %s, 曲风：%s, 情绪：%s, 曲风匹配度: %.2f, 情绪匹配度: %.2f, 综合评分: %.2f\n",
                   albums[albumIndex].id,
                   albums[albumIndex].title,
                   albums[albumIndex].artist,
                   getGenreName(albums[albumIndex].genre),
                   getMoodName(albums[albumIndex].mood),
                   results[i].genreScore,
                   results[i].moodScore,
                   results[i].totalScore);
            generateRecommendationReason(&albums[albumIndex], &results[i]);
        }
    }
}