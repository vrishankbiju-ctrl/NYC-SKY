#pragma once
#include <GL/glew.h>
#include "utils/sceneparser.h"
#include "shapes/GPUMesh.h"
#include "TextureManager.h"
#include <array>
class InstanceRenderer {
public:
    void rebuildMeshes(int p1, int p2);
    void rebuild(const RenderData& scene, const TextureManager& textures, size_t texturedCount);
    GPUMesh* meshForPrimitive(PrimitiveType type);
    void render() const;
    void destroy();
private:
    std::array<GPUMesh, 4> m_meshes;
    int m_meshParam1 = -1, m_meshParam2 = -1;
};
