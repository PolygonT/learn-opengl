#ifndef PORTAL_H
#define PORTAL_H

#include <glm/glm.hpp>
#include <memory>

#include "camera.h"
#include "model.h"
#include "shader_m.h"
// class Model;
// class Shader;

class Portal {
public:
    Portal() {
        loadModel(mPortalBlue);
        loadModel(mPortalOrange);

        mPortalBlue->meshes[0].textures.clear();
        mPortalOrange->meshes[0].textures.clear();

        unsigned int texBlue = TextureFromFile("blueportal.png", "res/model/Textures");
        unsigned int texOrange = TextureFromFile("orangeportal.png", "res/model/Textures");
        mPortalBlue->meshes[0].textures.push_back(Texture {texBlue, "texture_diffuse1", "none"});
        mPortalOrange->meshes[0].textures.push_back(Texture {texOrange, "texture_diffuse1", "none"});

        // unavilable texture
        loadTexture(mUnavilableTexture);

        mPortalBlue->meshes[0].textures.push_back(*mUnavilableTexture);
        mPortalOrange->meshes[0].textures.push_back(*mUnavilableTexture);
    }

    Portal(const Portal &) = delete;
    Portal(Portal &&) = delete;
    Portal &operator=(const Portal &) = delete;
    Portal &operator=(Portal &&) = delete;
    ~Portal() = default;

    void DrawBluePortal(Shader& shader) {
        mPortalBlue->Draw(shader);
    }
    void DrawOrangePortal(Shader& shader) {
        mPortalOrange->Draw(shader);
    }

    void InitLocation(const glm::vec3& positionBlue, const glm::vec3& positionOrange, const glm::vec3& positionView) {
        mBluePosition = positionBlue; 
        mOrangePosition = positionOrange; 
        UpdateBlueCamera(positionView);
        UpdateOrangeCamera(positionView);
    }

    void UpdateBlueCamera(const glm::vec3& positionView) { 
        glm::vec3 camFront = positionView - mBluePosition;
        mBlueCamera.Position = mOrangeCamera.Position - camFront; 
        mBlueCamera.updateCameraTranslation(mOrangePosition, positionView - mBluePosition);
    }

    void UpdateOrangeCamera(const glm::vec3& positionView) { 
        glm::vec3 camFront = positionView - mOrangePosition;
        mOrangeCamera.Position = mBlueCamera.Position - camFront;
        mOrangeCamera.updateCameraTranslation(mBluePosition, positionView - mOrangePosition);
    }
    
    inline glm::vec3& GetBlueLocation() { return mBluePosition; }
    inline glm::vec3& GetOrangeLocation() { return mOrangePosition; }

    void BindBlueRenderTex(unsigned int tex) {
        Texture renderTexture {tex, "render_texture", "none"};
        mPortalBlue->meshes[0].textures[1] = renderTexture;
    }

    void UnBindBlueRenderTex() {
        mPortalBlue->meshes[0].textures[1] = *mUnavilableTexture;
    }

    void BindOrangeRenderTex(unsigned int tex) {
        Texture renderTexture {tex, "render_texture", "none"};
        mPortalOrange->meshes[0].textures[1] = renderTexture;
    }

    void UnBindOrangeRenderTex() {
        mPortalOrange->meshes[0].textures[1] = *mUnavilableTexture;
    }

    tuple<glm::mat4, glm::mat4, glm::mat4> GetBlueMVPMatricies() {
        return std::make_tuple(glm::mat4(1.0f), mBlueCamera.GetViewMatrix(), glm::perspective(glm::radians(mBlueCamera.Zoom), mAspect, 0.1f, 200.0f));
    }

    tuple<glm::mat4, glm::mat4, glm::mat4> GetOrangeMVPMatricies() {
        return std::make_tuple(glm::mat4(1.0f), mOrangeCamera.GetViewMatrix(), glm::perspective(glm::radians(mBlueCamera.Zoom), mAspect, 0.1f, 200.0f));
    }

private:
    std::unique_ptr<Model> mPortalBlue;
    std::unique_ptr<Model> mPortalOrange;
    glm::vec3 mBluePosition;
    glm::vec3 mOrangePosition;
    std::unique_ptr<Texture> mUnavilableTexture;

    Camera mBlueCamera;
    Camera mOrangeCamera;

    float mAspect { 4.0f / 3.0f };

    void loadModel(std::unique_ptr<Model> &model) {
        model = make_unique<Model>("res/model/portal.glb");
    }

    void loadTexture(std::unique_ptr<Texture>& texture) {
        unsigned int tex = TextureFromFile("blueportal_unavilable.png", "res/model/Textures");
        texture = make_unique<Texture>(Texture{tex, "render_texture", "none"});
    }
};
#endif
