#ifndef USER_H
#define USER_H

#include "common.h"

/* GUI version: success is USER_OK, errors are negative; never test as bool. */
typedef enum {
    USER_OK = 1,
    USER_INVALID_ARGUMENT = -1,
    USER_ALBUM_NOT_FOUND = -2,
    USER_CAPACITY_FULL = -3,
    USER_INVALID_SCORE = -4,
    USER_INVALID_STATUS = -5,
    USER_INVALID_FEEDBACK = -6
} UserStatus;

typedef enum {
    USER_RECORDS_ALL = 0,
    USER_RECORDS_RATED,
    USER_RECORDS_FAVORITES,
    USER_RECORDS_LISTENED,
    USER_RECORDS_BY_ALBUM_ID
} UserRecordFilter;

typedef struct {
    double genreAverage[GENRE_COUNT];
    int genreRatedCount[GENRE_COUNT];
    double moodAverage[MOOD_COUNT];
    int moodRatedCount[MOOD_COUNT];
} UserCategoryStats;

/* Unchanged file format and signatures. Disk I/O is explicit, not per frame. */
int loadRatings(const char *filename, Rating ratings[], int maxCount, int *ratingCount);
int saveRatings(const char *filename, const Rating ratings[], int ratingCount);

/* Pass values collected by the GUI. Invalid requests leave data unchanged.
 * albumCount/maxCount must match the actual arrays; maxCount may be zero.
 * Existing records can still be updated when the array is full.
 */
UserStatus rateAlbum(const Album albums[], int albumCount,
                     Rating ratings[], int *ratingCount, int maxCount,
                     int albumId, int score);
UserStatus toggleFavorite(const Album albums[], int albumCount,
                          Rating ratings[], int *ratingCount, int maxCount,
                          int albumId);
/* Use this idempotent setter for checkboxes; toggleFavorite is for buttons. */
UserStatus setFavorite(const Album albums[], int albumCount,
                       Rating ratings[], int *ratingCount, int maxCount,
                       int albumId, int isFavorite);
UserStatus updateListenedStatus(const Album albums[], int albumCount,
                                Rating ratings[], int *ratingCount, int maxCount,
                                int albumId, int listened);
UserStatus recordFeedback(const Album albums[], int albumCount,
                          Rating ratings[], int *ratingCount, int maxCount,
                          int albumId, int feedback);
const char *getUserStatusMessage(UserStatus status);

/* Read-only interfaces retained for A/C/D. Profile needs an explicit refresh. */
int findRatingIndexByAlbumId(const Rating ratings[], int ratingCount, int albumId);
void buildUserProfile(const Album albums[], int albumCount,
                      const Rating ratings[], int ratingCount, UserProfile *profile);
void getRatingStats(const Rating ratings[], int ratingCount,
                    int *ratedCount, int *favoriteCount, int *listenedCount);

/* Replace console showRatings: write source-array indexes in original order.
 * Return number written (0..maxResults), or -1 for invalid arguments.
 * Results are truncated to capacity. maxResults==0 allows indices==NULL.
 * Re-query after changing/loading/sorting the ratings array.
 */
int queryRatings(const Rating ratings[], int ratingCount,
                  UserRecordFilter filter, int albumId, int indices[], int maxResults);
/* Replace printed category averages; no rated data -> count=0, average=0. */
void getUserCategoryStats(const Album albums[], int albumCount,
                          const Rating ratings[], int ratingCount, UserCategoryStats *stats);

#endif
