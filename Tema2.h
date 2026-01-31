#pragma once

#include <array>
#include <memory>
#include <random>
#include <string>
#include <vector>

#include "components/simple_scene.h"
#include "components/text_renderer.h"
#include "lab_m1/lab5/lab_camera.h"
#include "lab_m1/Tema2/Sine.h"
#include "lab_m1/Tema2/Statii.h"
#include "lab_m1/Tema2/Train.h"
#include "utils/glm_utils.h"

namespace m1
{
    class TerenEGC : public gfxc::SimpleScene
    {
    public:
        TerenEGC();
        ~TerenEGC() override;

        void Init() override;
        void FrameStart() override;
        void Update(float deltaTimeSeconds) override;
        void FrameEnd() override;
        void RenderMesh(Mesh *mesh, Shader *shader, const glm::mat4 &modelMatrix) override;

        void OnInputUpdate(float deltaTime, int mods) override;
        void OnKeyPress(int key, int mods) override;
        void OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) override;
        void OnWindowResize(int width, int height) override;

    private:
        void SetupCamera();
        void CreateMeshes();
        void InitializeRailRoad();
        void DrawGround();
        void DrawRailEdges() const;
        void DrawTrain();
        void DrawStations();
        void DrawCentralStation();
        void DrawResourceStations();
        void DrawRiver();
        void DrawHUD() const;
        void DrawCommandQueue() const;
        void DrawMinimap();
        void DrawGameOverScreen() const;
        void RenderColoredMesh(Mesh *mesh,
                               Shader *shader,
                               const glm::mat4 &modelMatrix,
                               const glm::vec3 &color) const;
        void UpdateProjectionMatrix();
        glm::mat4 BuildTrackTransform(const glm::vec3 &start,
                                      const glm::vec3 &end,
                                      float thickness,
                                      float height,
                                      float lateralOffset = 0.0f) const;
        glm::mat4 BuildCrossbarTransform(const glm::vec3 &center,
                                          const glm::vec3 &forward,
                                          float width,
                                          float height,
                                          float length) const;
        glm::mat4 BuildInstanceTransform(const glm::vec3 &position,
                                         float width,
                                         float height,
                                         float length,
                                         float yaw) const;
        void BuildResourceStations(const std::array<size_t, 3> &stationNodes,
                                   const std::array<glm::vec3, 3> &stationOffsets,
                                   const std::array<glm::vec3, 3> &stationSymbolOffsets);
        void BuildRailEdges();
        bool TryCollectStation(size_t stationIndex);
        void CheckStationProximity();
        void UpdateResources(float deltaTimeSeconds);
        void UpdateCommandTimer(float deltaTimeSeconds);
        void ProcessNodeArrival(size_t nodeIndex);
        void GenerateCommand();
        void ResetResourceStations();
        void UpdateCentralStationColor();
        bool IsStationNextResource(size_t index) const;
        float CalculateCommandTimeLimit() const;

        struct CommandItem
        {
            size_t stationIndex = 0;
            bool collected = false;
            CommandItem() = default;
            CommandItem(size_t index, bool collected_)
                : stationIndex(index), collected(collected_) {}
        };

        implemented::Camera *camera = nullptr;
        glm::mat4 projectionMatrix = glm::mat4(1.0f);
        bool renderCameraTarget = false;

        float fov = 0.0f;
        float zNear = 0.0f;
        float zFar = 0.0f;
        bool isPerspective = true;
        float orthoLeft = 0.0f;
        float orthoRight = 0.0f;
        float orthoDown = 0.0f;
        float orthoUp = 0.0f;

        std::unique_ptr<gfxc::TextRenderer> textRenderer;

        glm::vec3 visualTrainForward = glm::vec3(0.0f, 0.0f, 1.0f);
        glm::vec3 turnStartForward = glm::vec3(0.0f, 0.0f, 1.0f);
        float turnBlendTimer = 0.0f;
        float turnBlendDuration = 0.18f;
        bool visualTrainInit = false;

        std::vector<tema2egc::RailNode> railNodes;
        struct RailSegment
        {
            size_t a = tema2egc::kInvalidRailNode;
            size_t b = tema2egc::kInvalidRailNode;
            RailSurfaceType surface = RailSurfaceType::Grass;
        };

        std::vector<RailSegment> railEdges;
        std::vector<ResourceStation> resourceStations;
        std::vector<CommandItem> activeCommand;
        size_t currentCommandIndex = 0;
        float commandTimeLimit = 60.0f;
        float commandTimer = 0.0f;
        float resourceRespawnTime = 2.0f;
        bool commandActive = false;
        bool commandFailed = false;
        bool commandComplete = false;
        bool gameOver = false;
        bool deliveryPauseActive = false;
        float deliveryPauseTimer = 0.0f;
        size_t commandsDelivered = 0;
        glm::vec3 centralStationBaseColor;
        glm::vec3 centralStationColor;
        glm::vec3 centralStationAlertColor;
        glm::vec3 centralStationOffset = glm::vec3(8.0f, 0.0f, 6.0f);
        size_t centralNodeIndex = 0;
        std::string commandStatusText;
        std::default_random_engine rng;

        tema2egc::Train train;
        float trainSpeed = 2.0f;

        glm::vec3 groundColor;
        glm::vec3 railColor;
        glm::vec3 riverColor;
        glm::vec3 mountainColor;
        glm::vec3 locomotiveColor;
        glm::vec3 wagonColor;
        glm::vec3 wheelColor;
    };
}
