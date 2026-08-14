#pragma once
#include <vector>
#include "ce/ce_types.hpp"
#include <glm/glm.hpp>

namespace MeshGenerator
{
    std::vector<ce::VertexPBR> generateCylinder(float radius, float height, int slices);
    std::vector<ce::VertexPBR> generateCube(float size);
    std::vector<ce::VertexPBR> generateSphere(float radius, int rings, int sectors);
}