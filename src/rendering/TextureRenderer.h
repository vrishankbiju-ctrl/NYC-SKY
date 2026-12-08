#pragma once
#include <GL/glew.h>
#include "utils/sceneparser.h"
#include "TextureManager.h"
#include "InstanceRenderer.h"
#include "PhongShader.h"
#include <vector>
class TextureRenderer {
public:
    void rebuild(const RenderData& scene);
    void destroy();
    bool update(float dt);
    void togglePaused() { m_scrollPaused = !m_scrollPaused; }
    void toggleEnabled() { m_enableTextures = !m_enableTextures; }
    void toggleNormals() { m_enableNormals = !m_enableNormals; }
    void resetTime() { m_scrollTime = 0.0; }
    void setPaused(bool paused) { m_scrollPaused = paused; }
    void setEnabled(bool enabled) { m_enableTextures = enabled; }
    void setNormals(bool enabled) { m_enableNormals = enabled; }
    const TextureManager& textures() const { return m_textures; }
    size_t count() const { return m_texturedShapes.size(); }
    void setReflection(GLuint texture) { m_reflection=texture; }
    void prepare(const PhongShader& shader) const;
    void render(const RenderData& scene, InstanceRenderer& meshes, const PhongShader& shader, bool instanced) const;
private:
    TextureManager m_textures;
    GLuint m_waterMask=0,m_reflection=0;
    std::vector<size_t> m_texturedShapes;
    bool m_scrollPaused = false, m_enableTextures = true;
    bool m_enableNormals = true;
    double m_scrollTime = 0.0;
};
