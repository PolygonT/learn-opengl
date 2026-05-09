#pragma once

#include "camera.h"
#include "framebuffer.h"
#include "model.h"
#include "portal.h"
#include "shader_m.h"
#include "skybox.h"
#include <tuple>
#include <vector>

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
    Renderer(Camera& InCamera, FrameBuffer& InDepthFrameBuffer) : camera(InCamera), depthFrameBufferRef(InDepthFrameBuffer) {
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

    void RenderFrameBuffer(const FrameBuffer& framebufferBlue, const FrameBuffer& framebufferOrange, glm::mat4& lightSpaceMatrix) {
        glEnable(GL_DEPTH_TEST); // enable depth testing (is disabled for rendering screen-space quad)

        // blue portal framebuffer
        // blit multisampled buffers
        glBindFramebuffer(GL_FRAMEBUFFER, framebufferBlue.GetFrameBuffer());

        ClearScene();

        auto MVPMatricesBlue = portal.GetOrangeMVPMatricies();

        sceneShader.use();
        sceneShader.setMat4("view", std::get<1>(MVPMatricesBlue));
        sceneShader.setMat4("projection", std::get<2>(MVPMatricesBlue));
        SetSceneShader(lightSpaceMatrix);
        RenderBaseScene(std::get<0>(MVPMatricesBlue), sceneShader);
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

        sceneShader.use();
        sceneShader.setMat4("view", std::get<1>(MVPMatricesOrange));
        sceneShader.setMat4("projection", std::get<2>(MVPMatricesOrange));
        SetSceneShader(lightSpaceMatrix);
        RenderBaseScene(std::get<0>(MVPMatricesOrange), sceneShader);
        RenderPortal(std::get<0>(MVPMatricesOrange), std::get<1>(MVPMatricesOrange), std::get<2>(MVPMatricesOrange));
        RenderSkybox(std::get<1>(MVPMatricesOrange), std::get<2>(MVPMatricesOrange));

        if (framebufferOrange.IsEnableMsaa()) {
            glBindFramebuffer(GL_READ_FRAMEBUFFER, framebufferOrange.GetFrameBuffer());
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, framebufferOrange.GetIntermediateFBO());
            glBlitFramebuffer(0, 0, SCR_WIDTH, SCR_HEIGHT, 0, 0, SCR_WIDTH, SCR_HEIGHT, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        }
    }

    void RenderDepthMap(const FrameBuffer& depthFrameBuffer, glm::mat4& lightSpaceMatrixRef) {
        glViewport(0, 0, depthFrameBuffer.GetWidth(), depthFrameBuffer.GetHeight());
        glEnable(GL_DEPTH_TEST);

        glm::vec3 lightPos = -directionalLight.directionalLightDir;
        lightPos *= 4;

        float near_plane = 1.0f, far_plane = 7.5f;


        glm::mat4 lightProjection = glm::ortho(-10.0f, 10.0f, -10.0f, 10.0f, near_plane, far_plane);
        glm::mat4 lightView = glm::lookAt(lightPos, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3( 0.0f, 1.0f, 0.0f));
        lightSpaceMatrixRef = lightProjection * lightView;

        shadowShader.use();
        shadowShader.setMat4("lightSpaceMatrix", lightSpaceMatrixRef);
        glBindFramebuffer(GL_FRAMEBUFFER, depthFrameBuffer.GetFrameBuffer());
        ClearScene();
        RenderBaseScene(model, shadowShader);

        // TODO this is not ok when change viewport size
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
    }

    void RenderScene(unsigned int textureColorBufferBlue, unsigned int textureColorBufferOrange, glm::mat4& lightSpaceMatrix) {
        (void)textureColorBufferBlue;
        (void)textureColorBufferOrange;

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_STENCIL_TEST);
        glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
        glClearStencil(0);

        ClearScene();
        MVPTransform();

        glStencilMask(0x00);
        glStencilFunc(GL_ALWAYS, 0, 0xFF);
        RenderSceneContent(model, view, projection, lightSpaceMatrix, false);

        RenderRecursivePortalScene(lightSpaceMatrix);

        glStencilMask(0x00);
        glStencilFunc(GL_ALWAYS, 0, 0xFF);
        RenderPortalFrames(view, projection);

        glDisable(GL_STENCIL_TEST);
    }

private:
    const unsigned int SCR_WIDTH = 1280;
    const unsigned int SCR_HEIGHT = 960;
    glm::mat4 model;
    glm::mat4 view;
    glm::mat4 projection;

    // camera reference
    Camera& camera;
    // depthFrameBuffer reference
    FrameBuffer& depthFrameBufferRef;

    Shader sceneShader {"res/shader/model_loading.vert", "res/shader/model_loading.frag"};
    Shader portalShader {"res/shader/portal.vert", "res/shader/portal.frag"};
    Shader portalMaskShader {"res/shader/portal.vert", "res/shader/portal_mask.frag"};
    Shader portalFrameShader {"res/shader/portal.vert", "res/shader/portal_frame.frag"};
    Shader shadowShader {"res/shader/shadow.vert", "res/shader/shadow.frag"};

    SkyBox skybox;
    Model wall {"res/model/wall.glb"};
    Model grass {"res/model/grass.obj"};
    Portal portal;
    Model flybot {"res/model/basic_bot.glb"};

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

    struct PortalStencilMask {
        glm::mat4 view;
        glm::mat4 projection;
        glm::vec3 portalLocation;
        bool singlePortal = false;
    };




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

    void RenderSceneContent(
        const glm::mat4& InModel,
        const glm::mat4& InView,
        const glm::mat4& InProjection,
        glm::mat4& lightSpaceMatrix,
        bool renderPortalFrames = true
    ) {
        sceneShader.use();
        sceneShader.setMat4("projection", InProjection);
        sceneShader.setMat4("view", InView);
        SetSceneShader(lightSpaceMatrix);
        RenderBaseScene(InModel, sceneShader);

        if (renderPortalFrames) {
            RenderPortalFrames(InView, InProjection);
        }

        RenderSkybox(InView, InProjection);
    }

    void RenderBaseScene(const glm::mat4& InModel, Shader& shader) {
        shader.use();

        for (const auto& wallLocation : wallLocations) {
            glm::mat4 tempModel = glm::translate(InModel, wallLocation);
            shader.setMat4("model", tempModel);
            wall.Draw(shader);
        }

        for (const auto& [grassLocation, grassRotation] : grassLNRs) {
            glm::mat4 tempModel = glm::translate(InModel, grassLocation);
            tempModel = glm::rotate(tempModel, glm::radians(grassRotation), glm::vec3(0.0f, 1.0, 0.0f));
            shader.setMat4("model", tempModel);
            grass.Draw(shader);
        }

        {
            glm::mat4 tempModel = glm::translate(InModel, mFlybotLocation);

            tempModel = glm::rotate(tempModel, glm::radians(mFlybotRotation.x), RotateAxis::X);
            tempModel = glm::rotate(tempModel, glm::radians(mFlybotRotation.y), RotateAxis::Y);
            tempModel = glm::rotate(tempModel, glm::radians(mFlybotRotation.z), RotateAxis::Z);

            // tempModel = glm::rotate(tempModel, )
            shader.setMat4("model", tempModel);
            flybot.Draw(shader);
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

    void RenderPortalMask(const glm::vec3& portalLocation, const glm::mat4& InView, const glm::mat4& InProjection) {
        portalMaskShader.use();
        portalMaskShader.setMat4("projection", InProjection);
        portalMaskShader.setMat4("view", InView);
        portalMaskShader.setMat4("model", glm::translate(model, portalLocation));
        portal.DrawBluePortal(portalMaskShader);
    }

    void RenderPortalMasks(const glm::mat4& InView, const glm::mat4& InProjection) {
        RenderPortalMask(portal.GetBlueLocation(), InView, InProjection);
        RenderPortalMask(portal.GetOrangeLocation(), InView, InProjection);
    }

    void RenderPortalFrames(const glm::mat4& InView, const glm::mat4& InProjection) {
        portal.UpdateBlueCamera(camera.Position);
        portal.UpdateOrangeCamera(camera.Position);

        portalFrameShader.use();
        portalFrameShader.setMat4("projection", InProjection);
        portalFrameShader.setMat4("view", InView);

        glm::mat4 tempModel = glm::translate(model, portal.GetBlueLocation());
        portalFrameShader.setMat4("model", tempModel);
        portal.DrawBluePortal(portalFrameShader);

        tempModel = glm::translate(model, portal.GetOrangeLocation());
        portalFrameShader.setMat4("model", tempModel);
        portal.DrawOrangePortal(portalFrameShader);
    }

    void RenderPortalStencilMask(const PortalStencilMask& mask) {
        if (mask.singlePortal) {
            RenderPortalMask(mask.portalLocation, mask.view, mask.projection);
        } else {
            RenderPortalMasks(mask.view, mask.projection);
        }
    }

    void IncrementStencilForPortalDepth(int depth, const PortalStencilMask& mask) {
        glStencilFunc(GL_EQUAL, depth - 1, 0xFF);
        glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);
        glStencilMask(0xFF);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glDepthMask(GL_FALSE);
        glDisable(GL_DEPTH_TEST);

        RenderPortalStencilMask(mask);

        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);
        glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    }

    void DecrementStencilForPortalDepth(int depth, const PortalStencilMask& mask) {
        glStencilFunc(GL_EQUAL, depth, 0xFF);
        glStencilOp(GL_KEEP, GL_KEEP, GL_DECR);
        glStencilMask(0xFF);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glDepthMask(GL_FALSE);
        glDisable(GL_DEPTH_TEST);

        RenderPortalStencilMask(mask);

        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);
        glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    }

    void ResetDepthForPortalDepth(int depth, const PortalStencilMask& mask) {
        glStencilFunc(GL_EQUAL, depth, 0xFF);
        glStencilMask(0x00);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_ALWAYS);
        glDepthRange(1.0, 1.0);

        RenderPortalStencilMask(mask);

        glDepthRange(0.0, 1.0);
        glDepthFunc(GL_LESS);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    }

    tuple<glm::mat4, glm::mat4, glm::mat4> GetRecursivePortalMatrices(
        int depth,
        bool startFromBluePortal,
        const tuple<glm::mat4, glm::mat4, glm::mat4>& blueMatrices,
        const tuple<glm::mat4, glm::mat4, glm::mat4>& orangeMatrices
    ) {
        bool useOrangeView = startFromBluePortal ? ((depth % 2) == 1) : ((depth % 2) == 0);
        return useOrangeView ? orangeMatrices : blueMatrices;
    }

    void RenderRecursivePortalSide(
        const glm::vec3& entryPortalLocation,
        bool startFromBluePortal,
        glm::mat4& lightSpaceMatrix
    ) {
        portal.UpdateBlueCamera(camera.Position);
        portal.UpdateOrangeCamera(camera.Position);

        auto blueViewMatrices = portal.GetBlueMVPMatricies();
        auto orangeViewMatrices = portal.GetOrangeMVPMatricies();
        std::vector<PortalStencilMask> masks(mMaxPortalRecursionDepth + 1);
        std::vector<tuple<glm::mat4, glm::mat4, glm::mat4>> viewMatrices(mMaxPortalRecursionDepth + 1);

        for (int depth = 1; depth <= mMaxPortalRecursionDepth; depth++) {
            auto renderMatrices = GetRecursivePortalMatrices(depth, startFromBluePortal, blueViewMatrices, orangeViewMatrices);
            viewMatrices[depth] = renderMatrices;

            if (depth == 1) {
                masks[depth] = PortalStencilMask {view, projection, entryPortalLocation, true};
            } else {
                auto previousMatrices = viewMatrices[depth - 1];
                masks[depth] = PortalStencilMask {
                    std::get<1>(previousMatrices),
                    std::get<2>(previousMatrices),
                    glm::vec3(0.0f),
                    false
                };
            }

            IncrementStencilForPortalDepth(depth, masks[depth]);
        }

        for (int depth = mMaxPortalRecursionDepth; depth >= 1; depth--) {
            ResetDepthForPortalDepth(depth, masks[depth]);

            glStencilFunc(GL_EQUAL, depth, 0xFF);
            glStencilMask(0x00);
            glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);

            auto renderMatrices = viewMatrices[depth];
            RenderSceneContent(
                std::get<0>(renderMatrices),
                std::get<1>(renderMatrices),
                std::get<2>(renderMatrices),
                lightSpaceMatrix,
                true
            );

            DecrementStencilForPortalDepth(depth, masks[depth]);
        }

        glStencilMask(0x00);
        glStencilFunc(GL_EQUAL, 0, 0xFF);
    }

    void RenderRecursivePortalScene(glm::mat4& lightSpaceMatrix) {
        if (mMaxPortalRecursionDepth <= 0) {
            return;
        }

        RenderRecursivePortalSide(portal.GetBlueLocation(), true, lightSpaceMatrix);
        RenderRecursivePortalSide(portal.GetOrangeLocation(), false, lightSpaceMatrix);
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

    void SetSceneShader(glm::mat4& lightSpaceMatrix) {
        sceneShader.setVec3("camPos", camera.Position);
        sceneShader.setVec3("dirLight.direction", directionalLight.directionalLightDir);
        sceneShader.setVec3("dirLight.ambient", directionalLight.directionalLightAmbient);
        sceneShader.setVec3("dirLight.diffuse", directionalLight.directionalLightDiffuse);
        sceneShader.setVec3("dirLight.specular", directionalLight.directionalLightSpecular);

        sceneShader.setFloat("material.shininess", 64.0f);

        sceneShader.setMat4("lightSpaceMatrix", lightSpaceMatrix);
        sceneShader.setInt("depthMap", 10);
        glActiveTexture(GL_TEXTURE10);
        glBindTexture(GL_TEXTURE_2D, depthFrameBufferRef.GetTextureColorBuffer());
    }


public:
    glm::vec3 mFlybotLocation {0.0f, -1.2f, -1.0f};
    glm::vec3 mFlybotRotation {0.0f, 0.0f, 0.0f};
    int mMaxPortalRecursionDepth = 3;
};
