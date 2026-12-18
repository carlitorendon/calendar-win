// App version, shared by calendar.cpp and calendar.rc (so it must stay plain preprocessor that rc.exe understands).
// build.cmd generates build\version_gen.h from the git tag (or APP_VERSION) and defines APP_HAVE_VERSION_GEN;
// other builds, such as the unit tests, fall back to the dev version below.
#pragma once

#ifdef APP_HAVE_VERSION_GEN
#include "version_gen.h"
#endif

#ifndef APP_VERSION
#define APP_VERSION "0.0.0-dev" // display text, e.g. "1.2.3" or "1.2.3-4-gabc1234"
#endif
#ifndef APP_VERSION_NUM
#define APP_VERSION_NUM 0,0,0,0 // numeric major,minor,patch,0 for VERSIONINFO
#endif

#define APP_WIDEN2(x) L##x
#define APP_WIDEN(x) APP_WIDEN2(x)
