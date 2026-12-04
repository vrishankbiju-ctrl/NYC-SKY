#include "ShapeManager.h"

#include "shapes/Cube.h"
#include "shapes/Sphere.h"
#include "shapes/Cone.h"
#include "shapes/Cylinder.h"

ShapeManager::ShapeManager() {
    m_shapes[PrimitiveType::PRIMITIVE_CUBE]     = std::make_unique<Cube>();
    m_shapes[PrimitiveType::PRIMITIVE_SPHERE]   = std::make_unique<Sphere>();
    m_shapes[PrimitiveType::PRIMITIVE_CONE]     = std::make_unique<Cone>();
    m_shapes[PrimitiveType::PRIMITIVE_CYLINDER] = std::make_unique<Cylinder>();
}

void ShapeManager::update(int param1, int param2) {
    if (param1 == m_param1 && param2 == m_param2) return;
    m_param1 = param1;
    m_param2 = param2;

    for (auto &[type, shape] : m_shapes) {
        shape->updateParams(param1, param2);
        m_meshes[type].setData(shape->generateShape());
    }
}

//types without a mesh are skipped
void ShapeManager::draw(PrimitiveType type) const {
    auto it = m_meshes.find(type);
    if (it != m_meshes.end()) {
        it->second.draw();
    }
}

void ShapeManager::destroy() {
    for (auto &[type, mesh] : m_meshes) {
        mesh.destroy();
    }
}
