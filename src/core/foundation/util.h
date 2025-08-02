#pragma once

#include "../debug/profiling.h"
#include "types.h"
#include "math.h"

namespace Tabby {

namespace Utils {

    inline const std::string EvaluateDatetime()
    {
        std::string datetime;

        time_t t;
        struct tm* tt;
        time(&t);
        tt = localtime(&t);

        datetime += std::to_string(tt->tm_year + 1900);

        if (tt->tm_mon < 10)
            datetime += "0";

        datetime += std::to_string(tt->tm_mon + 1);

        if (tt->tm_mday < 10)
            datetime += "0";

        datetime += std::to_string(tt->tm_mday);

        if (tt->tm_hour < 10)
            datetime += "0";

        datetime += std::to_string(tt->tm_hour);

        if (tt->tm_min < 10)
            datetime += "0";

        datetime += std::to_string(tt->tm_min);

        return datetime;
    }

    // Thanks to https://github.com/SaschaWillems for this alignment function
    inline uint64_t Align(uint64_t original, uint64_t min_alignment)
    {
        size_t alignedSize = original;
        if (min_alignment > 0) {
            alignedSize = (alignedSize + min_alignment - 1) & ~(min_alignment - 1);
        }
        return alignedSize;
    }

    inline std::string FormatAllocationSize(uint64_t size)
    {
        if (size / 1'000'000'000 >= 1)
            return fmt::format("{:.4}(GiB)", (double)size / 1'000'000'000.0);
        else if (size / 1'000'000 >= 1)
            return fmt::format("{:.4}(MiB)", (double)size / 1'000'000.0);
        else if (size / 1'000 >= 1)
            return fmt::format("{:.4}(KiB)", (double)size / 1'000.0);
        else
            return fmt::format("{}(B)", size);
    }

    inline std::string GetFileExtention(const std::string& path)
    {
        size_t dot_pos = path.find_last_of('.');

        if (dot_pos != std::string::npos)
            return path.substr(dot_pos);
        else
            return "";
    }

    inline std::string GetFileName(const std::string& path)
    {
        const size_t found = path.find_last_of("/\\");
        return (found == std::string::npos) ? path : path.substr(found + 1);
    }

    inline std::string GetParentPath(const std::string& path)
    {
        const size_t found = path.find_last_of("/\\");
        return (found == std::string::npos) ? path : path.substr(0, found);
    }

    inline uint32_t ColorToHex(const RGBA8& color)
    {
        return (color.r << 24) | (color.g << 16) | (color.b << 8) | color.a;
    }

    inline uint32_t ComputeMipLevels(uint32_t image_width, uint32_t image_height, uint32_t image_depth = 1)
    {
        return static_cast<uint32_t>(floor(log2(std::max(image_width, std::max(image_height, image_depth)))) + 1);
    }

    // from boost
    inline auto Rotl(std::uint32_t x, std::uint32_t r) noexcept
    {
        return (x << r) | (x >> (32 - r));
    }

    inline void HashCombine(std::uint32_t& h1, std::uint32_t k1) noexcept
    {
        const std::uint32_t c1 = 0xcc9e2d51;
        const std::uint32_t c2 = 0x1b873593;

        k1 *= c1;
        k1 = Rotl(k1, 15);
        k1 *= c2;

        h1 ^= k1;
        h1 = Rotl(h1, 13);
        h1 = h1 * 5 + 0xe6546b64;
    }

    inline void HashCombine(std::uint64_t& h, std::uint64_t k) noexcept
    {
        const std::uint64_t m = 0xc6a4a7935bd1e995ULL;
        const int r = 47;

        k *= m;
        k ^= k >> r;
        k *= m;

        h ^= k;
        h *= m;

        // Completely arbitrary number, to prevent 0's
        // from hashing to 0.
        h += 0xe6546b64;
    }

    inline void DecomposeMatrix(const Matrix4& source, Vector3& translation, Vector3& rotation, Vector3& scale)
    {
        TB_PROFILE_SCOPE_NAME("Tabby::TransformComponent::ApplyTransform");

        // using namespace glm;
        using T = float;

        Matrix4 local_matrix(source);

        // Normalize the matrix.
        if (glm::epsilonEqual(local_matrix[3][3], static_cast<float>(0), glm::epsilon<T>()))
            return;

        // First, isolate perspective.  This is the messiest.
        if (glm::epsilonNotEqual(local_matrix[0][3], static_cast<T>(0), glm::epsilon<T>()) || glm::epsilonNotEqual(local_matrix[1][3], static_cast<T>(0), glm::epsilon<T>()) || glm::epsilonNotEqual(local_matrix[2][3], static_cast<T>(0), glm::epsilon<T>())) {
            // Clear the perspective partition
            local_matrix[0][3] = local_matrix[1][3] = local_matrix[2][3] = static_cast<T>(0);
            local_matrix[3][3] = static_cast<T>(1);
        }

        // Next take care of translation (easy).
        translation = Vector3(local_matrix[3]);
        local_matrix[3] = Vector4(0, 0, 0, local_matrix[3].w);

        Vector3 Row[3];

        // Now get scale and shear.
        for (glm::length_t i = 0; i < 3; ++i)
            for (glm::length_t j = 0; j < 3; ++j)
                Row[i][j] = local_matrix[i][j];

        // Compute X scale factor and normalize first row.
        scale.x = length(Row[0]);
        Row[0] = glm::detail::scale(Row[0], static_cast<T>(1));
        scale.y = length(Row[1]);
        Row[1] = glm::detail::scale(Row[1], static_cast<T>(1));
        scale.z = length(Row[2]);
        Row[2] = glm::detail::scale(Row[2], static_cast<T>(1));

        // At this point, the matrix (in rows[]) is orthonormal.
        // Check for a coordinate system flip.  If the determinant
        // is -1, then negate the matrix and the scaling factors.
#if 0
        		Pdum3 = cross(Row[1], Row[2]); // v3Cross(row[1], row[2], Pdum3);
        		if (dot(Row[0], Pdum3) < 0)
        		{
        			for (length_t i = 0; i < 3; i++)
        			{
        				scale[i] *= static_cast<T>(-1);
        				Row[i] *= static_cast<T>(-1);
        			}
        		}
#endif

        rotation.y = asin(-Row[0][2]);
        if (cos(rotation.y) != 0) {
            rotation.x = atan2(Row[1][2], Row[2][2]);
            rotation.z = atan2(Row[0][1], Row[0][0]);
        } else {
            rotation.x = atan2(-Row[2][0], Row[1][1]);
            rotation.z = 0;
        }

        rotation.x *= Math::RAD2DEG;
        rotation.y *= Math::RAD2DEG;
        rotation.z *= Math::RAD2DEG;
    };

    inline Matrix4 ComposeMatrix(const Vector3& translation, const Vector3& rotation, const Vector3& scale)
    {
        Matrix4 mat_rot = glm::toMat4(Quaternion(glm::radians(rotation)));
        return glm::translate(Matrix4(1.0f), translation) * mat_rot * glm::scale(Matrix4(1.0f), scale);
    }

    inline Matrix4 ComposeMatrix(const Vector3& translation, const Quaternion& rotation, const Vector3& scale)
    {
        return glm::translate(Matrix4(1.0f), translation) * glm::toMat4(rotation) * glm::scale(Matrix4(1.0f), scale);
    }
}

}
