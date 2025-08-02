#pragma once

#include "types.h"

namespace Tabby {

namespace Math {
    const float PI = 3.14159265358979323846f;
    const float DEG2RAD = (PI / 180.0f);
    const float RAD2DEG = (180.0f / PI);
    const float EPSILON = 0.000001f;

    inline float Abs(float f)
    {
        if (f > 0)
            return f;
        else
            return f * -1;
    }

    inline float Min(float a, float b)
    {
        if (a < b)
            return a;
        else
            return b;
    }

    inline float Max(float a, float b)
    {
        if (a > b)
            return a;
        else
            return b;
    }

    inline float Sign(float f)
    {
        if (f >= 0)
            return 1;
        else
            return -1;
    }

    inline float Cross(const Vector2& a, const Vector2& b)
    {
        return a.x * b.y - a.y * b.x;
    }

    inline Vector3 Cross(const Vector3& a, const Vector3& b)
    {
        return Vector3 {
            a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x
        };
    }

    inline float Dot(const Vector2& a, const Vector2& b)
    {
        return a.x * b.x + a.y * b.y;
    }

    inline float Dot(const Vector3& a, const Vector3& b)
    {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    inline float Dot(const Vector4& a, const Vector4& b)
    {
        return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    }

    inline void Normalize(Vector2& v)
    {
        float len = std::sqrt(v.x * v.x + v.y * v.y);

        if (len > EPSILON) {
            float invLen = 1.0f / len;
            v.x *= invLen;
            v.y *= invLen;
        }
    }

    inline void Normalize(Vector3& v)
    {
        float len = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);

        if (len > EPSILON) {
            float invLen = 1.0f / len;
            v.x *= invLen;
            v.y *= invLen;
            v.z *= invLen;
        }
    }

    inline void Normalize(Vector4& v)
    {
        float len = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);

        if (len > EPSILON) {
            float invLen = 1.0f / len;
            v.x *= invLen;
            v.y *= invLen;
            v.z *= invLen;
            v.w *= invLen;
        }
    }

    inline float MoveTowards(float current, float target, float delta)
    {
        if (Abs(target - current) <= delta)
            return target;

        return current + (Math::Sign(target - current) * delta);
    }

    // from https://github.com/chmike/fpsqrt/blob/master/fpsqrt.c
    inline int32_t Sqrt(int32_t value)
    {
        uint32_t b = 1 << 30, q = 0, r = value;
        while (b > r)
            b >>= 2;
        while (b > 0) {
            uint32_t t = q + b;
            q >>= 1;
            if (r >= t) {
                r -= t;
                q += b;
            }
            b >>= 2;
        }
        return q;
    }

    // from https://github.com/chmike/fpsqrt/blob/master/fpsqrt.c
    inline int64_t Sqrt(int64_t value)
    {
        uint64_t b = ((uint64_t)1) << 62, q = 0, r = value;
        while (b > r)
            b >>= 2;
        while (b > 0) {
            uint64_t t = q + b;
            q >>= 1;
            if (r >= t) {
                r -= t;
                q += b;
            }
            b >>= 2;
        }
        return q;
    }

    // from https://github.com/chmike/fpsqrt/blob/master/fpsqrt.c
    // slightly modified
    inline float Sqrt(float value)
    {
        if (value < 0.0f) {
            TB_CORE_WARN("Invalid Math::Sqrt input '{}'", value);
            return NAN;
        }

        int32_t v = static_cast<int32_t>(value * 65536);

        uint32_t t, q, b, r;
        r = (int32_t)v;
        q = 0;
        b = 0x40000000UL;
        if (r < 0x40000200) {
            while (b != 0x40) {
                t = q + b;
                if (r >= t) {
                    r -= t;
                    q = t + b; // equivalent to q += 2*b
                }
                r <<= 1;
                b >>= 1;
            }
            q >>= 8;
        } else {
            while (b > 0x40) {
                t = q + b;
                if (r >= t) {
                    r -= t;
                    q = t + b; // equivalent to q += 2*b
                }
                if ((r & 0x80000000) != 0) {
                    q >>= 1;
                    b >>= 1;
                    r >>= 1;
                    while (b > 0x20) {
                        t = q + b;
                        if (r >= t) {
                            r -= t;
                            q = t + b;
                        }
                        r <<= 1;
                        b >>= 1;
                    }
                    q >>= 7;
                    break;
                }
                r <<= 1;
                b >>= 1;
            }
            q >>= 8;
        }

        float result = static_cast<float>(q) / 65536;

        return result;
    }

}

class Random {
public:
    static double Range(double start, double end);
};

}
