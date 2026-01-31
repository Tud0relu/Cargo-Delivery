#pragma once

#include <array>

#include <glm/vec3.hpp>

namespace tema2egc_constants
{
    constexpr float kGroundScale = 70.0f;
    constexpr float kGroundThickness = 0.2f;
    constexpr float kCommandTimeLimit = 60.0f;
    constexpr float kCommandTimeWarning = 10.0f;
    constexpr float kResourceRespawnTime = 5.0f;
    constexpr float kDeliveryPauseSeconds = 2.5f;
    constexpr size_t kCommandSize = 5;
    constexpr float kTrackThickness = 3.0f;
    constexpr float kTrackHeight = 0.6f;

    const glm::vec3 kGroundColor(0.31f, 0.73f, 0.48f);
    const glm::vec3 kRiverColor(0.29f, 0.58f, 0.94f);
    const glm::vec3 kRailColor(0.25f, 0.25f, 0.30f);
    const glm::vec3 kRiverBaseColor(0.05f, 0.05f, 0.05f);
    const glm::vec3 kMountainColor(0.56f, 0.35f, 0.21f);
    const glm::vec3 kLocomotiveColor(0.06f, 0.35f, 0.72f);
    const glm::vec3 kWagonColor(0.15f, 0.82f, 0.44f);
    const glm::vec3 kWheelColor(0.85f, 0.20f, 0.12f);
    const glm::vec3 kCentralBaseColor(0.18f, 0.63f, 0.92f);
    const glm::vec3 kCentralAlertColor(0.85f, 0.15f, 0.15f);
    const std::array<glm::vec3, 3> kStationColors = {
        glm::vec3(0.96f, 0.25f, 0.11f),
        glm::vec3(0.18f, 0.63f, 0.92f),
        glm::vec3(0.93f, 0.78f, 0.24f)
    };
    constexpr size_t kStationColorCount = kStationColors.size();
    const glm::vec3 kRiverTrackColor(0.45f, 0.35f, 0.25f);
    const glm::vec3 kMountainTrackColor(0.50f, 0.35f, 0.20f);
    const glm::vec3 kBridgePlankColor1(0.55f, 0.40f, 0.25f);
    const glm::vec3 kBridgePlankColor2(0.40f, 0.30f, 0.18f);
    const glm::vec3 kTunnelWallColor(0.35f, 0.35f, 0.38f);
    const std::array<glm::vec3, 3> kResourceColors = {
        glm::vec3(0.72f, 0.3f, 0.18f),
        glm::vec3(0.95f, 0.76f, 0.33f),
        glm::vec3(0.4f, 0.4f, 0.5f)
    };
}
