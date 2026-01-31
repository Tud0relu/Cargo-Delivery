#include "lab_m1/Tema2/Tema2.h"

#include "lab_m1/Tema2/Constants.h"
#include "lab_m1/Tema2/Mountain.h"

using namespace tema2egc_constants;

const m1::MountainPlacement m1::kMountainPlacement = {
    glm::vec3(-18.0f, -0.18f, 20.0f),
    glm::vec3(16.0f, 0.15f, 17.0f)
};

void m1::TerenEGC::DrawRiver()
{
    Shader *colorShader = shaders.at("Color");

    auto renderRiverSegment = [&](const glm::vec3 &center, const glm::vec3 &size) {
        glm::mat4 segmentMatrix(1.0f);
        segmentMatrix = glm::translate(segmentMatrix, center);
        segmentMatrix = glm::scale(segmentMatrix, size);
        RenderColoredMesh(meshes.at("river_cube"), colorShader, segmentMatrix, riverColor);
    };
    renderRiverSegment(glm::vec3(0.0f, -0.15f, -6.0f), glm::vec3(4.0f, 0.12f, 46.0f));
    renderRiverSegment(glm::vec3(8.0f, -0.15f, 17.0f), glm::vec3(24.5f, 0.12f, 4.0f));
    renderRiverSegment(glm::vec3(-9.5f, -0.15f, -11.5f), glm::vec3(17.0f, 0.12f, 4.0f));

    glm::mat4 mountainGround(1.0f);
    mountainGround = glm::translate(mountainGround, kMountainPlacement.position);
    mountainGround = glm::scale(mountainGround, kMountainPlacement.scale);
    RenderColoredMesh(meshes.at("mountain_cube"), colorShader, mountainGround, mountainColor);
}
