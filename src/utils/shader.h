#pragma once

#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "utils/scenedata.h"

//shader program and uniform setters
class Shader
{
public:
    void load(const char *vertPath, const char *fragPath);
    void use() const;
    void unuse() const;
    void destroy();

    void setInt(const std::string &name, int v) const;
    void setFloat(const std::string &name, float v) const;
    void setVec3(const std::string &name, const glm::vec3 &v) const;
    void setMat3(const std::string &name, const glm::mat3 &m) const;
    void setMat4(const std::string &name, const glm::mat4 &m) const;

    void setGlobals(const SceneGlobalData &global) const;
    void setMaterial(const SceneMaterial &material) const;
    void setLights(const std::vector<SceneLightData> &lights) const;

private:
    GLint loc(const std::string &name) const;

    GLuint m_id = 0;
};
