/*
 * ======================================================================================================================
 *  features.h - Code Feature Definations
 * ======================================================================================================================
 */
#ifndef FEATURES_H
#define FEATURES_H

/* Override from the build with -DENABLE_WIFI=0, etc. */
#ifndef ENABLE_WIFI
#define ENABLE_WIFI      0
#endif

#ifndef ENABLE_LORAWAN
#define ENABLE_LORAWAN   1
#endif

#ifndef ENABLE_NOTECARD
#define ENABLE_NOTECARD  1
#endif

#ifndef ENABLE_EPD
#define ENABLE_EPD  1
#endif

#endif /* FEATURES_H */