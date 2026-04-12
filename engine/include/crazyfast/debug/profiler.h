#pragma once

#if defined(TRACY_ENABLE)
#include <tracy/Tracy.hpp>

#define CF_PROFILE_FRAME() FrameMark
#define CF_PROFILE_SCOPE() ZoneScoped
#define CF_PROFILE_SCOPE_N(name) ZoneScopedN(name)

#else

#define CF_PROFILE_FRAME() ((void)0)
#define CF_PROFILE_SCOPE() ((void)0)
#define CF_PROFILE_SCOPE_N(name) ((void)0)

#endif
