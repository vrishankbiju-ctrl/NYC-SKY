#include "TextureManager.h"
#include <QImage>
#include <iostream>
void TextureManager::clear() {
    for (const auto& entry : m_textures) {
        if (entry.second) glDeleteTextures(1, &entry.second);
    }
    m_textures.clear();
}

GLuint TextureManager::textureForShape(const RenderShapeData& shape) const {
    const auto& map = shape.primitive.material.textureMap;
    if (!map.isUsed || shape.primitive.type != PrimitiveType::PRIMITIVE_CUBE) return 0;
    auto it = m_textures.find(map.filename);
    return it == m_textures.end() ? 0 : it->second;
}

GLuint TextureManager::normalForShape(const RenderShapeData& shape) const {
    const auto& map = shape.primitive.material.normalMap;
    if (!map.isUsed || shape.primitive.type != PrimitiveType::PRIMITIVE_CUBE) return 0;
    auto it = m_textures.find(map.filename);
    return it == m_textures.end() ? 0 : it->second;
}

GLuint TextureManager::load(const std::string& filename) {
    if (!m_textures.contains(filename)) {
        QImage image(QString::fromStdString(filename));
        GLuint id = 0;
        if (image.isNull()) {
            std::cerr << "Could not load texture: " << filename << std::endl;
        } else {
            image = image.convertToFormat(QImage::Format_RGBA8888).mirrored(false, true);
            glGenTextures(1, &id);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, id);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, image.width(), image.height(),
                         0, GL_RGBA, GL_UNSIGNED_BYTE, image.constBits());
            const bool geographicMask = filename.find("water_mask.png") != std::string::npos;
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, geographicMask ? GL_CLAMP_TO_EDGE : GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, geographicMask ? GL_CLAMP_TO_EDGE : GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glGenerateMipmap(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, 0);
        }
        m_textures.emplace(filename, id);
    }
    return m_textures.at(filename);
}

