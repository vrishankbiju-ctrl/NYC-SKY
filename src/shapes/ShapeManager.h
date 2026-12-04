#pragma once

#include <map>
#include <memory>
#include "shapes/Shape.h"
#include "utils/mesh.h"
#include "utils/scenedata.h"

//one generator + one mesh per primitive type
class ShapeManager
{
public:
    ShapeManager();

    //re-tessellates only if the params changed
    void update(int param1, int param2);
    void draw(PrimitiveType type) const;
    void destroy();

private:
    std::map<PrimitiveType, std::unique_ptr<Shape>> m_shapes;
    std::map<PrimitiveType, Mesh> m_meshes;
    int m_param1 = -1;
    int m_param2 = -1;
};
