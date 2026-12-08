/*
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
*/
