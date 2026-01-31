#include "lab_m1/Tema2/Tema2.h"

#include "lab_m1/Tema2/Constants.h"

#include <algorithm>
#include <array>
#include <cmath>

using namespace std;
using namespace tema2egc_constants;

namespace
{
    struct RectBounds
    {
        float minX;
        float maxX;
        float minZ;
        float maxZ;
    };

    const RectBounds kMountainBounds = {-26.0f, -10.0f, 12.0f, 28.0f};
    const array<RectBounds, 3> kRiverBounds = {{
        { -2.5f, 2.5f, -28.0f, 18.5f },
        { -4.0f, 20.0f, 15.0f, 20.5f },
        { -24.0f, -4.0f, -13.5f, -9.5f }
    }};

    inline bool PointInBounds(const glm::vec3 &point, const RectBounds &bounds)
    {
        return point.x >= bounds.minX && point.x <= bounds.maxX &&
               point.z >= bounds.minZ && point.z <= bounds.maxZ;
    }

    m1::RailSurfaceType DetermineRegion(const glm::vec3 &point)
    {
        if (PointInBounds(point, kMountainBounds)) {
            return m1::RailSurfaceType::Mountain;
        }

        for (const RectBounds &bounds : kRiverBounds) {
            if (PointInBounds(point, bounds)) {
                return m1::RailSurfaceType::River;
            }
        }

        return m1::RailSurfaceType::Grass;
    }

    glm::vec3 GetTrackColor(m1::RailSurfaceType surface)
    {
        switch (surface) {
        case m1::RailSurfaceType::River:
            return kRiverTrackColor;
        case m1::RailSurfaceType::Mountain:
            return kMountainTrackColor;
        default:
            return kRailColor;
        }
    }

    float GetTrackHeight(m1::RailSurfaceType surface)
    {
        switch (surface) {
        case m1::RailSurfaceType::River:
        case m1::RailSurfaceType::Mountain:
        default:
            return kTrackHeight;
        }
    }

    float GetTrackThickness(m1::RailSurfaceType surface)
    {
        switch (surface) {
        case m1::RailSurfaceType::River:
            return kTrackThickness * 0.85f;
        case m1::RailSurfaceType::Mountain:
            return kTrackThickness * 1.2f;
        default:
            return kTrackThickness;
        }
    }
}

void m1::TerenEGC::BuildRailEdges()
{
    railEdges.clear();
    for (size_t index = 0; index < railNodes.size(); ++index) {
        for (size_t neighbor : railNodes[index].neighbors) {
            if (neighbor >= railNodes.size()) {
                continue;
            }
            size_t a = min(index, neighbor);
            size_t b = max(index, neighbor);

            bool exists = false;
            for (const RailSegment &segment : railEdges) {
                if (segment.a == a && segment.b == b) {
                    exists = true;
                    break;
                }
            }
            if (exists) {
                continue;
            }

            RailSegment segment;
            segment.a = a;
            segment.b = b;
            glm::vec3 center = (railNodes[a].position + railNodes[b].position) * 0.5f;
            segment.surface = DetermineRegion(center);
            railEdges.push_back(segment);
        }
    }
}

void m1::TerenEGC::DrawRailEdges() const
{
    if (railEdges.empty()) {
        return;
    }

    Shader *colorShader = shaders.at("Color");
    const float chunkLength = 1.5f;
    const float riverDeckWidth = kTrackThickness;
    const float bridgeSideWidth = riverDeckWidth * 0.15f;
    const float bridgeCenterWidth = riverDeckWidth * 0.48f;
    const float bridgeSideOffset = riverDeckWidth * 0.42f;

    auto renderRiverSegment = [&](const glm::vec3 &chunkStart,
                                  const glm::vec3 &chunkEnd,
                                  const glm::vec3 &forward,
                                  const glm::vec3 &right,
                                  float length) {
        glm::mat4 leftDeck = BuildTrackTransform(chunkStart,
                                                 chunkEnd,
                                                 bridgeSideWidth,
                                                 GetTrackHeight(RailSurfaceType::River),
                                                 -bridgeSideOffset);
        RenderColoredMesh(meshes.at("rail_cube"), colorShader, leftDeck, kRailColor);

        glm::mat4 centerDeck = BuildTrackTransform(chunkStart,
                                                   chunkEnd,
                                                   bridgeCenterWidth,
                                                   GetTrackHeight(RailSurfaceType::River));
        RenderColoredMesh(meshes.at("rail_cube"), colorShader, centerDeck, kRailColor);

        glm::mat4 rightDeck = BuildTrackTransform(chunkStart,
                                                  chunkEnd,
                                                  bridgeSideWidth,
                                                  GetTrackHeight(RailSurfaceType::River),
                                                  bridgeSideOffset);
        RenderColoredMesh(meshes.at("rail_cube"), colorShader, rightDeck, kRailColor);
        (void)right;
    };

    const float tunnelDeckWidth = kTrackThickness;
    const float tunnelSideWidth = tunnelDeckWidth * 0.2f;
    const float tunnelSideOffset = tunnelDeckWidth * 0.4f;

    auto renderTunnelSegment = [&](const glm::vec3 &chunkStart,
                                   const glm::vec3 &chunkEnd,
                                   const glm::vec3 &forward,
                                   const glm::vec3 &right,
                                   float length) {
        glm::mat4 leftRail = BuildTrackTransform(chunkStart,
                                                 chunkEnd,
                                                 tunnelSideWidth,
                                                 GetTrackHeight(RailSurfaceType::Mountain),
                                                 -tunnelSideOffset);
        RenderColoredMesh(meshes.at("rail_cube"), colorShader, leftRail, kRailColor);

        glm::mat4 rightRail = BuildTrackTransform(chunkStart,
                                                  chunkEnd,
                                                  tunnelSideWidth,
                                                  GetTrackHeight(RailSurfaceType::Mountain),
                                                  tunnelSideOffset);
        RenderColoredMesh(meshes.at("rail_cube"), colorShader, rightRail, kRailColor);

        const float spacing = 1.2f;
        const float crossbarWidth = 0.35f;
        const float crossbarHeight = kTrackHeight * 0.3f;
        const float crossbarLength = tunnelSideOffset * 2.0f + tunnelSideWidth * 0.5f;
        float pos = spacing * 0.5f;
        while (pos < length) {
            glm::vec3 center = chunkStart + forward * pos;
            glm::mat4 crossbar = BuildCrossbarTransform(center,
                                                        forward,
                                                        crossbarWidth,
                                                        crossbarHeight,
                                                        crossbarLength);
            RenderColoredMesh(meshes.at("rail_cube"), colorShader, crossbar, kRailColor);
            pos += spacing;
        }
    };

    auto RenderTrackChunk = [&](const glm::vec3 &chunkStart,
                                const glm::vec3 &chunkEnd,
                                RailSurfaceType surface) {
        glm::vec3 delta = chunkEnd - chunkStart;
        glm::vec3 horizontal(delta.x, 0.0f, delta.z);
        float length = glm::length(horizontal);
        if (length <= 0.0001f) {
            return;
        }

        glm::vec3 forward = horizontal / length;
        glm::vec3 right = glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), forward);
        if (glm::length(right) <= 0.0001f) {
            right = glm::vec3(1.0f, 0.0f, 0.0f);
        } else {
            right = glm::normalize(right);
        }

        switch (surface) {
        case RailSurfaceType::River:
            renderRiverSegment(chunkStart, chunkEnd, forward, right, length);
            break;
        case RailSurfaceType::Mountain:
            renderTunnelSegment(chunkStart, chunkEnd, forward, right, length);
            break;
        default:
        {
            glm::vec3 normalColor = GetTrackColor(surface);
            glm::mat4 track = BuildTrackTransform(chunkStart, chunkEnd, GetTrackThickness(surface), GetTrackHeight(surface));
            RenderColoredMesh(meshes.at("rail_cube"), colorShader, track, normalColor);
            break;
        }
        }
    };

    for (const auto &segment : railEdges) {
        const glm::vec3 &start = railNodes[segment.a].position;
        const glm::vec3 &end = railNodes[segment.b].position;
        glm::vec3 delta = end - start;
        glm::vec3 horizontal(delta.x, 0.0f, delta.z);
        float length = glm::length(horizontal);
        if (length <= 0.0001f) {
            continue;
        }

        int chunkCount = max(1, static_cast<int>(ceil(length / chunkLength)));
        float tPrev = 0.0f;
        for (int chunk = 1; chunk <= chunkCount; ++chunk) {
            float t = (chunk == chunkCount) ? 1.0f : static_cast<float>(chunk) / chunkCount;
            glm::vec3 chunkStart = glm::mix(start, end, tPrev);
            glm::vec3 chunkEnd = glm::mix(start, end, t);
            glm::vec3 midPoint = glm::mix(chunkStart, chunkEnd, 0.5f);
            RailSurfaceType region = DetermineRegion(midPoint);
            RenderTrackChunk(chunkStart, chunkEnd, region);
            tPrev = t;
        }
    }
}
