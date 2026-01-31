#include <algorithm>
#include <cmath>
#include <limits>
#include <random>

#include "lab_m1/Tema2/Train.h"

namespace
{
    constexpr float kStraightDirectionDot = 0.75f;
    constexpr float kTrainNoseOffset = 6.0f;
}

namespace tema2egc
{
    void Train::Configure(const std::vector<RailNode>& nodesIn, size_t startNode)
    {
        nodes = nodesIn;
        railRoad.clear();
        railLookup.clear();
        railIndex.clear();

        currentNode = kInvalidRailNode;
        previousNode = kInvalidRailNode;
        nextNode = kInvalidRailNode;
        rail = nullptr;
        progress = 0.0f;
        waitingForDirection = false;
        candidates.clear();

        if (nodes.empty()) {
            return;
        }

        railLookup.assign(nodes.size(), std::vector<Rail*>(nodes.size(), nullptr));
        for (size_t start = 0; start < nodes.size(); ++start) {
            for (size_t end : nodes[start].neighbors) {
                if (end >= nodes.size()) {
                    continue;
                }
                Rail newRail;
                newRail.startPosition = nodes[start].position;
                newRail.endPosition = nodes[end].position;
                railRoad.push_back(newRail);
                Rail* railPtr = &railRoad.back();
                railLookup[start][end] = railPtr;
                railIndex[railPtr] = { start, end };
            }
        }

        for (Rail& segment : railRoad) {
            auto it = railIndex.find(&segment);
            if (it == railIndex.end()) {
                continue;
            }
            size_t endNode = it->second.second;
            for (size_t neighbor : nodes[endNode].neighbors) {
                if (neighbor >= nodes.size()) {
                    continue;
                }
                Rail* child = railLookup[endNode][neighbor];
                if (child) {
                    segment.children.push_back(child);
                }
            }
        }

        currentNode = (startNode < nodes.size()) ? startNode : 0;
        if (!nodes[currentNode].neighbors.empty()) {
            static std::mt19937 rng(std::random_device{}());
            const auto& neighbors = nodes[currentNode].neighbors;
            std::uniform_int_distribution<size_t> distribution(0, neighbors.size() - 1);
            nextNode = neighbors[distribution(rng)];
            rail = railLookup[currentNode][nextNode];
        }

        baseSegmentLength = 1.0f;
        float totalLength = 0.0f;
        size_t lengthCount = 0;
        for (const Rail& segment : railRoad) {
            float length = glm::length(Horizontal(segment.endPosition - segment.startPosition));
            if (length > 0.0001f) {
                totalLength += length;
                ++lengthCount;
            }
        }
        if (lengthCount > 0) {
            baseSegmentLength = totalLength / static_cast<float>(lengthCount);
        }

        UpdateInterpolatedState();
    }

    void Train::SetSpeed(float unitsPerSecond)
    {
        speed = std::max(0.0f, unitsPerSecond);
    }

    void Train::Update(float deltaTimeSeconds)
    {
        if (speed <= 0.0f || nodes.empty() || currentNode == kInvalidRailNode) {
            return;
        }

        if (waitingForDirection) {
            UpdateInterpolatedState();
            return;
        }

        if (!rail) {
            UpdateInterpolatedState();
            return;
        }

        float segmentLength = glm::length(Horizontal(rail->endPosition - rail->startPosition));
        if (segmentLength <= 0.0001f) {
            UpdateInterpolatedState();
            return;
        }
        float deltaProgress = std::max(deltaTimeSeconds, 0.0f) * speed;
        if (deltaProgress <= 0.0f) {
            UpdateInterpolatedState();
            return;
        }

        bool shouldStopHere = rail->children.empty();
        if (!shouldStopHere && rail->children.size() == 1 && rail->children.front()) {
            glm::vec3 forwardDir = NormalizeHorizontal(rail->endPosition - rail->startPosition);
            glm::vec3 backDir = NormalizeHorizontal(rail->children.front()->endPosition -
                                                    rail->children.front()->startPosition);
            shouldStopHere = glm::dot(backDir, forwardDir) <= 0.0f;
        }
        if (shouldStopHere && segmentLength > 0.0001f) {
            float maxProgress = glm::clamp((segmentLength - kTrainNoseOffset) / segmentLength,
                                           0.0f, 1.0f);
            progress = std::min(progress + deltaProgress, maxProgress);
            if (progress >= maxProgress) {
                progress = maxProgress;
                waitingForDirection = true;
                candidates = rail->children;
                auto indices = GetRailNodes(rail);
                previousNode = indices.first;
                currentNode = indices.second;
                nextNode = kInvalidRailNode;
                NotifyNodeReached(currentNode);
                if (hasPendingDirection) {
                    bool applied = TrySelectDirectional(pendingDirectionPreference);
                    if (applied) {
                        hasPendingDirection = false;
                    }
                }
                UpdateInterpolatedState();
                return;
            }
        } else {
            progress += deltaProgress;
        }

        if (progress >= 1.0f) {
            progress = 0.0f;
            AdvanceToNextNode();
        }

        UpdateInterpolatedState();
    }

    bool Train::TrySelectDirection(const glm::vec3& axis)
    {
        if (!waitingForDirection || candidates.empty()) {
            return false;
        }

        glm::vec3 directionAxis = NormalizeHorizontal(axis);
        if (glm::length(directionAxis) < 0.0001f) {
            return false;
        }

        Rail* best = nullptr;
        float bestDot = -1.0f;
        for (Rail* option : candidates) {
            if (!option) {
                continue;
            }
            glm::vec3 vec = NormalizeHorizontal(option->endPosition - option->startPosition);
            float dot = glm::dot(vec, directionAxis);
            if (dot > bestDot) {
                bestDot = dot;
                best = option;
            }
        }

        if (!best || bestDot < 0.25f) {
            return false;
        }

        rail = best;
        auto indices = GetRailNodes(rail);
        nextNode = indices.second;
        waitingForDirection = false;
        candidates.clear();
        UpdateInterpolatedState();
        return true;
    }

    bool Train::TrySelectDirectional(bool preferRight)
    {
        if (!waitingForDirection || candidates.empty()) {
            return false;
        }

        glm::vec3 forwardDir = NormalizeHorizontal(forward);
        if (glm::length(forwardDir) < 0.0001f) {
            forwardDir = glm::vec3(0.0f, 0.0f, 1.0f);
        }

        Rail* best = nullptr;
        float bestAngle = std::numeric_limits<float>::infinity();
        for (Rail* option : candidates) {
            if (!option) {
                continue;
            }
            glm::vec3 vec = NormalizeHorizontal(option->endPosition - option->startPosition);
            float dot = glm::dot(vec, forwardDir);
            float det = forwardDir.z * vec.x - forwardDir.x * vec.z;
            float angle = std::atan2(std::fabs(det), dot);

            bool matchesSide = preferRight ? (det > 0.05f) : (det < -0.05f);
            if (matchesSide && angle < bestAngle) {
                bestAngle = angle;
                best = option;
            }
        }

        if (!best) {
            return false;
        }

        rail = best;
        auto indices = GetRailNodes(rail);
        nextNode = indices.second;
        waitingForDirection = false;
        candidates.clear();
        UpdateInterpolatedState();
        return true;
    }

    bool Train::QueueDirectionalInput(bool preferRight)
    {
        if (speed <= 0.0f) {
            return false;
        }

        pendingDirectionPreference = preferRight;
        hasPendingDirection = true;
        if (waitingForDirection) {
            bool applied = TrySelectDirectional(preferRight);
            if (applied) {
                hasPendingDirection = false;
            }
            return applied;
        }
        return false;
    }

    void Train::SetNodeReachedCallback(const std::function<void(size_t)>& callback)
    {
        nodeCallback = callback;
    }

    glm::vec3 Train::Horizontal(const glm::vec3& value) const
    {
        return glm::vec3(value.x, 0.0f, value.z);
    }

    glm::vec3 Train::NormalizeHorizontal(const glm::vec3& value) const
    {
        glm::vec3 h = Horizontal(value);
        float len = glm::length(h);
        if (len <= 0.0001f) {
            return glm::vec3(0.0f, 0.0f, 1.0f);
        }
        return h / len;
    }

    Rail* Train::PickStraightCandidate() const
    {
        if (candidates.empty() || currentNode == kInvalidRailNode) {
            return nullptr;
        }

        glm::vec3 forwardDir = NormalizeHorizontal(forward);
        Rail* best = nullptr;
        float bestAngle = std::numeric_limits<float>::infinity();
        float bestDot = -1.0f;

        for (Rail* option : candidates) {
            if (!option) {
                continue;
            }
            glm::vec3 vec = NormalizeHorizontal(option->endPosition - option->startPosition);
            float dot = glm::dot(vec, forwardDir);
            float det = forwardDir.z * vec.x - forwardDir.x * vec.z;
            float angle = std::atan2(std::fabs(det), dot);
            if (angle < bestAngle) {
                bestAngle = angle;
                best = option;
                bestDot = dot;
            }
        }
        if (best && bestDot >= kStraightDirectionDot) {
            return best;
        }
        return nullptr;
    }

    Rail* Train::PickAutomaticNeighbor() const
    {
        if (!rail || rail->children.empty()) {
            return nullptr;
        }

        for (Rail* child : rail->children) {
            if (!child) {
                continue;
            }
            auto indices = GetRailNodes(child);
            if (indices.second == previousNode && rail->children.size() > 1) {
                continue;
            }
            return child;
        }

        return rail->children.front();
    }

    void Train::AdvanceToNextNode()
    {
        if (!rail) {
            waitingForDirection = true;
            candidates.clear();
            return;
        }

        Rail* currentRail = rail;
        auto indices = GetRailNodes(currentRail);
        previousNode = indices.first;
        currentNode = indices.second;
        progress = 0.0f;
        NotifyNodeReached(currentNode);

        if (currentRail->children.empty()) {
            waitingForDirection = true;
            candidates.clear();
            nextNode = kInvalidRailNode;
            rail = nullptr;
            return;
        }

        glm::vec3 forwardDir = NormalizeHorizontal(currentRail->endPosition -
                                                   currentRail->startPosition);
        candidates = currentRail->children;
        if (candidates.size() == 1) {
            Rail* option = candidates.front();
            glm::vec3 candidateDir = NormalizeHorizontal(option->endPosition -
                                                         option->startPosition);
            float dot = glm::dot(candidateDir, forwardDir);
            if (dot >= kStraightDirectionDot) {
                waitingForDirection = false;
                rail = option;
                auto optionIndices = GetRailNodes(rail);
                nextNode = optionIndices.second;
                candidates.clear();
                return;
            }

            waitingForDirection = true;
            rail = nullptr;
            nextNode = kInvalidRailNode;
            if (hasPendingDirection) {
                bool applied = TrySelectDirectional(pendingDirectionPreference);
                if (applied) {
                    hasPendingDirection = false;
                }
            }
            return;
        }

        waitingForDirection = true;
        rail = nullptr;
        nextNode = kInvalidRailNode;
        if (hasPendingDirection) {
            bool applied = TrySelectDirectional(pendingDirectionPreference);
            if (applied) {
                hasPendingDirection = false;
            }
        } else {
            Rail* straight = PickStraightCandidate();
            if (straight) {
                waitingForDirection = false;
                rail = straight;
                auto straightIndices = GetRailNodes(rail);
                nextNode = straightIndices.second;
                candidates.clear();
            }
        }
    }

    void Train::UpdateInterpolatedState()
    {
        if (currentNode == kInvalidRailNode || nodes.empty()) {
            return;
        }

        if (rail) {
            const glm::vec3& start = rail->startPosition;
            const glm::vec3& end = rail->endPosition;
            float t = glm::clamp(progress, 0.0f, 1.0f);
            position = glm::mix(start, end, t);
            forward = NormalizeHorizontal(end - start);
        } else if (currentNode != kInvalidRailNode && currentNode < nodes.size()) {
            position = nodes[currentNode].position;
            if (waitingForDirection && previousNode != kInvalidRailNode &&
                previousNode < nodes.size()) {
                const auto& neighbors = nodes[currentNode].neighbors;
                glm::vec3 dir = NormalizeHorizontal(nodes[currentNode].position -
                                                    nodes[previousNode].position);
                bool hasForward = false;
                for (size_t neighbor : neighbors) {
                    if (neighbor == previousNode || neighbor >= nodes.size()) {
                        continue;
                    }
                    glm::vec3 cand = NormalizeHorizontal(nodes[neighbor].position -
                                                         nodes[currentNode].position);
                    if (glm::dot(cand, dir) >= kStraightDirectionDot) {
                        hasForward = true;
                        break;
                    }
                }
                if (!hasForward) {
                    float segmentLength = glm::length(Horizontal(nodes[currentNode].position -
                                                                 nodes[previousNode].position));
                    float maxOffset = std::max(0.0f, segmentLength - 0.01f);
                    float stopOffset = std::min(kTrainNoseOffset, maxOffset);
                    position -= dir * stopOffset;
                    forward = dir;
                }
            }
        }
    }

    std::pair<size_t, size_t> Train::GetRailNodes(const Rail* rail) const
    {
        auto it = railIndex.find(rail);
        if (it == railIndex.end()) {
            return { kInvalidRailNode, kInvalidRailNode };
        }
        return it->second;
    }

    void Train::NotifyNodeReached(size_t node)
    {
        if (nodeCallback) {
            nodeCallback(node);
        }
    }
}
