#include "shader.h"
#include "shaderloader.h"

#include <algorithm>

static const int MAX_LIGHTS = 8;

void Shader::load(const char *vertPath, const char *fragPath) {
    m_id = ShaderLoader::createShaderProgram(vertPath, fragPath);
}

void Shader::use() const {
    glUseProgram(m_id);
}

void Shader::unuse() const {
    glUseProgram(0);
}

void Shader::destroy() {
    glDeleteProgram(m_id);
    m_id = 0;
}

GLint Shader::loc(const std::string &name) const {
    return glGetUniformLocation(m_id, name.c_str());
}

void Shader::setInt(const std::string &name, int v) const {
    glUniform1i(loc(name), v);
}

void Shader::setFloat(const std::string &name, float v) const {
    glUniform1f(loc(name), v);
}

void Shader::setVec3(const std::string &name, const glm::vec3 &v) const {
    glUniform3fv(loc(name), 1, &v[0]);
}

void Shader::setMat3(const std::string &name, const glm::mat3 &m) const {
    glUniformMatrix3fv(loc(name), 1, GL_FALSE, &m[0][0]);
}

void Shader::setMat4(const std::string &name, const glm::mat4 &m) const {
    glUniformMatrix4fv(loc(name), 1, GL_FALSE, &m[0][0]);
}

void Shader::setGlobals(const SceneGlobalData &global) const {
    setFloat("k_a", global.ka);
    setFloat("k_d", global.kd);
    setFloat("k_s", global.ks);
}

void Shader::setMaterial(const SceneMaterial &material) const {
    setVec3("c_ambient", glm::vec3(material.cAmbient));
    setVec3("c_diffuse", glm::vec3(material.cDiffuse));
    setVec3("c_specular", glm::vec3(material.cSpecular));
    setFloat("shininess", material.shininess);
}

void Shader::setLights(const std::vector<SceneLightData> &lights) const {
    int n = std::min(int(lights.size()), MAX_LIGHTS);
    setInt("num_lights", n);

    for (int i = 0; i < n; i++) {
        const SceneLightData &light = lights[i];
        std::string l = "lights[" + std::to_string(i) + "].";

        setInt(l + "type", int(light.type));
        setVec3(l + "color", glm::vec3(light.color));
        setVec3(l + "function", light.function);
        setVec3(l + "pos", glm::vec3(light.pos));
        setVec3(l + "dir", glm::vec3(light.dir));
        setFloat(l + "penumbra", light.penumbra);
        setFloat(l + "angle", light.angle);
    }
}
