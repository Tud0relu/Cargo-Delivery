#pragma once

#include <iostream>
#include <string>

#include "lab_m1/Tema2/Train.h"

namespace m1
{
    enum class ResourceType
    {
        Brick,
        Wood,
        Iron
    };

    struct ResourceStation
    {
        size_t nodeIndex = tema2egc::kInvalidRailNode;
        glm::vec3 color = glm::vec3(1.0f);
        ResourceType type = ResourceType::Brick;
        std::string name;
        bool available = true;
        float regenTimer = 0.0f;
        glm::vec3 offset = glm::vec3(0.0f);
        glm::vec3 symbolOffset = glm::vec3(0.0f);
        ResourceStation() = default;
        ResourceStation(size_t node,
                        glm::vec3 col,
                        std::string stationName,
                        ResourceType type_,
                        glm::vec3 offset_,
                        glm::vec3 symbolOffset_)
            : nodeIndex(node), color(col), type(type_), name(std::move(stationName)),
              offset(offset_), symbolOffset(symbolOffset_) {}
    };
}
