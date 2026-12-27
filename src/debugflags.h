// The dev/test switches read every frame, looked up once (getenv is slow
// in the hot loops on the console)
#pragma once

#include <cstdlib>

inline bool rl_trace() { static const bool on = getenv("RL_DEBUG_TRACE") != nullptr; return on; }
inline bool rl_hits() { static const bool on = getenv("RL_DEBUG_HITS") != nullptr; return on; }

/* The scripted scenes (DevScript.cpp): the computer build, or a console test
 * build made with -DRL_DEV_SCRIPT=1 (build/3ds-dev, see build_3ds.sh) */
#ifndef RL_DEV_SCRIPT
#if defined(__3DS__) || defined(MIYOO)
#define RL_DEV_SCRIPT 0
#else
#define RL_DEV_SCRIPT 1
#endif
#endif
