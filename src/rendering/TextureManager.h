#pragma once
#include <GL/glew.h>
#include "utils/sceneparser.h"
#include <unordered_map>
#include <string>
class TextureManager {
public:
    void clear();
    GLuint load(const std::string& filename);
    GLuint textureForShape(const RenderShapeData& shape) const;
    GLuint normalForShape(const RenderShapeData& shape) const;
    bool hasSurfaceMap(const RenderShapeData& shape) const {
        return textureForShape(shape) || normalForShape(shape);
    }
    bool requiresIndividualDraw(const RenderShapeData& shape) const {
        return shape.primitive.material.textureMap.filename == ":/scenefiles/textures/scroll_water.png" || hasSurfaceMap(shape) || glm::determinant(glm::mat3(shape.ctm)) < 0.f;
    }
private:
    std::unordered_map<std::string, GLuint> m_textures;
};
