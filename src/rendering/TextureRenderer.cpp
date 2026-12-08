#include "TextureRenderer.h"
#include <algorithm>
#include <cmath>
#include <QFile>
#include <QCoreApplication>
#include <iostream>
void TextureRenderer::destroy() { m_textures.clear(); m_texturedShapes.clear(); m_waterMask=0; }
void TextureRenderer::rebuild(const RenderData& scene) {
    destroy();
    for (size_t i = 0; i < scene.shapes.size(); ++i) {
        const auto& shape = scene.shapes[i];
        const auto& map = shape.primitive.material.textureMap;
        const auto& normal = shape.primitive.material.normalMap;
        if (map.filename==":/scenefiles/textures/scroll_water.png") {
            const QString resource=":/resources/city/water_mask.png";
            const QString external=QCoreApplication::applicationDirPath()+"/water_mask.png";
            if (QFile::exists(external)) m_waterMask=m_textures.load(external.toStdString());
            else if (QFile::exists(resource)) m_waterMask=m_textures.load(resource.toStdString());
            else std::cerr<<"No geographic water mask; water hidden. Run tools/bake_water_mask.py and reconfigure CMake.\n";
        }
        if (map.isUsed && shape.primitive.type == PrimitiveType::PRIMITIVE_CUBE) m_textures.load(map.filename);
        if (normal.isUsed && shape.primitive.type == PrimitiveType::PRIMITIVE_CUBE) m_textures.load(normal.filename);
        if (m_textures.requiresIndividualDraw(shape)) m_texturedShapes.push_back(i);
    }
}
bool TextureRenderer::update(float dt) {
    if (m_scrollPaused || (!m_enableTextures && !m_enableNormals) || m_texturedShapes.empty()) return false;
    m_scrollTime += dt;
    return true;
}
void TextureRenderer::prepare(const PhongShader& shader) const {
    glUniform1i(glGetUniformLocation(shader.program(), "useReflection"), false);
    glUniform1i(glGetUniformLocation(shader.program(), "reflectionTexture"), 3);
    glUniform1i(glGetUniformLocation(shader.program(), "useTexture"), false);
    glUniform1i(glGetUniformLocation(shader.program(), "useWaterMask"), false);
    glUniform1i(glGetUniformLocation(shader.program(), "waterMask"), 2);
    glUniform1i(glGetUniformLocation(shader.program(), "colorTexture"), 0);
    glUniform1i(glGetUniformLocation(shader.program(), "useNormalMap"), false);
    glUniform1i(glGetUniformLocation(shader.program(), "normalTexture"), 1);
}
void TextureRenderer::render(const RenderData& scene, InstanceRenderer& meshes, const PhongShader& shader, bool instanced) const {
    shader.setInstancing(false);
    const GLuint program = shader.program();
    auto phase = [this](float speed) { double x = m_scrollTime * speed; return float(x - std::floor(x)); };
    const size_t drawCount = instanced ? m_texturedShapes.size() : scene.shapes.size();
    for (size_t i = 0; i < drawCount; ++i) {
        const auto& shape = scene.shapes[instanced ? m_texturedShapes[i] : i];
        GPUMesh* mesh = meshes.meshForPrimitive(shape.primitive.type);
        if (!mesh) continue;
        shader.setShape(shape);
        const auto& material = shape.primitive.material;
        const bool cityWater=material.textureMap.filename==":/scenefiles/textures/scroll_water.png";
        if (cityWater && !m_waterMask) continue;
        glUniform1i(glGetUniformLocation(program,"useReflection"),cityWater && m_reflection);
        if(cityWater && m_reflection){GLint vp[4];glGetIntegerv(GL_VIEWPORT,vp);glUniform2f(glGetUniformLocation(program,"reflectionViewport"),float(vp[2]),float(vp[3]));glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,m_reflection);}
        glUniform1i(glGetUniformLocation(program,"useWaterMask"),cityWater);
        if (cityWater) { glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D,m_waterMask); }
        const GLuint texture = m_textures.textureForShape(shape);
        glUniform1i(glGetUniformLocation(program, "useTexture"), m_enableTextures && texture != 0);
        if (m_enableTextures && texture) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, texture);
            glUniform2f(glGetUniformLocation(program, "textureRepeat"), material.textureMap.repeatU, material.textureMap.repeatV);
            // Wrap only the offset, not interpolated UVs, preserving mipmap derivatives.
            glUniform2f(glGetUniformLocation(program, "textureOffset"), phase(material.textureScroll.x), phase(material.textureScroll.y));
            glUniform2f(glGetUniformLocation(program, "textureOffset2"), phase(material.textureScroll2.x), phase(material.textureScroll2.y));
            glUniform1f(glGetUniformLocation(program, "textureLayerMix"), std::clamp(material.textureLayerMix, 0.f, 1.f));
            glUniform1f(glGetUniformLocation(program, "textureBlend"), std::clamp(material.blend, 0.f, 1.f));
        }
        const GLuint normal = m_textures.normalForShape(shape);
        glUniform1i(glGetUniformLocation(program, "useNormalMap"), m_enableNormals && normal != 0);
        if (m_enableNormals && normal) {
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, normal);
            glUniform2f(glGetUniformLocation(program, "normalRepeat"), material.normalMap.repeatU, material.normalMap.repeatV);
            glUniform2f(glGetUniformLocation(program, "normalOffset"), phase(material.normalScroll.x), phase(material.normalScroll.y));
            glUniform2f(glGetUniformLocation(program, "normalOffset2"), phase(material.normalScroll2.x), phase(material.normalScroll2.y));
            glUniform1f(glGetUniformLocation(program, "normalLayerMix"), std::clamp(material.normalLayerMix, 0.f, 1.f));
            glUniform1f(glGetUniformLocation(program, "normalStrength"), std::clamp(material.normalStrength, 0.f, 4.f));
        }
        bool mirrored =
            glm::determinant(glm::mat3(shape.ctm)) < 0.f;

        glFrontFace(mirrored ? GL_CW : GL_CCW);

        mesh->draw();

        glFrontFace(GL_CCW);
    }
    glUniform1i(glGetUniformLocation(program,"useWaterMask"),false);
    glUniform1i(glGetUniformLocation(program,"useReflection"),false);
    glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D,0);
    glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D,0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

