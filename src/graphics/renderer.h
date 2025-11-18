#pragma once

#include "camera.h"
#include "framebuffer.h"
#include "model.h"
#include "portal.h"
#include "shader_m.h"
#include "skybox.h"
#include <tuple>

struct RotateAxis {
    constexpr static glm::vec3 X {1.0f, 0.0f, 0.0f};
    constexpr static glm::vec3 Y {0.0f, 1.0f, 0.0f};
    constexpr static glm::vec3 Z {0.0f, 0.0f, 1.0f};
};

struct DirectionalLight {
    glm::vec3 directionalLightDir;
    glm::vec3 directionalLightAmbient;
    glm::vec3 directionalLightDiffuse;
    glm::vec3 directionalLightSpecular;
};

class Renderer {
public:
    Renderer(Camera& InCamera) : camera(InCamera){
        MVPTransform();
        // TODO remove this
        portal.InitLocation(glm::vec3(-2.0f, 1.0f, 0.0f), glm::vec3(-2.0f, 1.0f, 2.0f), camera.Position);

        // lights
        glm::vec3 lightColor(1.0f, 1.0f, 1.0f);
        glm::vec3 diffuseColor = lightColor   * glm::vec3(0.5f); 
        glm::vec3 ambientColor = diffuseColor * glm::vec3(0.2f);

        directionalLight.directionalLightDir = {0.0f, -1.0f, 0.2f};
        directionalLight.directionalLightAmbient = {ambientColor};
        directionalLight.directionalLightDiffuse = {diffuseColor};
        directionalLight.directionalLightSpecular = {1.0f, 1.0f, 1.0f};
    }
    ~Renderer() = default;

    inline Camera& GetMainCamera() { return camera; }

    inline Portal& GetPortal() { return portal; }
    inline DirectionalLight& GetDirectionalLight() { return directionalLight; }

    void RenderFrameBuffer(const FrameBuffer& framebufferBlue, const FrameBuffer& framebufferOrange) {
        glEnable(GL_DEPTH_TEST); // enable depth testing (is disabled for rendering screen-space quad)

        // blue portal framebuffer
        // blit multisampled buffers
        glBindFramebuffer(GL_FRAMEBUFFER, framebufferBlue.GetFrameBuffer());

        ClearScene();

        auto MVPMatricesBlue = portal.GetOrangeMVPMatricies();

        RenderBaseScene(std::get<0>(MVPMatricesBlue), std::get<1>(MVPMatricesBlue), std::get<2>(MVPMatricesBlue));
        RenderPortal(std::get<0>(MVPMatricesBlue), std::get<1>(MVPMatricesBlue), std::get<2>(MVPMatricesBlue));
        RenderSkybox(std::get<1>(MVPMatricesBlue), std::get<2>(MVPMatricesBlue));

        if (framebufferBlue.IsEnableMsaa()) {
            glBindFramebuffer(GL_READ_FRAMEBUFFER, framebufferBlue.GetFrameBuffer());
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, framebufferBlue.GetIntermediateFBO());
            glBlitFramebuffer(0, 0, SCR_WIDTH, SCR_HEIGHT, 0, 0, SCR_WIDTH, SCR_HEIGHT, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        }

        // orange portal framebuffer
        glBindFramebuffer(GL_FRAMEBUFFER, framebufferOrange.GetFrameBuffer());

        ClearScene();

        auto MVPMatricesOrange = portal.GetBlueMVPMatricies();

        RenderBaseScene(std::get<0>(MVPMatricesOrange), std::get<1>(MVPMatricesOrange), std::get<2>(MVPMatricesOrange));
        RenderPortal(std::get<0>(MVPMatricesOrange), std::get<1>(MVPMatricesOrange), std::get<2>(MVPMatricesOrange));
        RenderSkybox(std::get<1>(MVPMatricesOrange), std::get<2>(MVPMatricesOrange));

        if (framebufferOrange.IsEnableMsaa()) {
            glBindFramebuffer(GL_READ_FRAMEBUFFER, framebufferOrange.GetFrameBuffer());
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, framebufferOrange.GetIntermediateFBO());
            glBlitFramebuffer(0, 0, SCR_WIDTH, SCR_HEIGHT, 0, 0, SCR_WIDTH, SCR_HEIGHT, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        }
    }

    void RenderScene(unsigned int textureColorBufferBlue, unsigned int textureColorBufferOrange) {

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glEnable(GL_DEPTH_TEST);

        ClearScene();
        MVPTransform();

        // don't forget to enable shader before setting uniforms
        // sceneShader.use();
        //
        // sceneShader.setMat4("projection", projection);
        // sceneShader.setMat4("view", view);

        RenderBaseScene(model, view, projection);
        RenderPortalWithTexture(textureColorBufferBlue, textureColorBufferOrange);
        RenderSkybox(view, projection);
    }

private:
    const unsigned int SCR_WIDTH = 1280;
    const unsigned int SCR_HEIGHT = 960;
    glm::mat4 model;
    glm::mat4 view;
    glm::mat4 projection;

    // camera reference
    Camera& camera;

    Shader sceneShader {"res/shader/model_loading.vert", "res/shader/model_loading.frag"};
    Shader portalShader {"res/shader/portal.vert", "res/shader/portal.frag"};

    SkyBox skybox;
    Model wall {"res/model/wall.glb"};
    Model grass {"res/model/grass.glb"};
    Portal portal;
    Model flybot {"res/model/flybot.glb"};

    glm::vec3 wallLocations[9] {
        glm::vec3(-2.0f, 0.0f,  2.0f),
        glm::vec3( 0.0f, 0.0f,  2.0f),
        glm::vec3( 2.0f, 0.0f,  2.0f),
        glm::vec3(-2.0f, 0.0f,  0.0f),
        glm::vec3( 0.0f, 0.0f,  0.0f),
        glm::vec3( 2.0f, 0.0f,  0.0f),
        glm::vec3(-2.0f, 0.0f, -2.0f),
        glm::vec3( 0.0f, 0.0f, -2.0f),
        glm::vec3( 2.0f, 0.0f, -2.0f)
    };

    tuple<glm::vec3, float> grassLNRs[3] {
        {glm::vec3(0.0f, 0.0f, 0.0f), 0.0f},
        {glm::vec3(2.0f, 0.0f, 2.0f), -35.0f},
        {glm::vec3(-2.0f, 0.0f, 3.0f), -23.0f}
    };

    DirectionalLight directionalLight;




    // ===========FUNCTIONS=============
    void MVPTransform() {
        model = glm::mat4(1.0f);
        view = camera.GetViewMatrix();
        projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 200.0f);
    }

    void ClearScene() {
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    }

    void RenderBaseScene(const glm::mat4& InModel, const glm::mat4& InView, const glm::mat4& InProjection) {
        sceneShader.use();
        sceneShader.setMat4("view", InView);
        sceneShader.setMat4("projection", InProjection);

        for (const auto& wallLocation : wallLocations) {
            glm::mat4 tempModel = glm::translate(InModel, wallLocation);
            SetSceneShader(tempModel);
            wall.Draw(sceneShader);
        }

        for (const auto& [grassLocation, grassRotation] : grassLNRs) {
            glm::mat4 tempModel = glm::translate(InModel, grassLocation);
            tempModel = glm::rotate(tempModel, glm::radians(grassRotation), glm::vec3(0.0f, 1.0, 0.0f));
            SetSceneShader(tempModel);
            grass.Draw(sceneShader);
        }

        {
            glm::mat4 tempModel = glm::translate(InModel, mFlybotLocation);

            tempModel = glm::rotate(tempModel, glm::radians(mFlybotRotation.x), RotateAxis::X);
            tempModel = glm::rotate(tempModel, glm::radians(mFlybotRotation.y), RotateAxis::Y);
            tempModel = glm::rotate(tempModel, glm::radians(mFlybotRotation.z), RotateAxis::Z);

            // tempModel = glm::rotate(tempModel, )
            SetSceneShader(tempModel);
            flybot.Draw(sceneShader);
        }
    }

    void RenderPortal(const glm::mat4& InModel, const glm::mat4& InView, const glm::mat4& InProjection) {
        portal.UpdateBlueCamera(camera.Position);
        portal.UpdateOrangeCamera(camera.Position);

        portalShader.use();
        portalShader.setMat4("projection", InProjection);
        portalShader.setMat4("view", InView);

        {
            glm::mat4 tempModel = glm::translate(model, portal.GetBlueLocation());
            portalShader.setMat4("model", tempModel);
            portal.DrawBluePortal(portalShader);
        }
        {
            glm::mat4 tempModel = glm::translate(model, portal.GetOrangeLocation());
            portalShader.setMat4("model", tempModel);
            portal.DrawOrangePortal(portalShader);
        }

    }

    void RenderPortalWithTexture(unsigned int textureColorBufferBlue, unsigned int textureColorBufferOrange) {
        portalShader.use();
        portalShader.setMat4("projection", projection);
        portalShader.setMat4("view", view);

        glm::mat4 tempModel = glm::translate(model, portal.GetBlueLocation());
        portalShader.setMat4("model", tempModel);

        portal.BindBlueRenderTex(textureColorBufferOrange);
        portal.DrawBluePortal(portalShader);
        portal.UnBindBlueRenderTex();

        tempModel = glm::translate(model, portal.GetOrangeLocation());
        portalShader.setMat4("model", tempModel);
        portal.BindOrangeRenderTex(textureColorBufferBlue);
        portal.DrawOrangePortal(portalShader);
        portal.UnBindOrangeRenderTex();

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    void RenderSkybox(const glm::mat4& InView, const glm::mat4& InProjection) {
        glm::mat4 skyboxView = glm::mat4(glm::mat3(InView)); // remove translation from the view matrix
        skybox.Draw(skyboxView, InProjection);
    }

    void SetSceneShader(const glm::mat4& model) {
        sceneShader.setMat4("model", model);
        sceneShader.setVec3("camPos", camera.Position);
        sceneShader.setVec3("dirLight.direction", directionalLight.directionalLightDir);
        sceneShader.setVec3("dirLight.ambient", directionalLight.directionalLightAmbient);
        sceneShader.setVec3("dirLight.diffuse", directionalLight.directionalLightDiffuse);
        sceneShader.setVec3("dirLight.specular", directionalLight.directionalLightSpecular);

        sceneShader.setFloat("material.shininess", 64.0f);
    }


public:
    glm::vec3 mFlybotLocation {0.0f, -1.2f, -1.0f};
    glm::vec3 mFlybotRotation {0.0f, 0.0f, 0.0f};
};
