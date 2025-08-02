#include "time.h"

#include "SDL3/SDL_time.h"
#include "SDL3/SDL_timer.h"

namespace Tabby {

double Time::GetTime()
{
    SDL_Time ticks = 0;
    if (!SDL_GetCurrentTime(&ticks)) {
        TB_CORE_ERROR("Failed to get current time ({})", SDL_GetError());
        return 0;
    }

    return SDL_NS_TO_SECONDS((double)ticks);
}

int64_t Time::GetTimeNS()
{
    SDL_Time ticks = 0;
    if (!SDL_GetCurrentTime(&ticks)) {
        TB_CORE_ERROR("Failed to get current time ({})", SDL_GetError());
        return 0;
    }

    return ticks;
}

double last_frame_time = Time::GetTime();

void Time::FrameStart()
{
    m_DeltaTime = GetTime() - last_frame_time;
    last_frame_time = GetTime();
}

}
