#include "lab_m1/Tema2/Tema2.h"

#include "lab_m1/Tema2/Constants.h"

#include <array>

using namespace std;
using namespace tema2egc_constants;

namespace
{
    struct Aabb
    {
        glm::vec3 min;
        glm::vec3 max;
    };

    Aabb MakeAabb(const glm::vec3 &center, const glm::vec3 &halfExtents)
    {
        return { center - halfExtents, center + halfExtents };
    }

    bool Overlaps(const Aabb &a, const Aabb &b)
    {
        return (a.min.x <= b.max.x && a.max.x >= b.min.x) &&
               (a.min.y <= b.max.y && a.max.y >= b.min.y) &&
               (a.min.z <= b.max.z && a.max.z >= b.min.z);
    }
}

void m1::TerenEGC::BuildResourceStations(const array<size_t, 3> &stationNodes,
                                         const array<glm::vec3, 3> &stationOffsets,
                                         const array<glm::vec3, 3> &stationSymbolOffsets)
{
    resourceStations.clear();
    const array<string, 3> stationNames = { "Brick", "Wood", "Iron" };
    const array<ResourceType, 3> stationTypes = {
        ResourceType::Brick,
        ResourceType::Wood,
        ResourceType::Iron
    };

    for (size_t index = 0; index < stationNodes.size(); ++index) {
        size_t nodeIndex = stationNodes[index];
        glm::vec3 color = kStationColors[index % kStationColorCount];
        resourceStations.emplace_back(nodeIndex,
                                      color,
                                      stationNames[index],
                                      stationTypes[index],
                                      stationOffsets[index],
                                      stationSymbolOffsets[index]);
    }
}

void m1::TerenEGC::DrawStations()
{
    DrawCentralStation();
    DrawResourceStations();
}

void m1::TerenEGC::DrawCentralStation()
{
    glm::vec3 stationPos = railNodes[centralNodeIndex].position + centralStationOffset;
    glm::mat4 model = BuildInstanceTransform(stationPos + glm::vec3(0.0f, 2.0f, 0.0f), 8.0f, 4.0f, 8.0f, 0.0f);
    Shader *colorShader = shaders.at("Color");
    RenderColoredMesh(meshes.at("station_central"), colorShader, model, centralStationColor);
}

void m1::TerenEGC::DrawResourceStations()
{
    Shader *colorShader = shaders.at("Color");
    const array<const char *, 3> meshNames = { "station_red", "station_blue", "station_yellow" };
    for (size_t index = 0; index < resourceStations.size(); ++index) {
        const ResourceStation &station = resourceStations[index];
        glm::vec3 position = railNodes[station.nodeIndex].position + station.offset;
        glm::mat4 model = BuildInstanceTransform(position + glm::vec3(0.0f, 1.5f, 0.0f),
                                                 5.0f, 3.0f, 5.0f, 0.0f);
        glm::vec3 drawColor = station.available ? station.color : glm::vec3(0.4f);
        RenderColoredMesh(meshes.at(meshNames[index % meshNames.size()]), colorShader, model, drawColor);
        if (!station.available) {
            continue;
        }

        glm::vec3 symbolColor = kResourceColors[static_cast<size_t>(station.type)];

        glm::vec3 symbolPos = position + station.symbolOffset;
        glm::mat4 symbolModel = BuildInstanceTransform(symbolPos, 1.2f, 1.2f, 1.2f, 0.0f);
        RenderColoredMesh(meshes.at("resource_symbol"), colorShader, symbolModel, symbolColor);
    }
}

void m1::TerenEGC::UpdateResources(float deltaTimeSeconds)
{
    for (auto &station : resourceStations) {
        if (!station.available) {
            station.regenTimer -= deltaTimeSeconds;
            if (station.regenTimer <= 0.0f) {
                station.available = true;
                station.regenTimer = 0.0f;
            }
        }
    }
}

void m1::TerenEGC::ProcessNodeArrival(size_t nodeIndex)
{
    if (nodeIndex == centralNodeIndex && commandComplete && !commandFailed) {
        ++commandsDelivered;
        commandStatusText = "Order delivered!";
        deliveryPauseActive = true;
        deliveryPauseTimer = kDeliveryPauseSeconds;
        commandActive = false;
        train.SetSpeed(0.0f);
        return;
    }

    for (size_t index = 0; index < resourceStations.size(); ++index) {
        ResourceStation &station = resourceStations[index];
        if (station.nodeIndex != nodeIndex) {
            continue;
        }

        TryCollectStation(index);
        return;
    }
}

bool m1::TerenEGC::TryCollectStation(size_t stationIndex)
{
    if (!commandActive || commandFailed || commandComplete) {
        return false;
    }

    if (currentCommandIndex >= activeCommand.size()) {
        return false;
    }

    ResourceStation &station = resourceStations[stationIndex];
    if (!station.available) {
        commandStatusText = "Resource regenerating, wait a moment.";
        return false;
    }

    size_t targetStation = activeCommand[currentCommandIndex].stationIndex;
    if (stationIndex != targetStation) {
        const ResourceStation &needed = resourceStations[targetStation];
        commandStatusText = "Need " + needed.name + " next.";
        return false;
    }

    station.available = false;
    station.regenTimer = resourceRespawnTime;
    activeCommand[currentCommandIndex].collected = true;
    currentCommandIndex++;

    if (currentCommandIndex >= activeCommand.size()) {
        commandComplete = true;
        commandStatusText = "All resources loaded. Return to central!";
    } else {
        const ResourceStation &next = resourceStations[activeCommand[currentCommandIndex].stationIndex];
        commandStatusText = "Next resource: " + next.name;
    }

    return true;
}

void m1::TerenEGC::CheckStationProximity()
{
    if (!commandActive || commandFailed || commandComplete || activeCommand.empty()) {
        return;
    }

    if (currentCommandIndex >= activeCommand.size()) {
        return;
    }

    const float wheelScale = 0.45f;
    const float wheelRadius = 0.5f * wheelScale;
    const float wheelCenterY = kTrackHeight + wheelRadius;
    const float baseBottomY = wheelCenterY + wheelRadius;
    const float baseHeight = 0.35f;
    const float cabinHeight = 4.0f;
    const float trainCenterY = baseBottomY + (baseHeight + cabinHeight) * 0.5f;
    const float trainHalfXZ = 6.6f;
    const float trainHalfY = (baseHeight + cabinHeight) * 0.5f + 0.4f;
    glm::vec3 trainCenter = train.GetPosition() + glm::vec3(0.0f, trainCenterY, 0.0f);
    Aabb trainBox = MakeAabb(trainCenter, glm::vec3(trainHalfXZ, trainHalfY, trainHalfXZ));

    glm::vec3 centralPos = railNodes[centralNodeIndex].position + centralStationOffset;
    glm::vec3 centralCenter = centralPos + glm::vec3(0.0f, 2.0f, 0.0f);
    Aabb centralBox = MakeAabb(centralCenter, glm::vec3(4.0f, 2.0f, 4.0f));
    if (Overlaps(trainBox, centralBox)) {
        ProcessNodeArrival(centralNodeIndex);
    }

    for (size_t index = 0; index < resourceStations.size(); ++index) {
        const ResourceStation &station = resourceStations[index];
        if (!station.available) {
            continue;
        }
        glm::vec3 stationPos = railNodes[station.nodeIndex].position + station.offset;
        glm::vec3 stationCenter = stationPos + glm::vec3(0.0f, 1.5f, 0.0f);
        Aabb stationBox = MakeAabb(stationCenter, glm::vec3(2.5f, 1.5f, 2.5f));
        if (Overlaps(trainBox, stationBox)) {
            TryCollectStation(index);
        }
    }
}

void m1::TerenEGC::ResetResourceStations()
{
    for (auto &station : resourceStations) {
        station.available = true;
        station.regenTimer = 0.0f;
    }
}

void m1::TerenEGC::UpdateCentralStationColor()
{
    if (!commandActive || commandFailed) {
        centralStationColor = centralStationAlertColor;
        return;
    }

    float ratio = (commandTimeLimit > 0.0f) ? (commandTimer / commandTimeLimit) : 0.0f;
    centralStationColor = glm::mix(centralStationAlertColor, centralStationBaseColor, ratio);
}

bool m1::TerenEGC::IsStationNextResource(size_t index) const
{
    if (!commandActive || commandFailed || commandComplete || activeCommand.empty()) {
        return false;
    }

    if (currentCommandIndex >= activeCommand.size()) {
        return false;
    }

    return activeCommand[currentCommandIndex].stationIndex == index;
}
