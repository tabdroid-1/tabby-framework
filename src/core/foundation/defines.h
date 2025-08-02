#pragma once

#include <memory>

#ifdef _WIN32
/* Windows x64/x86 */
#    ifdef _WIN64
/* Windows x64  */
#        define TB_PLATFORM_WINDOWS
#    else
/* Windows x86 */
#        define TB_PLATFORM_WINDOWS
#    endif
#elif defined(__APPLE__) || defined(__MACH__)
#    include <TargetConditionals.h>
/* TARGET_OS_MAC exists on all the platforms
 * so we must check all of them (in this order)
 * to ensure that we're running on MAC
 * and not some other Apple platform */
#    if TARGET_IPHONE_SIMULATOR
#        define TB_PLATFORM_IOS
#        error "IOS simulator is not supported!"
#    elif TARGET_OS_IPHONE
#        define TB_PLATFORM_IOS
#        error "IOS is not supported!"
#    elif TARGET_OS_MAC
#        define TB_PLATFORM_MACOS
#    else
#        error "Unknown Apple platform!"
#    endif
/* We also have to check __ANDROID__ before __linux__
 * since android is based on the linux kernel
 * it has __linux__ defined */
#elif defined(__ANDROID__)
#    define TB_PLATFORM_ANDROID
#elif defined(__linux__)
#    define TB_PLATFORM_LINUX
#elif defined(__EMSCRIPTEN__)
#    define TB_PLATFORM_WEB
#else
/* Unknown compiler/platform */
#    error "Unknown platform!"
#endif // End of platform detection

#if defined(__x86_64__) || defined(_M_X64)
#    define TB_CPU_X86_64
#elif defined(__i386__) || defined(_M_IX86)
#    define TB_CPU_X86_32
#elif defined(__aarch64__) || defined(_M_ARM64)
#    define TB_CPU_ARM64
#elif defined(__arm__) || defined(_M_ARM)
#    define TB_CPU_ARM32
#elif defined(__EMSCRIPTEN__)
#    define TB_CPU_WASM
#else
// #    error Unknown CPU architexture
#    warning Unknown CPU architexture
#    define TB_CPU_UNKNOWN
#endif

#if defined(TB_PLATFORM_WINDOWS)
#    define TB_DEBUGBREAK() __debugbreak()
#elif defined(TB_PLATFORM_LINUX)
#    include <signal.h>
#    define TB_DEBUGBREAK() raise(SIGTRAP)
#elif defined(TB_PLATFORM_MACOS)
#    include <signal.h>
#    define TB_DEBUGBREAK() raise(SIGTRAP)
#elif defined(TB_PLATFORM_ANDROID)
#    define TB_DEBUGBREAK() __builtin_trap()
#elif defined(TB_PLATFORM_WEB)
#    include <emscripten.h>
#    define TB_DEBUGBREAK() emscripten_force_exit(1)
// #define TB_DEBUGBREAK() emscripten_debugger()
#else
#    error "Platform doesn't support debugbreak yet!"
#endif

#ifdef TB_DEBUG
#    define TB_ENABLE_ASSERTS
#endif

#define TB_ENABLE_VERIFY

#define TB_EXPAND_MACRO(x) x
#define TB_STRINGIFY_MACRO(x) #x

#define BIT(x) (1 << x)

#define TB_BIND_EVENT_FN(fn) [this](auto&&... args) -> decltype(auto) { return this->fn(std::forward<decltype(args)>(args)...); }

#define TB_CORE_VERIFY(expression)                                           \
    do {                                                                     \
        if (!(expression)) {                                                 \
            TB_CORE_ERROR("Assertion failed: {0}({1})", __FILE__, __LINE__); \
            TB_DEBUGBREAK();                                                 \
        }                                                                    \
    } while (false)

#define TB_CORE_VERIFY_TAGGED(expression, ...)      \
    do {                                            \
        if (!(expression)) {                        \
            TB_CORE_ERROR(                          \
                "Assertion failed: {0}({1}) | {2}", \
                __FILE__,                           \
                __LINE__,                           \
                __VA_ARGS__);                       \
            TB_DEBUGBREAK();                        \
        }                                           \
    } while (false)

#ifdef TB_ENABLE_ASSERTS

#    define TB_CORE_ASSERT(expression)                                           \
        do {                                                                     \
            if (!(expression)) {                                                 \
                TB_CORE_ERROR("Assertion failed: {0}({1})", __FILE__, __LINE__); \
                TB_DEBUGBREAK();                                                 \
            }                                                                    \
        } while (false)

#    define TB_CORE_ASSERT_TAGGED(expression, ...)      \
        do {                                            \
            if (!(expression)) {                        \
                TB_CORE_ERROR(                          \
                    "Assertion failed: {0}({1}) | {2}", \
                    __FILE__,                           \
                    __LINE__,                           \
                    __VA_ARGS__);                       \
                TB_DEBUGBREAK();                        \
            }                                           \
        } while (false)

#else
#    define TB_CORE_ASSERT(expression)
#    define TB_CORE_ASSERT_TAGGED(expression, ...)
#endif

namespace Tabby {

template <typename T>
using Scope = std::unique_ptr<T>;
template <typename T, typename... Args>
constexpr Scope<T> CreateScope(Args&&... args)
{
    return std::make_unique<T>(std::forward<Args>(args)...);
}

template <typename T>
using Shared = std::shared_ptr<T>;
template <typename T, typename... Args>
constexpr Shared<T> CreateShared(Args&&... args)
{
    return std::make_shared<T>(std::forward<Args>(args)...);
}

template <typename T1, typename T2>
Shared<T1> ShareAs(Shared<T2>& ptr)
{
    return std::static_pointer_cast<T1>(ptr);
};

template <typename T1, typename T2>
Shared<T1> ShareAs(const Shared<T2>& ptr)
{
    return std::static_pointer_cast<T1>(ptr);
};

typedef enum ApplicationResult {
    TABBY_APPLICATION_CONTINUE, /**< Value that requests that the app continue from the main callbacks. */
    TABBY_APPLICATION_SUCCESS, /**< Value that requests termination with success from the main callbacks. */
    TABBY_APPLICATION_FAILURE /**< Value that requests termination with error from the main callbacks. */
} ApplicationResult;

typedef enum LaunchOptionsFlags {
    TABBY_LAUNCH_OPTION_X11 = BIT(0), // Launch using X11
    TABBY_LAUNCH_OPTION_IMGUI = BIT(1), // Enables ImGui renderer
    TABBY_LAUNCH_OPTION_DEBUG_PROFILER = BIT(2), // Enables tracy profiler
    TABBY_LAUNCH_OPTION_SCREEN_ORIENTATION_LANDSCAPE = BIT(3),
    TABBY_LAUNCH_OPTION_SCREEN_ORIENTATION_LANDSCAPE_FLIPPED = BIT(4),
    TABBY_LAUNCH_OPTION_SCREEN_ORIENTATION_PORTRAIT = BIT(5),
    TABBY_LAUNCH_OPTION_SCREEN_ORIENTATION_PORTRAIT_FLIPPED = BIT(6),
    TABBY_LAUNCH_OPTION_SCREEN_ORIENTATION_ALL = 0 | BIT(3) | BIT(4) | BIT(5) | BIT(6), // All screen rotations are allowed
} LaunchOptionsFlags;

}

#include "core/app/log.h"
