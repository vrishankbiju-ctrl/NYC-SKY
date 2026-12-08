#include "sceneparser.h"
#include "scenefilereader.h"
#include <glm/gtx/transform.hpp>

#include <chrono>
#include <iostream>
// ts is from lab3
static void dfsSceneGraph(SceneNode node, glm::mat4 ctm, RenderData& renderData) {

    // calculate the ctm
    for (SceneTransformation* trans : node.transformations) {
        if (trans->type == TransformationType::TRANSFORMATION_TRANSLATE) {
            ctm = glm::translate(ctm, trans->translate);
        }
        else if (trans->type == TransformationType::TRANSFORMATION_SCALE) {
            ctm = glm::scale(ctm, trans->scale);
        }
        else if (trans->type == TransformationType::TRANSFORMATION_ROTATE) {
            ctm = glm::rotate(ctm, trans->angle, trans->rotate);
        }
        else if (trans->type == TransformationType::TRANSFORMATION_MATRIX) {
            ctm = ctm * trans->matrix;
        }
    }

    for (ScenePrimitive* prims : node.primitives) {
        renderData.shapes.push_back(RenderShapeData{*prims, ctm});
    }

    for (SceneLight* light : node.lights) {
        SceneLightData lightData;

        lightData.penumbra = light->penumbra;
        lightData.angle = light->angle;

        lightData.id = light->id;
        lightData.type = light->type;

        lightData.color = light->color;
        lightData.function = light->function;

        lightData.width = light->width;
        lightData.height = light->height;

        glm::vec4 posVec = ctm * glm::vec4(0.f, 0.f, 0.f, 1.f);
        glm::vec4 dirVec = ctm * glm::vec4(glm::vec3(light->dir), 0.f);

        lightData.pos = posVec;
        lightData.dir = dirVec;

        renderData.lights.push_back(lightData);
    }

    // dfs recurse
    for (SceneNode* child : node.children) {
        dfsSceneGraph(*child, ctm, renderData);
    }
}

bool SceneParser::parse(std::string filepath, RenderData &renderData) {
    ScenefileReader fileReader = ScenefileReader(filepath);
    bool success = fileReader.readJSON();
    if (!success) {
        return false;
    }

    renderData.globalData = fileReader.getGlobalData();
    renderData.cameraData = fileReader.getCameraData();
    renderData.particleConfig = fileReader.getParticleConfig();

    renderData.shapes.clear();
    renderData.lights.clear();
    dfsSceneGraph(*fileReader.getRootNode(), glm::mat4(1.f), renderData);

    return true;
}
