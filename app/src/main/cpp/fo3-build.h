#pragma once
// Match applicationIdSuffix in app/build.gradle. /data/data resolves for the
// current Android user. Development builds retain their existing paths.
#ifdef FQ_PLAYTEST
#define FQ_PRIVATE_ROOT "/data/data/com.falloutquest.app.playtest"
inline constexpr bool FqDebugMenu=false;
#else
#define FQ_PRIVATE_ROOT "/data/user/0/com.falloutquest.app"
inline constexpr bool FqDebugMenu=true;
#endif
