#pragma once

#include <array>
#include <functional>
#include <limits>
#include <deque>
#include <unordered_map>
#include <utility>
#include <vector>

#include "utils/glm_utils.h"

namespace tema2egc
{
    struct RailNode
    {
        glm::vec3 position = glm::vec3(0.0f);
        std::vector<size_t> neighbors;
        RailNode() = default;
        RailNode(const glm::vec3& pos, std::vector<size_t> neigh)
            : position(pos), neighbors(std::move(neigh)) {}
    };

    struct Rail
    {
        glm::vec3 startPosition = glm::vec3(0.0f);
        glm::vec3 endPosition = glm::vec3(0.0f);
        Rail* next = nullptr;
        std::vector<Rail*> children;
    };

    constexpr size_t kInvalidRailNode = std::numeric_limits<size_t>::max();

    class Train
    {
    public:
        void Configure(const std::vector<RailNode>& nodes, size_t startNode);
        void SetSpeed(float unitsPerSecond);
        void Update(float deltaTimeSeconds);

        glm::vec3 GetPosition() const { return position; }
        glm::vec3 GetForward() const { return forward; }
        float GetSpeed() const { return speed; }
        size_t GetCurrentNode() const { return currentNode; }
        size_t GetPreviousNode() const { return previousNode; }
        size_t GetNextNode() const { return nextNode; }
        const std::vector<Rail*>& GetDirectionCandidates() const { return candidates; }
        bool IsWaitingForDirection() const { return waitingForDirection; }
        bool TrySelectDirection(const glm::vec3& axis);
        bool TrySelectDirectional(bool forwardPreference);
        bool QueueDirectionalInput(bool preferRight);
        void SetNodeReachedCallback(const std::function<void(size_t)>& callback);

    private:
        glm::vec3 Horizontal(const glm::vec3& value) const;
        glm::vec3 NormalizeHorizontal(const glm::vec3& value) const;
        Rail* PickStraightCandidate() const;
        Rail* PickAutomaticNeighbor() const;
        void AdvanceToNextNode();
        void UpdateInterpolatedState();
        void NotifyNodeReached(size_t node);
        std::pair<size_t, size_t> GetRailNodes(const Rail* rail) const;

        std::vector<RailNode> nodes;
        std::deque<Rail> railRoad;
        std::vector<std::vector<Rail*>> railLookup;
        std::unordered_map<const Rail*, std::pair<size_t, size_t>> railIndex;
        Rail* rail = nullptr;
        size_t currentNode = kInvalidRailNode;
        size_t previousNode = kInvalidRailNode;
        size_t nextNode = kInvalidRailNode;
        float progress = 0.0f;
        float speed = 0.0f;
        float baseSegmentLength = 1.0f;
        glm::vec3 position = glm::vec3(0.0f);
        glm::vec3 forward = glm::vec3(0.0f, 0.0f, 1.0f);
        bool waitingForDirection = false;
        std::vector<Rail*> candidates;
        std::function<void(size_t)> nodeCallback;
        bool pendingDirectionPreference = false;
        bool hasPendingDirection = false;
    };
}
