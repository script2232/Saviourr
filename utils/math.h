#pragma once
#include <cmath>
#include <cstdint>

namespace Math {
    constexpr float PI = 3.14159265358979323846f;
    constexpr float DEG2RAD = PI / 180.f;
    constexpr float RAD2DEG = 180.f / PI;
}

struct Vec2 {
    float x = 0.f, y = 0.f;

    Vec2() = default;
    Vec2(float x, float y) : x(x), y(y) {}

    Vec2 operator+(const Vec2& o) const { return { x + o.x, y + o.y }; }
    Vec2 operator-(const Vec2& o) const { return { x - o.x, y - o.y }; }
    Vec2 operator*(float s) const { return { x * s, y * s }; }
    Vec2 operator/(float s) const { return { x / s, y / s }; }

    float Length() const { return sqrtf(x * x + y * y); }
    float DistanceTo(const Vec2& o) const { return (*this - o).Length(); }
    Vec2 Normalized() const {
        float len = Length();
        return len > 0.f ? Vec2{ x / len, y / len } : Vec2{};
    }
};

struct Vec3 {
    float x = 0.f, y = 0.f, z = 0.f;

    Vec3() = default;
    Vec3(float x, float y, float z) : x(x), y(y), z(z) {}

    Vec3 operator+(const Vec3& o) const { return { x + o.x, y + o.y, z + o.z }; }
    Vec3 operator-(const Vec3& o) const { return { x - o.x, y - o.y, z - o.z }; }
    Vec3 operator*(float s) const { return { x * s, y * s, z * s }; }
    Vec3 operator/(float s) const { return { x / s, y / s, z / s }; }

    float Length() const { return sqrtf(x * x + y * y + z * z); }
    float DistanceTo(const Vec3& o) const { return (*this - o).Length(); }
    float Dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }

    Vec3 Cross(const Vec3& o) const {
        return {
            y * o.z - z * o.y,
            z * o.x - x * o.z,
            x * o.y - y * o.x
        };
    }

    Vec3 Normalized() const {
        float len = Length();
        return len > 0.f ? Vec3{ x / len, y / len, z / len } : Vec3{};
    }

    Vec3 Lerp(const Vec3& target, float t) const {
        return *this + (target - *this) * t;
    }
};

struct Vec4 {
    float x = 0.f, y = 0.f, z = 0.f, w = 0.f;

    Vec4() = default;
    Vec4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}
};

struct Matrix4x4 {
    float m[4][4] = {};

    static Matrix4x4 Identity() {
        Matrix4x4 r;
        r.m[0][0] = 1.f; r.m[1][1] = 1.f; r.m[2][2] = 1.f; r.m[3][3] = 1.f;
        return r;
    }

    Matrix4x4 operator*(const Matrix4x4& o) const {
        Matrix4x4 r;
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++) {
                r.m[i][j] = 0.f;
                for (int k = 0; k < 4; k++)
                    r.m[i][j] += m[i][k] * o.m[k][j];
            }
        return r;
    }

    Vec4 Transform(const Vec4& v) const {
        return {
            m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z + m[0][3] * v.w,
            m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z + m[1][3] * v.w,
            m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z + m[2][3] * v.w,
            m[3][0] * v.x + m[3][1] * v.y + m[3][2] * v.z + m[3][3] * v.w
        };
    }

    Matrix4x4 Transpose() const {
        Matrix4x4 r;
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++)
                r.m[i][j] = m[j][i];
        return r;
    }
};

struct Matrix3x3 {
    float m[3][3] = {};

    static Matrix3x3 Identity() {
        Matrix3x3 r;
        r.m[0][0] = 1.f; r.m[1][1] = 1.f; r.m[2][2] = 1.f;
        return r;
    }

    static Matrix3x3 FromEuler(float pitch, float yaw, float roll) {
        float cp = cosf(pitch * Math::DEG2RAD);
        float sp = sinf(pitch * Math::DEG2RAD);
        float cy = cosf(yaw * Math::DEG2RAD);
        float sy = sinf(yaw * Math::DEG2RAD);
        float cr = cosf(roll * Math::DEG2RAD);
        float sr = sinf(roll * Math::DEG2RAD);

        Matrix3x3 r;
        r.m[0][0] = cy * cr + sy * sp * sr;
        r.m[0][1] = -cy * sr + sy * sp * cr;
        r.m[0][2] = sy * cp;
        r.m[1][0] = cp * sr;
        r.m[1][1] = cp * cr;
        r.m[1][2] = -sp;
        r.m[2][0] = -sy * cr + cy * sp * sr;
        r.m[2][1] = sy * sr + cy * sp * cr;
        r.m[2][2] = cy * cp;
        return r;
    }

    void ToEuler(float& pitch, float& yaw, float& roll) const {
        pitch = asinf(-m[1][2]) * Math::RAD2DEG;
        if (fabsf(m[1][2]) < 0.9999f) {
            yaw = atan2f(m[0][2], m[2][2]) * Math::RAD2DEG;
            roll = atan2f(m[1][0], m[1][1]) * Math::RAD2DEG;
        } else {
            yaw = atan2f(-m[2][0], m[0][0]) * Math::RAD2DEG;
            roll = 0.f;
        }
    }
};

struct WorldToScreenResult {
    Vec2 screen;
    bool visible;
};

namespace Math {
    inline float Clamp(float val, float lo, float hi) {
        return val < lo ? lo : (val > hi ? hi : val);
    }

    inline float Lerp(float a, float b, float t) {
        return a + (b - a) * Clamp(t, 0.f, 1.f);
    }

    WorldToScreenResult WorldToScreen(const Vec3& world, const Matrix4x4& viewProj, const Vec2& screenSize);

    Vec3 AngleToDirection(float pitch, float yaw);
    void DirectionToAngles(const Vec3& dir, float& pitch, float& yaw);
    float AngleDifference(float a, float b);
    Vec3 SmoothAngle(const Vec3& current, const Vec3& target, float smoothFactor);
}
