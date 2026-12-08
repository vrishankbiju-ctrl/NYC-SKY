#include "PhongShader.h"
#include "utils/shaderloader.h"
#include <array>
#include <glm/gtc/type_ptr.hpp>
void PhongShader::initialize() {
    m_shader = ShaderLoader::createShaderProgram(":/resources/shaders/surface.vert", ":/resources/shaders/surface.frag");
}
void PhongShader::destroy() { if (m_shader) glDeleteProgram(m_shader); m_shader = 0; }
void PhongShader::bind() const { glUseProgram(m_shader); }
void PhongShader::unbind() const { glUseProgram(0); }
void PhongShader::setInstancing(bool enabled) const { glUniform1i(glGetUniformLocation(m_shader, "useInstancing"), enabled); }
void PhongShader::setFrame(const Camera& camera, const RenderData& scene, float nearPlane, float farPlane) const {
    // MVP matrices, the same ones used by the existing geometry renderer.
    glm::mat4 view = camera.getViewMatrix();
    glm::mat4 projection = camera.getProjMatrix();

    glUniformMatrix4fv(glGetUniformLocation(m_shader, "view"),
                       1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(m_shader, "projection"),
                       1, GL_FALSE, glm::value_ptr(projection));

    // Global illumination coefficients are shared by every object.
    const SceneGlobalData& global = scene.globalData;
    glUniform1f(glGetUniformLocation(m_shader, "globalKa"), global.ka);
    glUniform1f(glGetUniformLocation(m_shader, "globalKd"), global.kd);
    glUniform1f(glGetUniformLocation(m_shader, "globalKs"), global.ks);

    // Use the moving camera position for correct specular highlights.
    const glm::vec3 cameraPosition = camera.getPos();
    glUniform3fv(glGetUniformLocation(m_shader, "cameraPosition"),
                 1, glm::value_ptr(cameraPosition));

    // All light types share ONE eight-element array. Keep light data in
    // world space: SceneParser has already applied each light's CTM.
    // The LightType values are POINT=0, DIRECTIONAL=1, SPOT=2.
    constexpr int MAX_LIGHTS = 8;
    std::array<GLint, MAX_LIGHTS> lightTypes{};
    std::array<GLfloat, 3 * MAX_LIGHTS> lightColors{};
    std::array<GLfloat, 3 * MAX_LIGHTS> lightPositions{};
    std::array<GLfloat, 3 * MAX_LIGHTS> lightDirections{};
    std::array<GLfloat, 3 * MAX_LIGHTS> lightAttenuations{};
    std::array<GLfloat, MAX_LIGHTS> lightAngles{};
    std::array<GLfloat, MAX_LIGHTS> lightPenumbrae{};

    int lightCount = 0;
    for (const SceneLightData& light : scene.lights) {
        if (lightCount >= MAX_LIGHTS) break;

        // A zero direction cannot define a directional/spot light.
        if (light.type != LightType::LIGHT_POINT) {
            const glm::vec3 direction(light.dir);
            if (glm::dot(direction, direction) < 1e-12f) continue;
        }

        const int i = lightCount;
        const int j = 3 * i;
        lightTypes[i] = static_cast<GLint>(light.type);

        lightColors[j]     = light.color.r;
        lightColors[j + 1] = light.color.g;
        lightColors[j + 2] = light.color.b;

        lightPositions[j]     = light.pos.x;
        lightPositions[j + 1] = light.pos.y;
        lightPositions[j + 2] = light.pos.z;

        lightDirections[j]     = light.dir.x;
        lightDirections[j + 1] = light.dir.y;
        lightDirections[j + 2] = light.dir.z;

        lightAttenuations[j]     = light.function.x;
        lightAttenuations[j + 1] = light.function.y;
        lightAttenuations[j + 2] = light.function.z;

        lightAngles[i]    = light.type == LightType::LIGHT_SPOT ? light.angle : 0.f;
        lightPenumbrae[i] = light.type == LightType::LIGHT_SPOT ? light.penumbra : 0.f;
        ++lightCount;
    }

    glUniform1i(glGetUniformLocation(m_shader, "numLights"), lightCount);
    if (lightCount > 0) {
        // Upload once per frame, not once per primitive instance.
        glUniform1iv(glGetUniformLocation(m_shader, "lightTypes[0]"),
                     lightCount, lightTypes.data());
        glUniform3fv(glGetUniformLocation(m_shader, "lightColors[0]"),
                     lightCount, lightColors.data());
        glUniform3fv(glGetUniformLocation(m_shader, "lightPositions[0]"),
                     lightCount, lightPositions.data());
        glUniform3fv(glGetUniformLocation(m_shader, "lightDirections[0]"),
                     lightCount, lightDirections.data());
        glUniform3fv(glGetUniformLocation(m_shader, "lightAttenuations[0]"),
                     lightCount, lightAttenuations.data());
        glUniform1fv(glGetUniformLocation(m_shader, "lightAngles[0]"),
                     lightCount, lightAngles.data());
        glUniform1fv(glGetUniformLocation(m_shader, "lightPenumbrae[0]"),
                     lightCount, lightPenumbrae.data());
    }

}
void PhongShader::setShape(const RenderShapeData& shape) const {
    // Per-shape transformation and properly transformed world normal.
    glUniformMatrix4fv(glGetUniformLocation(m_shader, "model"),
                       1, GL_FALSE, glm::value_ptr(shape.ctm));
    const glm::mat3 normalMatrix =
        glm::transpose(glm::inverse(glm::mat3(shape.ctm)));
    glUniformMatrix3fv(glGetUniformLocation(m_shader, "normalMatrix"),
                       1, GL_FALSE, glm::value_ptr(normalMatrix));

    // Use separate ambient/diffuse/specular colors from the parsed JSON.
    // Do not substitute a fallback diffuse color: that changes the
    // materials in the reference scenes (including ambient-only tests).
    const SceneMaterial& material = shape.primitive.material;
    const glm::vec3 ambient(material.cAmbient);
    const glm::vec3 diffuse(material.cDiffuse);
    const glm::vec3 specular(material.cSpecular);
    glUniform3fv(glGetUniformLocation(m_shader, "materialAmbient"),
                 1, glm::value_ptr(ambient));
    glUniform3fv(glGetUniformLocation(m_shader, "materialDiffuse"),
                 1, glm::value_ptr(diffuse));
    glUniform3fv(glGetUniformLocation(m_shader, "materialSpecular"),
                 1, glm::value_ptr(specular));
    glUniform1f(glGetUniformLocation(m_shader, "materialShininess"),
                material.shininess);

}

