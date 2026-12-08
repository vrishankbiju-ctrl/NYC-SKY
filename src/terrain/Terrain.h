#pragma once
#include "utils/mesh.h"
#include "utils/shader.h"
#include "camera/camera.h"
#include <vector>
#include <array>
#include <QImage>
class Terrain {
public:
    bool init();
    void destroy();
    void draw(const Camera& camera,float snow) const;
    float height(float x,float z) const;
    float ground(float x,float z) const;
    GLuint heightTexture() const {return m_heightTex;}
    bool ready() const { return m_ready; }
    void beginReflection();
    void endReflection();
    GLuint reflection() const {return m_maskTex?m_reflection:0;}
private:
    struct Chunk { std::array<Mesh,3> meshes; glm::vec3 center; float radius; bool coastal=false; };
    std::vector<Chunk> m_chunks;
    Mesh m_tree,m_backing;
    GLuint m_treeInstances=0; GLsizei m_treeCount=0;
    Shader m_shader;
    std::vector<float> m_heights;
    QImage m_mask,m_cover;
    GLuint m_maskTex=0,m_coverTex=0,m_heightTex=0;
    GLuint m_pavementTex=0,m_pavementNormalTex=0;
    GLuint m_fbo=0,m_reflection=0,m_depth=0;
    GLint m_previousFbo=0,m_viewport[4]{};
    bool m_ready=false;
};
