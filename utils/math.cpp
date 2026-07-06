#include "math.h"

WorldToScreenResult Math::WorldToScreen(const Vec3& world, const Matrix4x4& viewProj, const Vec2& screenSize) {
    Vec4 clip = viewProj.Transform(Vec4{ world.x, world.y, world.z, 1.f });

    if (clip.w < 0.1f)
        return { {0.f, 0.f}, false };

    Vec3 ndc = { clip.x / clip.w, clip.y / clip.w, clip.z / clip.w };

    Vec2 screen = {
        (ndc.x + 1.f) * 0.5f * screenSize.x,
        (1.f - ndc.y) * 0.5f * screenSize.y
    };

    bool visible = ndc.z >= 0.f && ndc.z <= 1.f
        && screen.x >= 0.f && screen.x <= screenSize.x
        && screen.y >= 0.f && screen.y <= screenSize.y;

    return { screen, visible };
}

Vec3 Math::AngleToDirection(float pitch, float yaw) {
    float cp = cosf(pitch * DEG2RAD);
    float sp = sinf(pitch * DEG2RAD);
    float cy = cosf(yaw * DEG2RAD);
    float sy = sinf(yaw * DEG2RAD);
    return { cp * sy, sp, cp * cy };
}

void Math::DirectionToAngles(const Vec3& dir, float& pitch, float& yaw) {
    Vec3 n = dir.Normalized();
    pitch = asinf(n.y) * RAD2DEG;
    yaw = atan2f(n.x, n.z) * RAD2DEG;
}

float Math::AngleDifference(float a, float b) {
    float diff = b - a;
    while (diff > 180.f) diff -= 360.f;
    while (diff < -180.f) diff += 360.f;
    return diff;
}

Vec3 Math::SmoothAngle(const Vec3& current, const Vec3& target, float smoothFactor) {
    if (smoothFactor <= 0.f) return target;
    float dx = AngleDifference(current.x, target.x);
    float dy = AngleDifference(current.y, target.y);
    float dz = AngleDifference(current.z, target.z);
    float t = 1.f / smoothFactor;
    return {
        current.x + dx * t,
        current.y + dy * t,
        current.z + dz * t
    };
}
