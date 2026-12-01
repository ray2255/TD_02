#pragma once
#include "Vector2.h"
#include <cmath>

constexpr float kRoomWidth = 2400.0f;  // 房间宽度，之后按地图调整

inline Vector2 WorldToScreen(Vector2 worldPos, Vector2 camera)
{
    return { worldPos.x - camera.x, worldPos.y - camera.y };
}

inline void UpdateCamera(Vector2& camera, Vector2 playerCenter)
{
    constexpr float kScreenWidth = 1280.0f;
    constexpr float kFollowLeft = 500.0f;
    constexpr float kFollowRight = 780.0f;
    constexpr float kFollowSpeed = 0.12f;

    const float screenX = playerCenter.x - camera.x;
    float targetX = camera.x;

    if (screenX > kFollowRight)
    {
        targetX = playerCenter.x - kFollowRight;
    }
    else if (screenX < kFollowLeft)
    {
        targetX = playerCenter.x - kFollowLeft;
    }

    // 镜头最多移动到房间右边缘
    const float maxCameraX = std::fmax(0.0f, kRoomWidth - kScreenWidth);
    targetX = std::fmax(0.0f, std::fmin(targetX, maxCameraX));

    camera.x += (targetX - camera.x) * kFollowSpeed;
    camera.y = 0.0f;
}
