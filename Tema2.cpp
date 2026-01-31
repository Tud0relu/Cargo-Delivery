#include "lab_m1/Tema2/Tema2.h"

#include "components/transform.h"
#include "core/gpu/mesh.h"
#include "lab_m1/Tema2/Constants.h"

#include <GLFW/glfw3.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <random>
#include <utility>
#include <vector>

using namespace std;
using namespace tema2egc_constants;

namespace
{
    Mesh *CreateColorCube(const string &name, const glm::vec3 &color)
    {
        vector<VertexFormat> vertices =
        {
            {glm::vec3(-0.5f, -0.5f, 0.5f), color},
            {glm::vec3(0.5f, -0.5f, 0.5f), color},
            {glm::vec3(0.5f, 0.5f, 0.5f), color},
            {glm::vec3(-0.5f, 0.5f, 0.5f), color},
            {glm::vec3(-0.5f, -0.5f, -0.5f), color},
            {glm::vec3(0.5f, -0.5f, -0.5f), color},
            {glm::vec3(0.5f, 0.5f, -0.5f), color},
            {glm::vec3(-0.5f, 0.5f, -0.5f), color}
        };

        vector<unsigned int> indices =
        {
            0, 1, 2, 0, 2, 3,
            4, 6, 5, 4, 7, 6,
            0, 4, 5, 0, 5, 1,
            1, 5, 6, 1, 6, 2,
            2, 6, 7, 2, 7, 3,
            3, 7, 4, 3, 4, 0
        };

        Mesh *cube = new Mesh(name);
        cube->InitFromData(vertices, indices);
        return cube;
    }

    Mesh *CreateColorTriangularPrism(const string &name, const glm::vec3 &color)
    {
        vector<VertexFormat> vertices =
        {
            {glm::vec3(-0.5f, 0.0f, -0.5f), color},
            {glm::vec3(0.5f, 0.0f, -0.5f), color},
            {glm::vec3(0.0f, 0.0f, 0.5f), color},
            {glm::vec3(-0.5f, 1.5f, -0.5f), color},
            {glm::vec3(0.5f, 1.5f, -0.5f), color},
            {glm::vec3(0.0f, 1.5f, 0.5f), color}
        };

        vector<unsigned int> indices =
        {
            0, 1, 2,
            3, 5, 4,
            0, 1, 4,
            0, 4, 3,
            1, 2, 5,
            1, 5, 4,
            2, 0, 3,
            2, 3, 5
        };

        Mesh *prism = new Mesh(name);
        prism->InitFromData(vertices, indices);
        return prism;
    }

    Mesh *CreateColorPyramid(const string &name, const glm::vec3 &color)
    {
        vector<VertexFormat> vertices =
        {
            {glm::vec3(-0.5f, 0.0f, -0.5f), color},
            {glm::vec3(0.5f, 0.0f, -0.5f), color},
            {glm::vec3(0.5f, 0.0f, 0.5f), color},
            {glm::vec3(-0.5f, 0.0f, 0.5f), color},
            {glm::vec3(0.0f, 1.0f, 0.0f), color}
        };

        vector<unsigned int> indices =
        {
            0, 1, 2,
            0, 2, 3,
            0, 1, 4,
            1, 2, 4,
            2, 3, 4,
            3, 0, 4
        };

        Mesh *pyramid = new Mesh(name);
        pyramid->InitFromData(vertices, indices);
        return pyramid;
    }

    Mesh *CreateColorCylinder(const string &name, const glm::vec3 &color, int segments = 16)
    {
        vector<VertexFormat> vertices;
        vector<unsigned int> indices;
        
        float radius = 0.5f;
        float halfHeight = 0.5f;
        
        vertices.push_back({glm::vec3(0.0f, 0.0f, -halfHeight), color});
        vertices.push_back({glm::vec3(0.0f, 0.0f, halfHeight), color});
        
        for (int i = 0; i < segments; ++i) {
            float angle = 2.0f * glm::pi<float>() * i / segments;
            float x = radius * cos(angle);
            float y = radius * sin(angle);
            
            vertices.push_back({glm::vec3(x, y, -halfHeight), color});
            
            vertices.push_back({glm::vec3(x, y, halfHeight), color});
        }
        for (int i = 0; i < segments; ++i) {
            int curr = 2 + i * 2;
            int next = 2 + ((i + 1) % segments) * 2;
            
            indices.push_back(0);
            indices.push_back(next);
            indices.push_back(curr);
            
            indices.push_back(1);
            indices.push_back(curr + 1);
            indices.push_back(next + 1);
            
            indices.push_back(curr);
            indices.push_back(next);
            indices.push_back(next + 1);
            
            indices.push_back(curr);
            indices.push_back(next + 1);
            indices.push_back(curr + 1);
        }
        
        Mesh *cylinder = new Mesh(name);
        cylinder->InitFromData(vertices, indices);
        return cylinder;
    }

}

using namespace m1;

TerenEGC::TerenEGC()
    : groundColor(kGroundColor),
      railColor(kRailColor),
      riverColor(kRiverColor),
      mountainColor(kMountainColor),
      locomotiveColor(kLocomotiveColor),
      wagonColor(kWagonColor),
      wheelColor(kWheelColor),
      centralStationBaseColor(kCentralBaseColor),
      centralStationColor(kCentralBaseColor),
      centralStationAlertColor(kCentralAlertColor)
{
    random_device rd;
    rng.seed(rd());
}

TerenEGC::~TerenEGC()
{
    delete camera;
}

void TerenEGC::Init()
{
    renderCameraTarget = false;

    camera = new implemented::Camera();
    SetupCamera();

    fov = RADIANS(60.0f);
    zNear = 0.1f;
    zFar = 200.0f;
    isPerspective = true;

    UpdateProjectionMatrix();
    CreateMeshes();
    InitializeRailRoad();

    glm::ivec2 resolution = window->GetResolution();
    textRenderer.reset(new gfxc::TextRenderer(window->props.selfDir, resolution.x, resolution.y));
    textRenderer->Load(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::FONTS, "Hack-Bold.ttf"), 24);
}

void TerenEGC::SetupCamera()
{
    camera->Set(glm::vec3(0.0f, 35.0f, 55.0f),
                glm::vec3(0.0f, 0.0f, -5.0f),
                glm::vec3(0.0f, 1.0f, 0.0f));
}

void TerenEGC::CreateMeshes()
{
    auto addMesh = [this](const string &name, const glm::vec3 &color) {
        Mesh *mesh = CreateColorCube(name, color);
        meshes[mesh->GetMeshID()] = mesh;
    };

    addMesh("ground_cube", groundColor);
    addMesh("rail_cube", railColor);
    addMesh("river_cube", riverColor);
    addMesh("mountain_cube", mountainColor);
    addMesh("locomotive_cube", locomotiveColor);
    addMesh("wagon_cube", wagonColor);
    addMesh("wheel_cube", wheelColor);

    meshes["wheel_cylinder"] = CreateColorCylinder("wheel_cylinder", wheelColor, 12);
    meshes["station_red"] = CreateColorCube("station_red", kStationColors[0]);
    meshes["station_blue"] = CreateColorTriangularPrism("station_blue", kStationColors[1]);
    meshes["station_yellow"] = CreateColorPyramid("station_yellow", kStationColors[2]);
    meshes["station_central"] = CreateColorCube("station_central", centralStationBaseColor);
    meshes["resource_symbol"] = CreateColorCube("resource_symbol", glm::vec3(1.0f));
}

void TerenEGC::InitializeRailRoad()
{
    railNodes.clear();

    constexpr array<float, 5> xs = { -30.0f, -16.0f, 0.0f, 16.0f, 30.0f };
    constexpr array<float, 5> zs = { 30.0f, 16.0f, 0.0f, -16.0f, -30.0f };
    array<array<size_t, 5>, 5> gridIndices;

    auto addNode = [&](float x, float z) {
        railNodes.emplace_back(glm::vec3(x, 0.0f, z), vector<size_t>{});
        return railNodes.size() - 1;
    };

    for (size_t row = 0; row < zs.size(); ++row) {
        for (size_t col = 0; col < xs.size(); ++col) {
            gridIndices[row][col] = addNode(xs[col], zs[row]);
        }
    }

    auto addNeighbor = [&](size_t src, size_t dst) {
        auto &neighbors = railNodes[src].neighbors;
        if (find(neighbors.begin(), neighbors.end(), dst) == neighbors.end()) {
            neighbors.push_back(dst);
        }
    };

    auto connect = [&](size_t a, size_t b) {
        addNeighbor(a, b);
        addNeighbor(b, a);
    };

    for (size_t row = 0; row < zs.size(); ++row) {
        for (size_t col = 0; col < xs.size(); ++col) {
            size_t current = gridIndices[row][col];
            if (col + 1 < xs.size()) {
                connect(current, gridIndices[row][col + 1]);
            }
            if (row + 1 < zs.size()) {
                connect(current, gridIndices[row + 1][col]);
            }
        }
    }

    centralNodeIndex = gridIndices[2][2];

    const array<size_t, 3> stationNodes = {
        gridIndices[1][1],
        gridIndices[4][2],
        gridIndices[2][4]
    };
    const array<glm::vec3, 3> stationOffsets = {
        glm::vec3(-5.0f, 0.0f, 6.0f),
        glm::vec3(6.0f, -2.0f, 6.0f),
        glm::vec3(-5.0f, -2.0f, 6.0f)
    };
    const array<glm::vec3, 3> stationSymbolOffsets = {
        glm::vec3(-2.0f, 0.0f, -3.5f),
        glm::vec3(3.7f, 2.5f, -2.5f),
        glm::vec3(1.5f, 2.5f, 3.5f)
    };

    BuildResourceStations(stationNodes, stationOffsets, stationSymbolOffsets);
    BuildRailEdges();

    train.Configure(railNodes, centralNodeIndex);
    train.SetSpeed(trainSpeed);
    train.SetNodeReachedCallback([this](size_t node) { ProcessNodeArrival(node); });

    GenerateCommand();
}


void TerenEGC::FrameStart()
{
    glClearColor(0.12f, 0.35f, 0.64f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glm::ivec2 resolution = window->GetResolution();
    glViewport(0, 0, resolution.x, resolution.y);
}

void TerenEGC::Update(float deltaTimeSeconds)
{
    if (deliveryPauseActive) {
        deliveryPauseTimer -= deltaTimeSeconds;
        if (deliveryPauseTimer <= 0.0f) {
            deliveryPauseActive = false;
            GenerateCommand();
        }
    }

    if (!gameOver) {
        train.Update(deltaTimeSeconds);
    }

    glm::vec3 currentForward = train.GetForward();
    if (glm::length(currentForward) <= 0.0001f) {
        currentForward = glm::vec3(0.0f, 0.0f, 1.0f);
    } else {
        currentForward = glm::normalize(currentForward);
    }
    if (!visualTrainInit) {
        visualTrainForward = currentForward;
        turnStartForward = currentForward;
        visualTrainInit = true;
    }
    if (train.IsWaitingForDirection()) {
        visualTrainForward = currentForward;
        turnBlendTimer = 0.0f;
    } else {
        float turnDot = glm::dot(visualTrainForward, currentForward);
        if (turnDot < 0.98f && turnBlendTimer <= 0.0f) {
            turnStartForward = visualTrainForward;
            turnBlendTimer = turnBlendDuration;
        }
        if (turnBlendTimer > 0.0f) {
            float t = 1.0f - turnBlendTimer / turnBlendDuration;
            visualTrainForward = glm::normalize(glm::mix(turnStartForward, currentForward, t));
            turnBlendTimer -= deltaTimeSeconds;
            if (turnBlendTimer <= 0.0f) {
                visualTrainForward = currentForward;
            }
        } else {
            visualTrainForward = currentForward;
        }
    }

    if (commandActive && !commandFailed) {
        UpdateResources(deltaTimeSeconds);
        UpdateCommandTimer(deltaTimeSeconds);
    }

    if (!gameOver && commandActive && !commandFailed && !commandComplete) {
        CheckStationProximity();
    }

    UpdateCentralStationColor();

    DrawGround();
    DrawRiver();
    DrawRailEdges();
    DrawStations();
    DrawTrain();
    DrawHUD();
    DrawMinimap();
    DrawGameOverScreen();
}

void TerenEGC::FrameEnd()
{
}

void TerenEGC::RenderMesh(Mesh *mesh, Shader *shader, const glm::mat4 &modelMatrix)
{
    if (!mesh || !shader || !shader->program) {
        return;
    }

    shader->Use();
    glUniformMatrix4fv(shader->loc_view_matrix, 1, GL_FALSE, glm::value_ptr(camera->GetViewMatrix()));
    glUniformMatrix4fv(shader->loc_projection_matrix, 1, GL_FALSE, glm::value_ptr(projectionMatrix));
    glUniformMatrix4fv(shader->loc_model_matrix, 1, GL_FALSE, glm::value_ptr(modelMatrix));
    mesh->Render();
}

void TerenEGC::RenderColoredMesh(Mesh *mesh,
                                 Shader *shader,
                                 const glm::mat4 &modelMatrix,
                                 const glm::vec3 &color) const
{
    if (!mesh || !shader || !shader->program) {
        return;
    }

    shader->Use();
    glUniformMatrix4fv(shader->loc_view_matrix, 1, GL_FALSE, glm::value_ptr(camera->GetViewMatrix()));
    glUniformMatrix4fv(shader->loc_projection_matrix, 1, GL_FALSE, glm::value_ptr(projectionMatrix));
    glUniformMatrix4fv(shader->loc_model_matrix, 1, GL_FALSE, glm::value_ptr(modelMatrix));
    GLint colorLoc = shader->GetUniformLocation("color");
    if (colorLoc >= 0) {
        glUniform3f(colorLoc, color.r, color.g, color.b);
    }
    mesh->Render();
}

void TerenEGC::OnInputUpdate(float deltaTime, int mods)
{
    if (gameOver) {
        return;
    }

    if (window->MouseHold(GLFW_MOUSE_BUTTON_RIGHT))
    {
        float cameraSpeed = 8.0f;
        if (window->KeyHold(GLFW_KEY_W)) {
            camera->TranslateForward(cameraSpeed * deltaTime);
        }
        if (window->KeyHold(GLFW_KEY_S)) {
            camera->TranslateForward(-cameraSpeed * deltaTime);
        }
        if (window->KeyHold(GLFW_KEY_A)) {
            camera->TranslateRight(-cameraSpeed * deltaTime);
        }
        if (window->KeyHold(GLFW_KEY_D)) {
            camera->TranslateRight(cameraSpeed * deltaTime);
        }
        if (window->KeyHold(GLFW_KEY_Q)) {
            camera->TranslateUpward(-cameraSpeed * deltaTime);
        }
        if (window->KeyHold(GLFW_KEY_E)) {
            camera->TranslateUpward(cameraSpeed * deltaTime);
        }
    }

    float fovSpeed = 2.0f;
    float zoomSpeed = 5.0f;
    if (isPerspective)
    {
        if (window->KeyHold(GLFW_KEY_EQUAL)) {
            fov += fovSpeed * deltaTime;
            UpdateProjectionMatrix();
        }
        if (window->KeyHold(GLFW_KEY_MINUS)) {
            fov -= fovSpeed * deltaTime;
            UpdateProjectionMatrix();
        }
    }
    else
    {
        if (window->KeyHold(GLFW_KEY_EQUAL)) {
            orthoRight += deltaTime * zoomSpeed * window->props.aspectRatio;
            orthoLeft -= deltaTime * zoomSpeed * window->props.aspectRatio;
            orthoUp += deltaTime * zoomSpeed;
            orthoDown -= deltaTime * zoomSpeed;
            UpdateProjectionMatrix();
        }
        if (window->KeyHold(GLFW_KEY_MINUS)) {
            orthoRight -= deltaTime * zoomSpeed * window->props.aspectRatio;
            orthoLeft += deltaTime * zoomSpeed * window->props.aspectRatio;
            orthoUp -= deltaTime * zoomSpeed;
            orthoDown += deltaTime * zoomSpeed;
            UpdateProjectionMatrix();
        }
    }
}

void TerenEGC::OnKeyPress(int key, int mods)
{
    if (gameOver && key != GLFW_KEY_R) {
        return;
    }

    if (key == GLFW_KEY_D || key == GLFW_KEY_A) {
        bool handled = false;
        bool wasWaiting = train.IsWaitingForDirection();
        if (key == GLFW_KEY_D) {
            handled = train.QueueDirectionalInput(false);
        } else {
            handled = train.QueueDirectionalInput(true);
        }

        if (handled) {
            commandStatusText = "Direction set.";
            return;
        }

        commandStatusText = wasWaiting ? "No turn available; try the other key."
                                       : "Direction queued for the next intersection.";
        return;
    }

    if (key == GLFW_KEY_T) {
        renderCameraTarget = !renderCameraTarget;
    }
    if (key == GLFW_KEY_O) {
        isPerspective = false;
        UpdateProjectionMatrix();
    }
    if (key == GLFW_KEY_P) {
        isPerspective = true;
        UpdateProjectionMatrix();
    }
    if (key == GLFW_KEY_Z) {
        train.SetSpeed(train.GetSpeed() - 1.0f);
    }
    if (key == GLFW_KEY_X) {
        train.SetSpeed(train.GetSpeed() + 1.0f);
    }
    if (key == GLFW_KEY_R) {
        commandsDelivered = 0;
        deliveryPauseActive = false;
        deliveryPauseTimer = 0.0f;
        train.Configure(railNodes, centralNodeIndex);
        GenerateCommand();
    }
}

void TerenEGC::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY)
{
    if (!camera) {
        return;
    }

    if (window->MouseHold(GLFW_MOUSE_BUTTON_RIGHT))
    {
        const float sensivityOX = 0.001f;
        const float sensivityOY = 0.001f;

        if (window->GetSpecialKeyState() == 0) {
            renderCameraTarget = false;
            camera->RotateFirstPerson_OY(-sensivityOY * deltaX);
            camera->RotateFirstPerson_OX(-sensivityOX * deltaY);
        }

        if (window->GetSpecialKeyState() & GLFW_MOD_CONTROL) {
            renderCameraTarget = true;
            camera->RotateThirdPerson_OY(-sensivityOY * deltaX);
            camera->RotateThirdPerson_OX(-sensivityOX * deltaY);
        }
    }
}

void TerenEGC::OnWindowResize(int width, int height)
{
    UpdateProjectionMatrix();
    if (textRenderer) {
        textRenderer->UpdateProjection(width, height);
    }
}

void TerenEGC::DrawGround()
{
    glm::mat4 model(1.0f);
    model = glm::translate(model, glm::vec3(0.0f, -0.35f, 0.0f));
    model = glm::scale(model, glm::vec3(kGroundScale, kGroundThickness, kGroundScale));
    Shader *colorShader = shaders.at("Color");
    RenderColoredMesh(meshes.at("ground_cube"), colorShader, model, groundColor);
}

void TerenEGC::DrawTrain()
{
    glm::vec3 position = train.GetPosition();
    size_t currentNode = train.GetCurrentNode();
    size_t nextNode = train.GetNextNode();
    glm::vec3 forward = visualTrainForward;
    glm::vec3 segmentForward = forward;
    bool clampAtEnd = false;
    if (glm::length(forward) <= 0.0001f) {
        forward = glm::vec3(0.0f, 0.0f, 1.0f);
    }
    float yaw = atan2(forward.x, forward.z);

    Shader *colorShader = shaders.at("Color");
    glm::vec3 right = glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), forward);
    if (glm::length(right) <= 0.0001f) {
        right = glm::vec3(1.0f, 0.0f, 0.0f);
    } else {
        right = glm::normalize(right);
    }

    glm::vec3 baseColor(0.97f, 0.83f, 0.17f);
    glm::vec3 cabinColor(0.20f, 0.86f, 0.32f);
    glm::vec3 engineColor(0.12f, 0.44f, 0.92f);
    glm::vec3 wagonBodyColor(0.28f, 0.82f, 0.32f);
    glm::vec3 wheelRedColor(0.86f, 0.18f, 0.18f);
    glm::vec3 wagonBaseColor = baseColor;

    float trackTop = kTrackHeight;
    const float baseWidth = kTrackThickness;
    const float baseHeight = 0.35f;
    const float baseLength = 6.4f;
    const float baseForwardOffset = 0.9f;
    const float engineLength = 3.7f;
    const float engineForwardOffset = baseLength * 0.17f;
    const float engineCapLength = engineLength * 0.1f;
    const float wheelScale = 0.45f;
    const float wheelRadius = 0.5f * wheelScale;
    const float wheelCenterY = trackTop + wheelRadius;
    const float baseBottomY = wheelCenterY + wheelRadius;
    const float baseCenterY = baseBottomY + baseHeight * 0.5f;
    const float wheelCenterYOffset = wheelCenterY - baseCenterY;
    glm::vec3 drawPosition = position;
    if (currentNode != tema2egc::kInvalidRailNode && nextNode != tema2egc::kInvalidRailNode &&
        currentNode < railNodes.size() && nextNode < railNodes.size()) {
        const glm::vec3 &start = railNodes[currentNode].position;
        const glm::vec3 &end = railNodes[nextNode].position;
        glm::vec3 segment = end - start;
        float segLen2 = glm::dot(segment, segment);
        if (segLen2 > 0.0001f) {
            float t = glm::dot(position - start, segment) / segLen2;
            t = glm::clamp(t, 0.0f, 1.0f);

            glm::vec3 segmentDir = glm::normalize(segment);
            bool hasForward = false;
            for (size_t neighbor : railNodes[nextNode].neighbors) {
                if (neighbor == currentNode || neighbor >= railNodes.size()) {
                    continue;
                }
                glm::vec3 cand = railNodes[neighbor].position - railNodes[nextNode].position;
                cand = glm::vec3(cand.x, 0.0f, cand.z);
                float candLen = glm::length(cand);
                if (candLen <= 0.0001f) {
                    continue;
                }
                cand /= candLen;
                if (glm::dot(cand, segmentDir) >= 0.75f) {
                    hasForward = true;
                    break;
                }
            }

            if (!hasForward) {
                float segmentLen = sqrt(segLen2);
                float noseOffset = baseForwardOffset + engineForwardOffset +
                                   engineLength * 0.5f + engineCapLength;
                const float noseEpsilon = 1.2f;
                float maxT = glm::clamp((segmentLen - noseOffset - noseEpsilon) / segmentLen,
                                        0.0f, 1.0f);
                t = std::min(t, maxT);
                segmentForward = segmentDir;
                clampAtEnd = true;
            }
            drawPosition = start + segment * t;
        }
    }

    if (clampAtEnd && glm::length(segmentForward) > 0.0001f) {
        forward = segmentForward;
    }

    glm::vec3 baseCenter = drawPosition + forward * baseForwardOffset +
                           glm::vec3(0.0f, baseCenterY, 0.0f);
    glm::mat4 baseMatrix = BuildInstanceTransform(baseCenter, baseWidth, baseHeight, baseLength, yaw);
    RenderColoredMesh(meshes.at("locomotive_cube"), colorShader, baseMatrix, baseColor);

    const float cabinWidth = baseWidth;
    const float cabinHeight = 4.0f;
    const float cabinLength = 2.5f;
    glm::vec3 cabinCenter = baseCenter - forward * (baseLength * 0.30f);
    cabinCenter.y = baseBottomY + baseHeight + cabinHeight * 0.5f;
    glm::mat4 cabinMatrix = BuildInstanceTransform(cabinCenter, cabinWidth, cabinHeight, cabinLength, yaw);
    RenderColoredMesh(meshes.at("locomotive_cube"), colorShader, cabinMatrix, cabinColor);

    const float engineRadius = 3.0f;
    glm::vec3 engineCenter = baseCenter + forward * engineForwardOffset +
                            glm::vec3(0.0f, baseHeight * 0.5f - 1.55f + engineRadius, 0.0f);
    glm::mat4 engineMatrix(1.0f);
    engineMatrix = glm::translate(engineMatrix, engineCenter);
    engineMatrix = glm::rotate(engineMatrix, yaw, glm::vec3(0.0f, 1.0f, 0.0f));
    engineMatrix = glm::scale(engineMatrix, glm::vec3(engineRadius, engineRadius, engineLength));
    RenderColoredMesh(meshes.at("wheel_cylinder"), colorShader, engineMatrix, engineColor);

    const float engineCapRadius = engineRadius * 0.2f;
    glm::vec3 engineCapCenter = engineCenter + forward * (engineLength * 0.5f + engineCapLength * 0.5f);
    glm::mat4 engineCapMatrix(1.0f);
    engineCapMatrix = glm::translate(engineCapMatrix, engineCapCenter);
    engineCapMatrix = glm::rotate(engineCapMatrix, yaw, glm::vec3(0.0f, 1.0f, 0.0f));
    engineCapMatrix = glm::scale(engineCapMatrix, glm::vec3(engineCapRadius, engineCapRadius, engineCapLength));
    RenderColoredMesh(meshes.at("wheel_cylinder"), colorShader, engineCapMatrix, wheelRedColor);

    const float wheelSideOffset = baseWidth * 0.4f;
    const array<float, 6> wheelOffsets = { -3.0f, -1.8f, -0.6f, 0.6f, 1.8f, 3.0f };
    const array<float, 6> locoWheelOffsets = wheelOffsets;
    const float locoWheelSide = wheelSideOffset;
    for (float wPos : locoWheelOffsets) {
        for (float side : { -locoWheelSide, locoWheelSide }) {
            glm::vec3 wheelCenter = baseCenter + forward * wPos + right * side +
                                   glm::vec3(0.0f, wheelCenterYOffset, 0.0f);
            glm::mat4 wheelMatrix(1.0f);
            wheelMatrix = glm::translate(wheelMatrix, wheelCenter);
            wheelMatrix = glm::rotate(wheelMatrix, yaw, glm::vec3(0.0f, 1.0f, 0.0f));
            wheelMatrix = glm::rotate(wheelMatrix, glm::half_pi<float>(), glm::vec3(0.0f, 1.0f, 0.0f));
            wheelMatrix = glm::scale(wheelMatrix, glm::vec3(wheelScale, wheelScale, wheelScale));
            RenderColoredMesh(meshes.at("wheel_cylinder"), colorShader, wheelMatrix, wheelRedColor);
        }
    }

    glm::vec3 locomotiveRear = baseCenter - forward * (baseLength * 0.5f);
    const float wagonBodyLength = 5.6f;
    const float wagonBodyHeight = 3.4f;
    const float wagonBaseHeight = 0.35f;
    const float wagonWidth = baseWidth;
    const float wagonGap = 0.6f;
    glm::vec3 wagonForward = forward;
    size_t previousNode = train.GetPreviousNode();
    float wagonYaw = yaw;
    glm::vec3 wagonCenter = locomotiveRear - wagonForward * (wagonBodyLength * 0.5f + wagonGap);
    wagonCenter.y = baseCenterY;
    if (currentNode != tema2egc::kInvalidRailNode && currentNode < railNodes.size()) {
        const glm::vec3 currentPos = railNodes[currentNode].position;
        float distFromCurrent = glm::dot(drawPosition - currentPos, forward);
        float rearOffset = baseForwardOffset - baseLength * 0.5f;
        float rearDistance = distFromCurrent + rearOffset;
        float wagonDistance = rearDistance - (wagonGap + wagonBodyLength * 0.5f);
        if (wagonDistance >= 0.0f) {
            wagonCenter = currentPos + forward * wagonDistance;
            wagonForward = forward;
            wagonYaw = yaw;
        } else if (previousNode != tema2egc::kInvalidRailNode &&
                   previousNode < railNodes.size()) {
            glm::vec3 prevDir = currentPos - railNodes[previousNode].position;
            prevDir = glm::vec3(prevDir.x, 0.0f, prevDir.z);
            float prevLen = glm::length(prevDir);
            if (prevLen > 0.0001f) {
                prevDir /= prevLen;
                float remaining = -wagonDistance;
                wagonCenter = currentPos - prevDir * remaining;
                wagonForward = prevDir;
                wagonYaw = atan2(wagonForward.x, wagonForward.z);
            }
        }
    }
    wagonCenter.y = baseCenterY;

    glm::vec3 wagonBaseCenter = wagonCenter;
    wagonBaseCenter.y = baseBottomY + wagonBaseHeight * 0.5f;
    glm::mat4 wagonBaseMatrix = BuildInstanceTransform(wagonBaseCenter,
                                                       wagonWidth, wagonBaseHeight, wagonBodyLength, wagonYaw);
    RenderColoredMesh(meshes.at("locomotive_cube"), colorShader, wagonBaseMatrix, wagonBaseColor);

    glm::vec3 wagonBodyCenter = wagonCenter;
    wagonBodyCenter.y = baseBottomY + wagonBaseHeight + wagonBodyHeight * 0.5f;
    glm::mat4 wagonBodyMatrix = BuildInstanceTransform(wagonBodyCenter,
                                                       wagonWidth, wagonBodyHeight, wagonBodyLength, wagonYaw);
    RenderColoredMesh(meshes.at("wagon_cube"), colorShader, wagonBodyMatrix, wagonBodyColor);

    const array<float, 2> wagonWheelOffsets = { -2.5f, 2.5f };
    const float wagonWheelSide = wheelSideOffset;
    for (float wPos : wagonWheelOffsets) {
        for (float side : { -wagonWheelSide, wagonWheelSide }) {
            glm::vec3 wagonRight = glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), wagonForward);
            if (glm::length(wagonRight) <= 0.0001f) {
                wagonRight = right;
            } else {
                wagonRight = glm::normalize(wagonRight);
            }
            glm::vec3 wheelCenter = wagonCenter + wagonForward * wPos + wagonRight * side +
                                   glm::vec3(0.0f, wheelCenterYOffset, 0.0f);
            glm::mat4 wheelMatrix(1.0f);
            wheelMatrix = glm::translate(wheelMatrix, wheelCenter);
            wheelMatrix = glm::rotate(wheelMatrix, wagonYaw, glm::vec3(0.0f, 1.0f, 0.0f));
            wheelMatrix = glm::rotate(wheelMatrix, glm::half_pi<float>(), glm::vec3(0.0f, 1.0f, 0.0f));
            wheelMatrix = glm::scale(wheelMatrix, glm::vec3(wheelScale, wheelScale, wheelScale));
            RenderColoredMesh(meshes.at("wheel_cylinder"), colorShader, wheelMatrix, wheelRedColor);
        }
    }
}

void TerenEGC::DrawHUD() const
{
    if (!textRenderer) {
        return;
    }

    glm::ivec2 resolution = window->GetResolution();
    float rowHeight = 36.0f;
    float startY = resolution.y - 1520.0f;
    float centerX = resolution.x * 0.5f;

    auto drawCentered = [&](const std::string &text, float y, float scale, const glm::vec3 &color) {
        textRenderer->RenderText(text, centerX - 1420.0f, y, scale, color);
    };

    drawCentered("Cargo Delivery", startY, 1.1f, glm::vec3(1.0f));

    float timerY = startY - rowHeight;
    std::ostringstream timerStream;
    int seconds = static_cast<int>(std::max(commandTimer, 0.0f));
    int minutes = seconds / 60;
    int remainder = seconds % 60;
    timerStream << "Time: " << minutes << ":";
    if (remainder < 10) {
        timerStream << '0';
    }
    timerStream << remainder;
    glm::vec3 timerColor = commandFailed ? glm::vec3(0.9f, 0.2f, 0.2f)
                                         : (commandTimer <= kCommandTimeWarning ? glm::vec3(0.9f, 0.6f, 0.1f) : glm::vec3(0.2f, 0.9f, 0.2f));
    drawCentered(timerStream.str(), timerY, 0.9f, timerColor);

    float statusY = timerY - rowHeight;
    drawCentered(commandStatusText, statusY, 0.8f, glm::vec3(1.0f));
    if (train.IsWaitingForDirection()) {
        drawCentered("Intersection! Choose direction with AD.", statusY - rowHeight, 0.7f, glm::vec3(1.0f, 0.9f, 0.2f));
    }
    if (deliveryPauseActive) {
        textRenderer->RenderText("Order delivered!",
                                 centerX - 220.0f,
                                 resolution.y * 0.5f,
                                 1.6f,
                                 glm::vec3(1.0f));
    }
    DrawCommandQueue();
}

void TerenEGC::DrawCommandQueue() const
{
    if (!textRenderer || activeCommand.empty()) {
        return;
    }

    glm::ivec2 resolution = window->GetResolution();
    float x = 15.0f;
    float y = resolution.y - 1700.0f;
    for (size_t index = 0; index < activeCommand.size(); ++index) {
        const CommandItem &item = activeCommand[index];
        const ResourceStation &station = resourceStations[item.stationIndex];
        ostringstream entry;
        entry << (item.collected ? "[X] " : "[ ] ") << station.name;
        textRenderer->RenderText(entry.str(), x, y - index * 22.0f, 1.25f, station.color);
    }
}

void TerenEGC::UpdateProjectionMatrix()
{
    if (!window) {
        return;
    }

    if (isPerspective) {
        projectionMatrix = glm::perspective(fov, window->props.aspectRatio, zNear, zFar);
    } else {
        float aspect = window->props.aspectRatio;
        orthoLeft = -kGroundScale * aspect;
        orthoRight = kGroundScale * aspect;
        orthoDown = -kGroundScale;
        orthoUp = kGroundScale;
        projectionMatrix = glm::ortho(orthoLeft, orthoRight, orthoDown, orthoUp, zNear, zFar);
    }
}

glm::mat4 TerenEGC::BuildTrackTransform(const glm::vec3 &start,
                                        const glm::vec3 &end,
                                        float thickness,
                                        float height,
                                        float lateralOffset) const
{
    glm::vec3 delta = end - start;
    glm::vec3 horizontal(delta.x, 0.0f, delta.z);
    float length = glm::length(horizontal);
    glm::vec3 forward;
    if (length > 0.0001f) {
        forward = horizontal / length;
    } else {
        forward = glm::vec3(0.0f, 0.0f, 1.0f);
        length = 0.01f;
    }

    glm::vec3 right = glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), forward);
    if (glm::length(right) <= 0.0001f) {
        right = glm::vec3(1.0f, 0.0f, 0.0f);
    } else {
        right = glm::normalize(right);
    }
    glm::vec3 offsetVector = right * lateralOffset;
    glm::vec3 adjustedStart = start + offsetVector;
    glm::vec3 adjustedEnd = end + offsetVector;
    glm::vec3 center = (adjustedStart + adjustedEnd) * 0.5f;

    glm::mat4 model(1.0f);
    model = glm::translate(model, glm::vec3(center.x, height * 0.5f, center.z));
    float yaw = atan2(forward.x, forward.z);
    model = glm::rotate(model, yaw, glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::scale(model, glm::vec3(thickness, height, length));
    return model;
}

glm::mat4 TerenEGC::BuildCrossbarTransform(const glm::vec3 &center,
                                            const glm::vec3 &forward,
                                            float width,
                                            float height,
                                            float length) const
{
    glm::mat4 model(1.0f);
    model = glm::translate(model, glm::vec3(center.x, height * 0.5f, center.z));
    float yaw = atan2(forward.x, forward.z) + glm::half_pi<float>();
    model = glm::rotate(model, yaw, glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::scale(model, glm::vec3(width, height, length));
    return model;
}

glm::mat4 TerenEGC::BuildInstanceTransform(const glm::vec3 &position,
                                           float width,
                                           float height,
                                           float length,
                                           float yaw) const
{
    glm::mat4 model(1.0f);
    model = glm::translate(model, position);
    model = glm::rotate(model, yaw, glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::scale(model, glm::vec3(width, height, length));
    return model;
}

void TerenEGC::UpdateCommandTimer(float deltaTimeSeconds)
{
    if (!commandActive || commandFailed) {
        return;
    }

    commandTimer -= deltaTimeSeconds;
    if (commandTimer <= 0.0f) {
        commandTimer = 0.0f;
        commandFailed = true;
        commandActive = false;
        gameOver = true;
        train.SetSpeed(0.0f);
        commandStatusText = "Command failed! Press R to restart.";
    }
}

void TerenEGC::GenerateCommand()
{
    ResetResourceStations();
    activeCommand.clear();
    uniform_int_distribution<size_t> distribution(0, resourceStations.size() - 1);
    for (size_t i = 0; i < kCommandSize; ++i) {
        activeCommand.push_back(CommandItem{distribution(rng), false});
    }
    currentCommandIndex = 0;
    commandTimeLimit = CalculateCommandTimeLimit();
    commandTimer = commandTimeLimit;
    commandActive = true;
    commandFailed = false;
    commandComplete = false;
    gameOver = false;
    train.SetSpeed(trainSpeed);
    commandStatusText = "Collect resources in order.";
}
float TerenEGC::CalculateCommandTimeLimit() const
{
    float baseLimit = kCommandTimeLimit;
    float reduction = static_cast<float>(commandsDelivered) * 5.0f;
    float limit = baseLimit - reduction;
    constexpr float kMinimumLimit = 15.0f;
    return std::max(limit, kMinimumLimit);
}

void TerenEGC::DrawMinimap()
{
    if (!window) {
        return;
    }
    
    glm::ivec2 resolution = window->GetResolution();
    
    int minimapSize = 200;
    int margin = 20;
    int minimapX = resolution.x - minimapSize - margin;
    int minimapY = margin;
    
    glViewport(minimapX, minimapY, minimapSize, minimapSize);
    
    glClear(GL_DEPTH_BUFFER_BIT);
    
    float mapRange = 35.0f;
    glm::mat4 minimapProjection = glm::ortho(-mapRange, mapRange, -mapRange, mapRange, 0.1f, 100.0f);
    
    glm::mat4 minimapView = glm::lookAt(
        glm::vec3(0.0f, 50.0f, 0.0f),
        glm::vec3(0.0f, 0.0f, 0.0f),
        glm::vec3(0.0f, 0.0f, -1.0f)
    );
    
    Shader *colorShader = shaders.at("Color");
    
    glm::mat4 bgModel = glm::translate(glm::mat4(1.0f), glm::vec3(0, -1.0f, 0));
    bgModel = glm::scale(bgModel, glm::vec3(mapRange * 2.0f, 0.1f, mapRange * 2.0f));
    
    colorShader->Use();
    glUniformMatrix4fv(colorShader->loc_view_matrix, 1, GL_FALSE, glm::value_ptr(minimapView));
    glUniformMatrix4fv(colorShader->loc_projection_matrix, 1, GL_FALSE, glm::value_ptr(minimapProjection));
    glUniformMatrix4fv(colorShader->loc_model_matrix, 1, GL_FALSE, glm::value_ptr(bgModel));
    GLint colorLoc = colorShader->GetUniformLocation("color");
    if (colorLoc >= 0) {
        glUniform3f(colorLoc, 0.15f, 0.15f, 0.2f);
    }
    meshes.at("ground_cube")->Render();
    
    for (const auto &segment : railEdges) {
        const glm::vec3 &start = railNodes[segment.a].position;
        const glm::vec3 &end = railNodes[segment.b].position;
        
        glm::vec3 center = (start + end) * 0.5f;
        glm::vec3 delta = end - start;
        float length = glm::length(glm::vec3(delta.x, 0, delta.z));
        float yaw = atan2(delta.x, delta.z);
        
        glm::mat4 railModel(1.0f);
        railModel = glm::translate(railModel, glm::vec3(center.x, 0.5f, center.z));
        railModel = glm::rotate(railModel, yaw, glm::vec3(0.0f, 1.0f, 0.0f));
        railModel = glm::scale(railModel, glm::vec3(0.5f, 0.2f, length));
        
        glUniformMatrix4fv(colorShader->loc_model_matrix, 1, GL_FALSE, glm::value_ptr(railModel));
        glUniform3f(colorLoc, 0.6f, 0.6f, 0.6f);
        meshes.at("rail_cube")->Render();
    }
    
    glm::vec3 centralPos = railNodes[centralNodeIndex].position + centralStationOffset;
    glm::mat4 centralModel(1.0f);
    centralModel = glm::translate(centralModel, glm::vec3(centralPos.x, 1.0f, centralPos.z));
    centralModel = glm::scale(centralModel, glm::vec3(4.0f, 0.5f, 4.0f));
    glUniformMatrix4fv(colorShader->loc_model_matrix, 1, GL_FALSE, glm::value_ptr(centralModel));
    glUniform3f(colorLoc, centralStationColor.r, centralStationColor.g, centralStationColor.b);
    meshes.at("ground_cube")->Render();
    
    const array<const char *, 3> minimapMeshes = { "station_red", "station_blue", "station_yellow" };
    for (size_t i = 0; i < resourceStations.size(); ++i) {
        const ResourceStation &station = resourceStations[i];
        glm::vec3 pos = railNodes[station.nodeIndex].position;
        glm::mat4 stationModel(1.0f);
        stationModel = glm::translate(stationModel, glm::vec3(pos.x, 1.0f, pos.z));
        stationModel = glm::scale(stationModel, glm::vec3(3.0f, 0.5f, 3.0f));
        glUniformMatrix4fv(colorShader->loc_model_matrix, 1, GL_FALSE, glm::value_ptr(stationModel));
        glm::vec3 col = station.available ? station.color : glm::vec3(0.4f);
        glUniform3f(colorLoc, col.r, col.g, col.b);
        meshes.at(minimapMeshes[i % 3])->Render();
    }
    
    glm::vec3 trainPos = train.GetPosition();
    glm::vec3 trainFwd = train.GetForward();
    float trainYaw = atan2(trainFwd.x, trainFwd.z);
    glm::mat4 trainModel(1.0f);
    trainModel = glm::translate(trainModel, glm::vec3(trainPos.x, 2.0f, trainPos.z));
    trainModel = glm::rotate(trainModel, trainYaw, glm::vec3(0.0f, 1.0f, 0.0f));
    trainModel = glm::scale(trainModel, glm::vec3(2.0f, 0.5f, 3.0f));
    glUniformMatrix4fv(colorShader->loc_model_matrix, 1, GL_FALSE, glm::value_ptr(trainModel));
    glUniform3f(colorLoc, 1.0f, 1.0f, 0.0f);
    meshes.at("station_yellow")->Render();

    glViewport(0, 0, resolution.x, resolution.y);
}

void TerenEGC::DrawGameOverScreen() const
{
    if (!gameOver || !textRenderer) {
        return;
    }
    
    glm::ivec2 resolution = window->GetResolution();
    float centerX = resolution.x / 2.0f;
    float centerY = resolution.y / 2.0f;
    
    vector<string> lines = {
        "Press R to restart",
        "Orders delivered: " + to_string(commandsDelivered),
        commandFailed ? "Time expired!" : "Command not completed!",
        "GAME OVER"
    };
    float y = centerY + 70.0f;
    for (size_t i = 0; i < lines.size(); ++i) {
        float scale = (i == lines.size() - 1) ? 2.0f : 1.0f + 0.2f * (lines.size() - i - 1);
        glm::vec3 color = (i == lines.size() - 1) ? glm::vec3(0.9f, 0.2f, 0.2f) : glm::vec3(1.0f);
        textRenderer->RenderText(lines[i], centerX - 140.0f, y, scale, color);
        y -= 40.0f + scale * 8.0f;
    }
}
