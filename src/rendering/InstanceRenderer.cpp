#include "InstanceRenderer.h"
#include "shapes/Cube.h"
#include "shapes/Cone.h"
#include "shapes/Cylinder.h"
#include "shapes/Sphere.h"
#include <algorithm>
#include <iostream>
#include <glm/gtc/type_ptr.hpp>
GPUMesh* InstanceRenderer::meshForPrimitive(PrimitiveType type) {
    switch (type) {
    case PrimitiveType::PRIMITIVE_CUBE:     return &m_meshes[0];
    case PrimitiveType::PRIMITIVE_CONE:     return &m_meshes[1];
    case PrimitiveType::PRIMITIVE_CYLINDER: return &m_meshes[2];
    case PrimitiveType::PRIMITIVE_SPHERE:   return &m_meshes[3];
    default: return nullptr;  // custom meshes are not part of this milestone
    }
}

void InstanceRenderer::rebuildMeshes(int p1, int p2) {
    p1 = std::max(1, p1);
    p2 = std::max(3, p2);
    if (m_meshParam1 == p1 && m_meshParam2 == p2) return;

    Cube cube;
    cube.updateParams(p1, p2);
    m_meshes[0].upload(cube.generateShape());

    Cone cone;
    cone.updateParams(p1, p2);
    m_meshes[1].upload(cone.generateShape());

    Cylinder cylinder;
    cylinder.updateParams(p1, p2);
    m_meshes[2].upload(cylinder.generateShape());

    Sphere sphere;
    sphere.updateParams(std::max(2, p1), p2);
    m_meshes[3].upload(sphere.generateShape());

    m_meshParam1 = p1;
    m_meshParam2 = p2;
    std::cout << "Updated 4 primitive GPU meshes (P1=" << p1
              << ", P2=" << p2 << ")\n";
}

void InstanceRenderer::rebuild(const RenderData& scene, const TextureManager& textures, size_t texturedCount) {
    std::array<std::vector<InstanceData>, 4> batches;
    for (const auto& shape : scene.shapes) {
        if (textures.requiresIndividualDraw(shape)) continue; // Separate textured draw pass.
        GPUMesh* mesh = meshForPrimitive(shape.primitive.type);
        if (!mesh) continue;
        InstanceData data{};
        const glm::mat3 normal = glm::transpose(glm::inverse(glm::mat3(shape.ctm)));
        const auto& mat = shape.primitive.material;
        std::copy_n(glm::value_ptr(shape.ctm), 16, data.begin());
        // Copy columns explicitly so the GPU layout does not depend on GLM padding.
        for (int col = 0; col < 3; ++col)
            for (int row = 0; row < 3; ++row)
                data[16 + 3 * col + row] = normal[col][row];
        for (int i = 0; i < 3; ++i) {
            data[25 + i] = mat.cAmbient[i];
            data[28 + i] = mat.cDiffuse[i];
            data[31 + i] = mat.cSpecular[i];
        }
        data[34] = mat.shininess;
        batches[mesh - m_meshes.data()].push_back(data);
    }
    size_t instances = 0, draws = 0;
    for (size_t i = 0; i < batches.size(); ++i) {
        m_meshes[i].uploadInstances(batches[i]);
        instances += batches[i].size();
        draws += !batches[i].empty();
    }
    std::cout << "Instance batches: " << instances + texturedCount << " objects; ordinary draws="
              << instances + texturedCount << "; instanced draws=" << draws + texturedCount << std::endl;
}

void InstanceRenderer::render() const {
    for (const auto& mesh : m_meshes) mesh.drawInstanced();
}
void InstanceRenderer::destroy() {
    for (auto& mesh : m_meshes) mesh.destroy();
    m_meshParam1 = m_meshParam2 = -1;
}

