#include "networking.h"

#include <steam/steamnetworkingsockets.h>
#include <steam/isteamnetworkingutils.h>

namespace Tabby {

namespace Networking {

    SteamNetworkingMicroseconds g_logTimeZero;
    bool s_IsInitialized = false;

    static void DebugOutput(ESteamNetworkingSocketsDebugOutputType eType, const char* psz_msg)
    {
        SteamNetworkingMicroseconds time = SteamNetworkingUtils()->GetLocalTimestamp() - g_logTimeZero;
        TB_TRACE("{} - {}", time * 1e-6, psz_msg);
        if (eType == k_ESteamNetworkingSocketsDebugOutputType_Bug) {
            TB_CORE_VERIFY(false);
        }
    }

    void Init()
    {
        if (s_IsInitialized)
            return;
#ifdef STEAMNETWORKINGSOCKETS_OPENSOURCE
        SteamDatagramErrMsg err_msg;
        if (!GameNetworkingSockets_Init(nullptr, err_msg)) {
            TB_CORE_ERROR("(SteamNetworkingSockets) {}", err_msg);
            TB_CORE_ASSERT(false);
        }
#else
        TB_CORE_ASSERT(false);
#endif

        g_logTimeZero = SteamNetworkingUtils()->GetLocalTimestamp();

        SteamNetworkingUtils()->SetDebugOutputFunction(k_ESteamNetworkingSocketsDebugOutputType_Msg, DebugOutput);
    }

    void Shutdown()
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(500));

#ifdef STEAMNETWORKINGSOCKETS_OPENSOURCE
        if (s_IsInitialized)
            GameNetworkingSockets_Kill();
#else
        TB_CORE_ASSERT(false);
#endif
    }
}

}
