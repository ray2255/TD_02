#pragma once
#include "Vector2.h"
#include <cmath>

constexpr float kRoomWidth = 2400.0f;
// 地上にいるときのカメラの高さ
constexpr float kGroundCameraY = -250.0f;

inline Vector2 WorldToScreen(Vector2 worldPos, Vector2 camera)
{
    return { worldPos.x - camera.x, worldPos.y - camera.y };
}

inline void UpdateCamera(Vector2& camera, Vector2 playerCenter)
{
    constexpr float kScreenWidth = 1920.0f;
    constexpr float kFollowLeft = 750.0f;
    constexpr float kFollowRight = 1170.0f;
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


    const float maxCameraX = std::fmax(0.0f, kRoomWidth - kScreenWidth);
    targetX = std::fmax(0.0f, std::fmin(targetX, maxCameraX));

    camera.x += (targetX - camera.x) * kFollowSpeed;
    // 地上では画面下側に余白を取り、高く跳んだときは上へ追従する
    constexpr float kGroundPlayerCenterY = 570.0f;
    constexpr float kFollowBottom = kGroundPlayerCenterY - kGroundCameraY;
    constexpr float kFollowTop = kFollowBottom - 100.0f;

    const float screenY = playerCenter.y - camera.y;
    float targetY = camera.y;

    if (screenY < kFollowTop)
    {
        targetY = playerCenter.y - kFollowTop;
    }
    else if (screenY > kFollowBottom)
    {
        targetY = playerCenter.y - kFollowBottom;
    }

    targetY = std::fmin(targetY, kGroundCameraY);
    camera.y += (targetY - camera.y) * kFollowSpeed;
}
