#include "ParticleRenderer.h"
#include "utils/shaderloader.h"
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
void ParticleRenderer::initialize() {
    m_program=ShaderLoader::createShaderProgram(":/resources/shaders/particle.vert",":/resources/shaders/particle.frag");
    m_citySnowProgram=ShaderLoader::createShaderProgram(":/resources/shaders/city_snow.vert",":/resources/shaders/particle.frag");
    glGenVertexArrays(1,&m_citySnowVao);
    const float quad[]={-.5f,-.5f,.5f,-.5f,.5f,.5f,-.5f,-.5f,.5f,.5f,-.5f,.5f};
    glGenVertexArrays(1,&m_vao); glBindVertexArray(m_vao);
    glGenBuffers(1,&m_quad); glBindBuffer(GL_ARRAY_BUFFER,m_quad);
    glBufferData(GL_ARRAY_BUFFER,sizeof(quad),quad,GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,nullptr);
    glGenBuffers(1,&m_instances); glBindBuffer(GL_ARRAY_BUFFER,m_instances);
    for (GLuint i=1;i<=4;++i) {
        const int components[]={3,4,1,3}; const size_t offsets[]={0,3,7,8};
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i,components[i-1],GL_FLOAT,GL_FALSE,sizeof(Instance),reinterpret_cast<void*>(offsets[i-1]*sizeof(float)));
        glVertexAttribDivisor(i,1);
    }
    glBindVertexArray(0); glBindBuffer(GL_ARRAY_BUFFER,0);
}
void ParticleRenderer::draw(const std::vector<Instance>& batch) {
    if (batch.empty()) return;
    glBindBuffer(GL_ARRAY_BUFFER,m_instances);
    if (batch.size()>m_capacity) m_capacity=std::max(batch.size(),m_capacity*2);
    // Orphan old storage so GPU reads need not stall the CPU upload.
    glBufferData(GL_ARRAY_BUFFER,m_capacity*sizeof(Instance),nullptr,GL_STREAM_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER,0,batch.size()*sizeof(Instance),batch.data());
    glDrawArraysInstanced(GL_TRIANGLES,0,6,static_cast<GLsizei>(batch.size()));
}
void ParticleRenderer::render(const ParticleSystem& system,const Camera& camera,float nearPlane,float farPlane) {
    if (!m_program || system.particles().empty()) return;
    const auto view=camera.getViewMatrix(), proj=camera.getProjMatrix();
    m_sparks.clear(); m_snow.clear();
    for (const auto& p:system.particles()) {
        float remaining=std::clamp(1.f-p.age/p.lifetime,0.f,1.f);
        float alpha=p.kind==ParticleKind::Snow ? .8f*std::min(1.f,remaining*50.f) : remaining;
        const bool rain=p.kind==ParticleKind::Rain;
        const auto v=view*glm::vec4(p.velocity,0.f);
        if (rain) alpha=.8f;
        // Center is the leading end of the streak. Trail extends opposite velocity.
        Instance data={p.position.x,p.position.y,p.position.z,p.color.r,p.color.g,p.color.b,alpha,p.size,
                       v.x,v.y,rain ? system.config().rainLength : 0.f};
        ((p.kind==ParticleKind::Snow || rain) ? m_snow : m_sparks).push_back(data);
    }
    // Snow uses ordinary alpha blending; sort by camera-space depth.
    // Cache depth once per instance, rather than multiplying matrices inside comparisons.
    struct DepthIndex { float depth; size_t index; };
    std::vector<DepthIndex> order; order.reserve(m_snow.size());
    for (size_t i=0;i<m_snow.size();++i) { const auto& x=m_snow[i]; order.push_back({(view*glm::vec4(x[0],x[1],x[2],1)).z,i}); }
    std::sort(order.begin(),order.end(),[](const auto& a,const auto& b){return a.depth<b.depth;});
    std::vector<Instance> sorted; sorted.reserve(order.size());
    for (const auto& item:order) sorted.push_back(m_snow[item.index]);
    m_snow.swap(sorted);
    GLboolean depthWrite; glGetBooleanv(GL_DEPTH_WRITEMASK,&depthWrite);
    GLboolean blend=glIsEnabled(GL_BLEND), cull=glIsEnabled(GL_CULL_FACE), depthTest=glIsEnabled(GL_DEPTH_TEST);
    GLint srcRGB,dstRGB,srcA,dstA,eqRGB,eqA,program,vao,buffer;
    glGetIntegerv(GL_BLEND_SRC_RGB,&srcRGB); glGetIntegerv(GL_BLEND_DST_RGB,&dstRGB);
    glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcA); glGetIntegerv(GL_BLEND_DST_ALPHA,&dstA);
    glGetIntegerv(GL_BLEND_EQUATION_RGB,&eqRGB); glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&eqA);
    glGetIntegerv(GL_CURRENT_PROGRAM,&program); glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buffer);
    glEnable(GL_DEPTH_TEST); glDepthMask(GL_FALSE); glEnable(GL_BLEND); glDisable(GL_CULL_FACE);
    glBlendEquation(GL_FUNC_ADD); glUseProgram(m_program); glBindVertexArray(m_vao);
    glUniformMatrix4fv(glGetUniformLocation(m_program,"view"),1,GL_FALSE,glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(m_program,"projection"),1,GL_FALSE,glm::value_ptr(proj));
    glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE,GL_ZERO,GL_ONE); draw(m_sparks);
    glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ZERO,GL_ONE); draw(m_snow);
    glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,buffer); glUseProgram(program);
    glBlendFuncSeparate(srcRGB,dstRGB,srcA,dstA); glBlendEquationSeparate(eqRGB,eqA); glDepthMask(depthWrite);
    if (!blend) glDisable(GL_BLEND); if (cull) glEnable(GL_CULL_FACE); if (!depthTest) glDisable(GL_DEPTH_TEST);
}
void ParticleRenderer::renderCityWeather(const ParticleSystem& system,const Camera& camera,float elapsed,GLuint heightTexture) {
    const auto& cfg=system.config();
    const bool snow=cfg.snow && cfg.snowIntensity>0.f;
    const bool rain=cfg.rain && cfg.rainIntensity>0.f;
    if (!m_citySnowProgram || (!snow && !rain)) return;
    GLboolean depthWrite; glGetBooleanv(GL_DEPTH_WRITEMASK,&depthWrite);
    GLboolean blend=glIsEnabled(GL_BLEND), cull=glIsEnabled(GL_CULL_FACE), depth=glIsEnabled(GL_DEPTH_TEST);
    GLint program,vao,src,dst,sa,da,eq,ea;
    glGetIntegerv(GL_CURRENT_PROGRAM,&program); glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);
    glGetIntegerv(GL_BLEND_SRC_RGB,&src); glGetIntegerv(GL_BLEND_DST_RGB,&dst); glGetIntegerv(GL_BLEND_SRC_ALPHA,&sa); glGetIntegerv(GL_BLEND_DST_ALPHA,&da);
    glGetIntegerv(GL_BLEND_EQUATION_RGB,&eq); glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&ea);
    glEnable(GL_DEPTH_TEST); glDepthMask(GL_FALSE); glDisable(GL_CULL_FACE); glEnable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD); glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ZERO,GL_ONE);
    glUseProgram(m_citySnowProgram); glBindVertexArray(m_citySnowVao);
    auto u=[&](const char* name){return glGetUniformLocation(m_citySnowProgram,name);};
    glUniformMatrix4fv(u("view"),1,GL_FALSE,glm::value_ptr(camera.getViewMatrix()));
    glUniformMatrix4fv(u("projection"),1,GL_FALSE,glm::value_ptr(camera.getProjMatrix()));
    glUniform3fv(u("cameraPos"),1,glm::value_ptr(camera.getPos()));
    GLint activeTex,previousHeight;glGetIntegerv(GL_ACTIVE_TEXTURE,&activeTex);glActiveTexture(GL_TEXTURE4);glGetIntegerv(GL_TEXTURE_BINDING_2D,&previousHeight);glBindTexture(GL_TEXTURE_2D,heightTexture);glUniform1i(u("terrainHeight"),4);glUniform1i(u("hasTerrain"),heightTexture!=0);
    glUniform1f(u("elapsed"),elapsed);
    glUniform1f(u("rainSpeed"),cfg.rainSpeed);
    glUniform1f(u("rainWidth"),cfg.rainWidth);
    glUniform1f(u("rainLength"),cfg.rainLength);
    glUniform1f(u("rainWind"),cfg.rainWind);
    auto drawWeather=[&](int mode,float intensity) {
        glUniform1i(u("rainMode"),mode); glUniform1f(u("intensity"),intensity);
        glUniform1i(u("layer"),1); glDrawArraysInstanced(GL_TRIANGLES,0,6,96*32*16);
        glUniform1i(u("layer"),0); glDrawArraysInstanced(GL_TRIANGLES,0,6,9*9*64);
    };
    if (rain) drawWeather(1,cfg.rainIntensity);
    if (snow) drawWeather(0,cfg.snowIntensity);
    glBindTexture(GL_TEXTURE_2D,previousHeight);glActiveTexture(activeTex);
    glBindVertexArray(vao); glUseProgram(program); glDepthMask(depthWrite);
    glBlendFuncSeparate(src,dst,sa,da); glBlendEquationSeparate(eq,ea);
    if (!blend) glDisable(GL_BLEND); if(cull) glEnable(GL_CULL_FACE); if(!depth) glDisable(GL_DEPTH_TEST);
}
void ParticleRenderer::destroy() {
    if(m_citySnowVao) glDeleteVertexArrays(1,&m_citySnowVao);
    if(m_citySnowProgram) glDeleteProgram(m_citySnowProgram);
    m_citySnowVao=m_citySnowProgram=0;
    if (m_instances) glDeleteBuffers(1,&m_instances);
    if (m_quad) glDeleteBuffers(1,&m_quad);
    if (m_vao) glDeleteVertexArrays(1,&m_vao);
    if (m_program) glDeleteProgram(m_program);
    m_instances=m_quad=m_vao=m_program=0; m_capacity=0;
}
