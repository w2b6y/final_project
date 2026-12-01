#ifndef CONFIG_H
#define CONFIG_H

#include "common.h"

int loadConfig(const char *filename, double *genreWeight, double *moodWeight);
int saveConfig(const char *filename, double genreWeight, double moodWeight);
void modifyConfig(double *genreWeight, double *moodWeight);

#endif
