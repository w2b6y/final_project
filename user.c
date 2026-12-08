#include "user.h"
#include "album.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* File input only: the business module never reads from the keyboard. */
static int readLine(FILE *stream, char *line, int size)
{
    int ch, used = 0, invalid = 0;
    while ((ch = fgetc(stream)) != EOF && ch != '\n') {
        if (ch == '\0') invalid = 1;
        if (used < size - 1) line[used++] = (char)ch;
        else invalid = 1;
    }
    line[used] = '\0';
    if (ch == EOF && used == 0 && !invalid) return 0;
    return invalid ? -1 : 1;
}

static int parseInt(const char **cursor, int *value)
{
    char *end;
    long number;
    const char *p = *cursor;
    while (isspace((unsigned char)*p)) ++p;
    errno = 0;
    number = strtol(p, &end, 10);
    if (end == p || errno == ERANGE || number < INT_MIN || number > INT_MAX) return 0;
    *value = (int)number;
    *cursor = end;
    return 1;
}

static int validRating(const Rating *r)
{
    return r->albumId > 0 && r->score >= 0 && r->score <= 5 &&
           r->feedback >= -1 && r->feedback <= 1 &&
           (r->isFavorite == 0 || r->isFavorite == 1) &&
           (r->listened == 0 || r->listened == 1);
}

int findRatingIndexByAlbumId(const Rating ratings[], int ratingCount, int albumId)
{
    int i;
    if (ratings) for (i = 0; i < ratingCount; ++i)
        if (ratings[i].albumId == albumId) return i;
    return -1;
}

/* Read current whitespace format and the earlier pipe-separated format. */
static int parseRating(const char *line, Rating *r)
{
    int fields[5], i, pipeFormat = strchr(line, '|') != NULL;
    const char *p = line;
    for (i = 0; i < 5; ++i) {
        if (!parseInt(&p, &fields[i])) return 0;
        if (i < 4) {
            if (!pipeFormat && !isspace((unsigned char)*p)) return 0;
            while (isspace((unsigned char)*p)) ++p;
            if (pipeFormat && *p++ != '|') return 0;
        }
    }
    while (isspace((unsigned char)*p)) ++p;
    if (*p) return 0;
    *r = (Rating){fields[0], fields[1], fields[2], fields[3], fields[4]};
    return validRating(r);
}

int loadRatings(const char *filename, Rating ratings[], int maxCount, int *ratingCount)
{
    FILE *file;
    char line[256];
    int status, index, firstLine = 1;
    Rating r;
    if (!ratingCount) return 0;
    *ratingCount = 0;
    if (!filename || !ratings || maxCount <= 0 || !(file = fopen(filename, "r"))) return 0;
    while ((status = readLine(file, line, sizeof line)) != 0) {
        const char *p = line;
        if (firstLine && strncmp(p, "\xEF\xBB\xBF", 3) == 0) p += 3;
        firstLine = 0;
        if (status < 0 || !parseRating(p, &r)) continue;
        index = findRatingIndexByAlbumId(ratings, *ratingCount, r.albumId);
        if (index >= 0) ratings[index] = r;
        else if (*ratingCount < maxCount) ratings[(*ratingCount)++] = r;
    }
    fclose(file);
    return *ratingCount;
}

int saveRatings(const char *filename, const Rating ratings[], int ratingCount)
{
    FILE *file;
    int i, ok = 1;
    if (!filename || ratingCount < 0 || (!ratings && ratingCount > 0)) return 0;
    for (i = 0; i < ratingCount; ++i)
        if (!validRating(&ratings[i]) ||
            findRatingIndexByAlbumId(ratings, i, ratings[i].albumId) >= 0) return 0;
    file = fopen(filename, "w");
    if (!file) return 0;
    for (i = 0; i < ratingCount; ++i) {
        const Rating *r = &ratings[i];
        if (fprintf(file, "%d %d %d %d %d\n", r->albumId, r->score,
                    r->feedback, r->isFavorite, r->listened) < 0) { ok = 0; break; }
    }
    if (fclose(file) != 0) ok = 0;
    return ok;
}

enum EditAction { EDIT_SCORE, EDIT_FAVORITE, EDIT_LISTENED, EDIT_FEEDBACK, EDIT_TOGGLE };

/* Collect/validate GUI values before this call; also validate at this boundary.
 * Commit only after every check, so rejected actions cannot partially mutate data.
 */
static UserStatus editBehavior(const Album albums[], int albumCount,
                               Rating ratings[], int *ratingCount, int maxCount,
                               int albumId, enum EditAction action, int value)
{
    int index;
    Rating updated;
    if (!ratings || !ratingCount || maxCount < 0 || *ratingCount < 0 ||
        *ratingCount > maxCount || albumCount < 0 || (!albums && albumCount > 0) || albumId <= 0)
        return USER_INVALID_ARGUMENT;
    if (action == EDIT_SCORE && (value < 1 || value > 5)) return USER_INVALID_SCORE;
    if ((action == EDIT_FAVORITE || action == EDIT_LISTENED) && value != 0 && value != 1)
        return USER_INVALID_STATUS;
    if (action == EDIT_FEEDBACK && (value < -1 || value > 1)) return USER_INVALID_FEEDBACK;
    if (findAlbumIndexById(albums, albumCount, albumId) < 0) return USER_ALBUM_NOT_FOUND;
    index = findRatingIndexByAlbumId(ratings, *ratingCount, albumId);
    if (index < 0 && *ratingCount >= maxCount) return USER_CAPACITY_FULL;
    updated = index >= 0 ? ratings[index] : (Rating){albumId, 0, 0, 0, 0};
    if (!validRating(&updated)) return USER_INVALID_ARGUMENT;
    switch (action) {
    case EDIT_SCORE: updated.score = value; break;
    case EDIT_FAVORITE: updated.isFavorite = value; break;
    case EDIT_LISTENED: updated.listened = value; break;
    case EDIT_FEEDBACK: updated.feedback = value; break;
    case EDIT_TOGGLE: updated.isFavorite = !updated.isFavorite; break;
    }
    if (index < 0) index = (*ratingCount)++;
    ratings[index] = updated;
    return USER_OK;
}

UserStatus rateAlbum(const Album a[], int n, Rating r[], int *c, int max, int id, int score)
{ return editBehavior(a, n, r, c, max, id, EDIT_SCORE, score); }
UserStatus toggleFavorite(const Album a[], int n, Rating r[], int *c, int max, int id)
{ return editBehavior(a, n, r, c, max, id, EDIT_TOGGLE, 0); }
UserStatus setFavorite(const Album a[], int n, Rating r[], int *c, int max, int id, int favorite)
{ return editBehavior(a, n, r, c, max, id, EDIT_FAVORITE, favorite); }
UserStatus updateListenedStatus(const Album a[], int n, Rating r[], int *c, int max, int id, int listened)
{ return editBehavior(a, n, r, c, max, id, EDIT_LISTENED, listened); }
UserStatus recordFeedback(const Album a[], int n, Rating r[], int *c, int max, int id, int feedback)
{ return editBehavior(a, n, r, c, max, id, EDIT_FEEDBACK, feedback); }

const char *getUserStatusMessage(UserStatus status)
{
    switch (status) {
    case USER_OK: return "Updated successfully";
    case USER_INVALID_ARGUMENT: return "Invalid user data or album ID";
    case USER_ALBUM_NOT_FOUND: return "Album not found";
    case USER_CAPACITY_FULL: return "User records are full";
    case USER_INVALID_SCORE: return "Score must be between 1 and 5";
    case USER_INVALID_STATUS: return "Status must be 0 or 1";
    case USER_INVALID_FEEDBACK: return "Feedback must be -1, 0 or 1";
    default: return "Unknown user result";
    }
}

int queryRatings(const Rating ratings[], int ratingCount,
                  UserRecordFilter filter, int albumId, int indices[], int maxResults)
{
    int i, written = 0;
    if (ratingCount < 0 || (!ratings && ratingCount > 0) || maxResults < 0 ||
        (!indices && maxResults > 0) || filter < USER_RECORDS_ALL || filter > USER_RECORDS_BY_ALBUM_ID ||
        (filter == USER_RECORDS_BY_ALBUM_ID && albumId <= 0)) return -1;
    for (i = 0; i < ratingCount && written < maxResults; ++i) {
        const Rating *r = &ratings[i];
        if ((filter == USER_RECORDS_RATED && r->score == 0) ||
            (filter == USER_RECORDS_FAVORITES && !r->isFavorite) ||
            (filter == USER_RECORDS_LISTENED && !r->listened) ||
            (filter == USER_RECORDS_BY_ALBUM_ID && r->albumId != albumId)) continue;
        indices[written++] = i;
    }
    return written;
}

void getRatingStats(const Rating ratings[], int ratingCount,
                    int *ratedCount, int *favoriteCount, int *listenedCount)
{
    int i, rated = 0, favorite = 0, listened = 0;
    for (i = 0; ratings && i < ratingCount; ++i) {
        rated += ratings[i].score > 0;
        favorite += ratings[i].isFavorite == 1;
        listened += ratings[i].listened == 1;
    }
    if (ratedCount) *ratedCount = rated;
    if (favoriteCount) *favoriteCount = favorite;
    if (listenedCount) *listenedCount = listened;
}

/* Explicit dislikes/one-star ratings are data even when their preference is 0. */
void buildUserProfile(const Album albums[], int albumCount,
                      const Rating ratings[], int ratingCount, UserProfile *profile)
{
    int genreCount[GENRE_COUNT] = {0}, moodCount[MOOD_COUNT] = {0};
    int i, index;
    if (!profile) return;
    memset(profile, 0, sizeof *profile);
    for (i = 0; albums && ratings && i < ratingCount; ++i) {
        const Rating *r = &ratings[i];
        const Album *a;
        double value;
        if (!validRating(r) || !(r->score || r->feedback || r->isFavorite || r->listened)) continue;
        index = findAlbumIndexById(albums, albumCount, r->albumId);
        if (index < 0) continue;
        a = &albums[index];
        if (a->genre < 0 || a->genre >= GENRE_COUNT || a->mood < 0 || a->mood >= MOOD_COUNT) continue;
        value = (r->score > 0 ? (r->score - 1) / 4.0 : 0.0) +
                0.20 * r->isFavorite + 0.05 * r->listened + 0.25 * r->feedback;
        if (value < 0.0) value = 0.0;
        if (value > 1.0) value = 1.0;
        profile->genrePref[a->genre] += value;
        profile->moodPref[a->mood] += value;
        ++genreCount[a->genre];
        ++moodCount[a->mood];
        profile->hasData = 1;
    }
    for (i = 0; i < GENRE_COUNT; ++i)
        if (genreCount[i]) profile->genrePref[i] /= genreCount[i];
    for (i = 0; i < MOOD_COUNT; ++i)
        if (moodCount[i]) profile->moodPref[i] /= moodCount[i];
}

void getUserCategoryStats(const Album albums[], int albumCount,
                          const Rating ratings[], int ratingCount, UserCategoryStats *stats)
{
    int i, index;
    if (!stats) return;
    memset(stats, 0, sizeof *stats);
    for (i = 0; albums && ratings && i < ratingCount; ++i) {
        const Rating *r = &ratings[i];
        const Album *a;
        if (!validRating(r) || r->score == 0) continue;
        index = findAlbumIndexById(albums, albumCount, r->albumId);
        if (index < 0) continue;
        a = &albums[index];
        if (a->genre < 0 || a->genre >= GENRE_COUNT || a->mood < 0 || a->mood >= MOOD_COUNT) continue;
        stats->genreAverage[a->genre] += r->score;
        stats->moodAverage[a->mood] += r->score;
        ++stats->genreRatedCount[a->genre];
        ++stats->moodRatedCount[a->mood];
    }
    for (i = 0; i < GENRE_COUNT; ++i)
        if (stats->genreRatedCount[i]) stats->genreAverage[i] /= stats->genreRatedCount[i];
    for (i = 0; i < MOOD_COUNT; ++i)
        if (stats->moodRatedCount[i]) stats->moodAverage[i] /= stats->moodRatedCount[i];
}
