#include "Terrain.h"
#include <QFile>
#include <QCoreApplication>
#include <QDataStream>
#include <QJsonDocument>
#include <QJsonObject>
#include <QByteArray>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <random>
#include <iostream>
namespace {
constexpr int NX=521,NZ=321; constexpr float X0=-8000,Z0=-8000,STEP=50;
QString asset(const char* name) {QString n=QString::fromUtf8(name), p=QCoreApplication::applicationDirPath()+"/"+n;return QFile::exists(p)?p:":/resources/city/"+n;}
GLuint texture(const QImage& source, bool repeat=false, bool srgb=false) { if(source.isNull())return 0; QImage im=source.convertToFormat(QImage::Format_RGBA8888); GLuint t;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);glTexImage2D(GL_TEXTURE_2D,0,srgb?GL_SRGB8_ALPHA8:GL_RGBA8,im.width(),im.height(),0,GL_RGBA,GL_UNSIGNED_BYTE,im.constBits());glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,repeat?GL_REPEAT:GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,repeat?GL_REPEAT:GL_CLAMP_TO_EDGE);glGenerateMipmap(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,0);return t; }
QRgb sample(const QImage& im,float x,float z){if(im.isNull())return 0;return im.pixel(std::clamp(int((x-X0)/26000*im.width()),0,im.width()-1),std::clamp(int((z-Z0)/16000*im.height()),0,im.height()-1));}
void vertex(std::vector<float>& d,glm::vec3 p,glm::vec3 n){d.insert(d.end(),{p.x,p.y,p.z,n.x,n.y,n.z});}
void tri(std::vector<float>& d,glm::vec3 a,glm::vec3 b,glm::vec3 c){auto n=glm::normalize(glm::cross(b-a,c-a));vertex(d,a,n);vertex(d,b,n);vertex(d,c,n);}

}
float Terrain::height(float x,float z) const {if(m_heights.empty())return 0;float a=std::clamp((x-X0)/STEP,0.f,float(NX-1)),b=std::clamp((z-Z0)/STEP,0.f,float(NZ-1));int i=std::min(int(a),NX-2),j=std::min(int(b),NZ-2);float u=a-i,v=b-j;return glm::mix(glm::mix(m_heights[j*NX+i],m_heights[j*NX+i+1],u),glm::mix(m_heights[(j+1)*NX+i],m_heights[(j+1)*NX+i+1],u),v);}
float Terrain::ground(float x,float z) const {return qRed(sample(m_mask,x,z))>127?0.f:height(x,z);}
bool Terrain::init(){
    QFile file(asset("elevation.bin"));if(!file.open(QIODevice::ReadOnly))return false;
    QDataStream s(&file);s.setByteOrder(QDataStream::LittleEndian);s.setFloatingPointPrecision(QDataStream::SinglePrecision);char magic[4];quint32 nx,nz;if(s.readRawData(magic,4)!=4||QByteArray(magic,4)!="NYTE")return false;s>>nx>>nz;if(nx!=NX||nz!=NZ)return false;m_heights.resize(NX*NZ);for(float& h:m_heights){s>>h;if(!std::isfinite(h)){m_heights.clear();return false;}}if(s.status()!=QDataStream::Ok){m_heights.clear();return false;}
    m_mask=QImage(asset("water_mask.png"));m_cover=QImage(asset("landcover.png"));m_maskTex=texture(m_mask);m_coverTex=texture(m_cover);
    m_pavementTex=texture(QImage(asset("pavement_albedo.png")),true,true);
    m_pavementNormalTex=texture(QImage(asset("pavement_normal.png")),true);
    // Smooth the coastal transition using distance to the nearest sampled water cell.
    // Preserve inland DEM heights and never excavate land below sea level.
    if (!m_mask.isNull()) {
        const auto original=m_heights;
        std::vector<unsigned char> wet(NX*NZ,0);
        for(int j=0;j<NZ;j++) for(int i=0;i<NX;i++)
            wet[j*NX+i]=qRed(sample(m_mask,X0+i*STEP,Z0+j*STEP))>127;
        for(int j=0;j<NZ;j++) for(int i=0;i<NX;i++) {
            float d=3.f;
            for(int dz=-3;dz<=3;dz++) for(int dx=-3;dx<=3;dx++) {
                int a=i+dx,b=j+dz;
                if(a>=0&&a<NX&&b>=0&&b<NZ&&wet[b*NX+a]) d=std::min(d,std::sqrt(float(dx*dx+dz*dz)));
            }
            float t=std::clamp(d/2.5f,0.f,1.f); t=t*t*(3.f-2.f*t);
            // Near the shoreline, limit smoothing to the first 125 m.
            m_heights[j*NX+i]=glm::mix(.15f,std::max(.15f,original[j*NX+i]),t);
        }
    }
    // A continuous opaque backing prevents looking through a coastline or terrain edge.
    std::vector<float> backing;
    tri(backing,{X0,-2,Z0},{X0,-2,Z0+16000},{X0+26000,-2,Z0});
    tri(backing,{X0+26000,-2,Z0},{X0,-2,Z0+16000},{X0+26000,-2,Z0+16000});
    m_backing.setData(backing);
    std::vector<float> groundHeights=m_heights;for(int j=0;j<NZ;j++)for(int i=0;i<NX;i++)if(qRed(sample(m_mask,X0+i*STEP,Z0+j*STEP))>127)groundHeights[j*NX+i]=0;
    glGenTextures(1,&m_heightTex);glBindTexture(GL_TEXTURE_2D,m_heightTex);glTexImage2D(GL_TEXTURE_2D,0,GL_R32F,NX,NZ,0,GL_RED,GL_FLOAT,groundHeights.data());glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glBindTexture(GL_TEXTURE_2D,0);
    // Static 1 km chunks; frustum rejection avoids invisible terrain draws.
    auto pos=[&](int i,int j){float x=X0+i*STEP,z=Z0+j*STEP;return glm::vec3(x,height(x,z),z);};
    auto norm=[&](glm::vec3 p){return glm::normalize(glm::vec3(height(p.x-STEP,p.z)-height(p.x+STEP,p.z),2*STEP,height(p.x,p.z-STEP)-height(p.x,p.z+STEP)));};
    for(int j=0;j<NZ-1;j+=20)for(int i=0;i<NX-1;i+=20){
        int ei=std::min(i+20,NX-1),ej=std::min(j+20,NZ-1);
        m_chunks.emplace_back();auto& chunk=m_chunks.back();
        chunk.center=glm::vec3(X0+(i+ei)*STEP*.5f,100,Z0+(j+ej)*STEP*.5f);chunk.radius=1500;
        if(!m_mask.isNull()) {
            bool land=false,water=false;
            for(int z=j;z<=ej;z++) for(int x=i;x<=ei;x++) {
                bool wet=qRed(sample(m_mask,X0+x*STEP,Z0+z*STEP))>127;
                water|=wet; land|=!wet;
            }
            chunk.coastal=land&&water;
        }
        for(int lod=0;lod<3;lod++){
            int stride=1<<lod;std::vector<float> d;
            auto emitVertex=[&](glm::vec3 p){vertex(d,p,norm(p));};
            for(int y=j;y<ej;y+=stride)for(int x=i;x<ei;x+=stride){
                int xx=std::min(x+stride,ei),yy=std::min(y+stride,ej);
                auto a=pos(x,y),b=pos(xx,y),c=pos(x,yy),e=pos(xx,yy);
                if(lod==0 || (x!=i&&xx!=ei&&y!=j&&yy!=ej)){
                    for(auto p:{a,c,b,b,c,e})emitVertex(p);
                } else {
                    // Retain 50m samples on all chunk boundaries, so neighboring LODs meet without cracks.
                    std::vector<glm::vec3> ring;
                    auto edge=[&](int ax,int az,int bx,int bz,bool fine){int count=fine?std::max(std::abs(bx-ax),std::abs(bz-az)):1;for(int k=0;k<count;k++)ring.push_back(pos(ax+(bx-ax)*k/count,az+(bz-az)*k/count));};
                    edge(x,y,x,yy,x==i);edge(x,yy,xx,yy,yy==ej);edge(xx,yy,xx,y,xx==ei);edge(xx,y,x,y,y==j);
                    glm::vec3 mid=(a+e)*.5f;mid.y=height(mid.x,mid.z);
                    for(size_t k=0;k<ring.size();k++){emitVertex(mid);emitVertex(ring[k]);emitVertex(ring[(k+1)%ring.size()]);}
                }
            }
            chunk.meshes[lod].setData(d);
        }
    }
    // One low-poly tree mesh, instanced with a deterministic distribution in park mask.
    std::vector<float> td;for(int k=0;k<8;k++){float a=k*6.2831853f/8,b=(k+1)*6.2831853f/8;glm::vec3 p(3*std::cos(a),3,3*std::sin(a)),q(3*std::cos(b),3,3*std::sin(b));tri(td,p,glm::vec3(0,10,0),q);tri(td,p,q,glm::vec3(0,2,0));}m_tree.setData(td);
    std::vector<glm::vec3> sites;std::mt19937 rng(123);std::uniform_real_distribution<float> jitter(0,1);for(float x=X0;x<18000;x+=18)for(float z=Z0;z<8000;z+=18){float xx=x+18*jitter(rng),zz=z+18*jitter(rng);if(qGreen(sample(m_cover,xx,zz))>200&&qRed(sample(m_mask,xx,zz))<128&&sites.size()<15000)sites.emplace_back(xx,height(xx,zz),zz);}m_treeCount=GLsizei(sites.size());glGenBuffers(1,&m_treeInstances);glBindVertexArray(m_tree.vao());glBindBuffer(GL_ARRAY_BUFFER,m_treeInstances);glBufferData(GL_ARRAY_BUFFER,sites.size()*sizeof(glm::vec3),sites.data(),GL_STATIC_DRAW);glEnableVertexAttribArray(2);glVertexAttribPointer(2,3,GL_FLOAT,GL_FALSE,sizeof(glm::vec3),nullptr);glVertexAttribDivisor(2,1);glBindVertexArray(0);glBindBuffer(GL_ARRAY_BUFFER,0);
    m_shader.load(":/resources/shaders/terrain.vert",":/resources/shaders/terrain.frag");
    GLint previous;glGetIntegerv(GL_FRAMEBUFFER_BINDING,&previous);glGenFramebuffers(1,&m_fbo);glBindFramebuffer(GL_FRAMEBUFFER,m_fbo);glGenTextures(1,&m_reflection);glBindTexture(GL_TEXTURE_2D,m_reflection);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,1024,512,0,GL_RGBA,GL_FLOAT,nullptr);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,m_reflection,0);glGenRenderbuffers(1,&m_depth);glBindRenderbuffer(GL_RENDERBUFFER,m_depth);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,1024,512);glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,m_depth);if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){glDeleteTextures(1,&m_reflection);m_reflection=0;}glBindFramebuffer(GL_FRAMEBUFFER,previous);glBindTexture(GL_TEXTURE_2D,0);glBindRenderbuffer(GL_RENDERBUFFER,0);m_ready=true;return true;
}
void Terrain::draw(const Camera& camera,float snow) const {if(!m_ready)return;m_shader.use();auto vp=camera.getProjMatrix()*camera.getViewMatrix();m_shader.setMat4("vp",vp);m_shader.setFloat("snow",snow);m_shader.setInt("hasMask",m_maskTex!=0);m_shader.setInt("hasCover",m_coverTex!=0);m_shader.setInt("mask",0);m_shader.setInt("cover",1);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,m_maskTex);glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,m_coverTex);m_shader.setInt("pavementAlbedo",2);m_shader.setInt("pavementNormal",3);
    m_shader.setInt("hasPavement",m_pavementTex!=0);m_shader.setInt("hasPavementNormal",m_pavementNormalTex!=0);
    m_shader.setFloat("pavementTileSize",6.f);
    glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,m_pavementTex);
    glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,m_pavementNormalTex);
    m_shader.setInt("kind",3); m_backing.draw(); m_shader.setInt("kind",0); // conservative clip-space sphere test using extracted planes
    auto t=glm::transpose(vp);for(const auto& c:m_chunks){bool visible=true;for(int a=0;a<3;a++)for(float sign:{-1.f,1.f}){auto p=t[3]+sign*t[a];if(glm::dot(p,glm::vec4(c.center,1)) < -c.radius*glm::length(glm::vec3(p)))visible=false;}if(visible){float distance=glm::length(c.center-camera.getPos());int lod=c.coastal||distance<2200?0:distance<5500?1:2;c.meshes[lod].draw();}}
    m_shader.setInt("kind",1);glDisable(GL_CULL_FACE);glBindVertexArray(m_tree.vao());glDrawArraysInstanced(GL_TRIANGLES,0,m_tree.numVertices(),m_treeCount);glBindVertexArray(0);glEnable(GL_CULL_FACE);for(int i=3;i>=0;i--){glActiveTexture(GL_TEXTURE0+i);glBindTexture(GL_TEXTURE_2D,0);}m_shader.unuse();}
void Terrain::beginReflection(){glGetIntegerv(GL_FRAMEBUFFER_BINDING,&m_previousFbo);glGetIntegerv(GL_VIEWPORT,m_viewport);glBindFramebuffer(GL_FRAMEBUFFER,m_fbo);glViewport(0,0,1024,512);glClearColor(.025f,.035f,.065f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
void Terrain::endReflection(){glBindFramebuffer(GL_FRAMEBUFFER,m_previousFbo);glViewport(m_viewport[0],m_viewport[1],m_viewport[2],m_viewport[3]);glClearColor(0,0,0,1);}
void Terrain::destroy(){for(auto& c:m_chunks)for(auto& mesh:c.meshes)mesh.destroy();m_chunks.clear();m_tree.destroy();m_backing.destroy();m_shader.destroy();glDeleteBuffers(1,&m_treeInstances);for(GLuint t:{m_maskTex,m_coverTex,m_reflection,m_heightTex,m_pavementTex,m_pavementNormalTex})glDeleteTextures(1,&t);glDeleteFramebuffers(1,&m_fbo);glDeleteRenderbuffers(1,&m_depth);m_ready=false;}
