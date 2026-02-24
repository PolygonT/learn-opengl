#pragma once

#include <glad/glad.h>
#include <iostream>

class FrameBuffer {
public:
    FrameBuffer(unsigned int width, unsigned int height, bool enableMsaa = false, bool bDepthBuffer = false) 
    : mWidth(width), mHeight(height) {
        if (enableMsaa) {
            // enable msaa for framebuffer
            const int msaa = 4; // 4 * 4 msaa

            glGenFramebuffers(1, &mFramebuffer);
            glBindFramebuffer(GL_FRAMEBUFFER, mFramebuffer);
            // create a color attachment texture
            glGenTextures(1, &mTextureColorbuffer);
            glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, mTextureColorbuffer);
            // glTexImage2D(GL_TEXTURE_2D_MULTISAMPLE, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
            glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, msaa, GL_RGB, width, height, GL_TRUE);
            glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, 0);

            // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D_MULTISAMPLE, mTextureColorbuffer, 0);

            // create a renderbuffer object for depth and stencil attachment (we won't be sampling these)
            glGenRenderbuffers(1, &mRbo);
            glBindRenderbuffer(GL_RENDERBUFFER, mRbo);
            glRenderbufferStorageMultisample(GL_RENDERBUFFER, msaa, GL_DEPTH24_STENCIL8, width, height); // use a single renderbuffer object for both a depth AND stencil buffer.
            glBindRenderbuffer(GL_RENDERBUFFER, 0);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, mRbo); // now actually attach it
            // now that we actually created the framebuffer and added all attachments we want to check if it is actually complete now
            if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                std::cout << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!" << std::endl;

            // framebuffer for normal color
            glGenFramebuffers(1, &mIntermediateFBO);
            glBindFramebuffer(GL_FRAMEBUFFER, mIntermediateFBO);

            // create a color attachment texture
            glGenTextures(1, &mScreenTexture);
            glBindTexture(GL_TEXTURE_2D, mScreenTexture);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, mScreenTexture, 0);

            // glBindFramebuffer(GL_FRAMEBUFFER, 0);
        } else if (bDepthBuffer){
            glGenFramebuffers(1, &mFramebuffer);
            glBindFramebuffer(GL_FRAMEBUFFER, mFramebuffer);
            // create a color attachment texture
            glGenTextures(1, &mTextureColorbuffer);
            glBindTexture(GL_TEXTURE_2D, mTextureColorbuffer);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
            float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
            glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, mTextureColorbuffer, 0);
            glDrawBuffer(GL_NONE);
            glReadBuffer(GL_NONE);
            // now that we actually created the framebuffer and added all attachments we want to check if it is actually complete now
            if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                std::cout << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!" << std::endl;
        } else {
            glGenFramebuffers(1, &mFramebuffer);
            glBindFramebuffer(GL_FRAMEBUFFER, mFramebuffer);
            // create a color attachment texture
            glGenTextures(1, &mTextureColorbuffer);
            glBindTexture(GL_TEXTURE_2D, mTextureColorbuffer);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, mTextureColorbuffer, 0);
            // create a renderbuffer object for depth and stencil attachment (we won't be sampling these)
            glGenRenderbuffers(1, &mRbo);
            glBindRenderbuffer(GL_RENDERBUFFER, mRbo);
            glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height); // use a single renderbuffer object for both a depth AND stencil buffer.
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, mRbo); // now actually attach it
            // now that we actually created the framebuffer and added all attachments we want to check if it is actually complete now
            if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                std::cout << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!" << std::endl;
        }

        mEnableMsaa = enableMsaa;
    }
    ~FrameBuffer() {
        glDeleteRenderbuffers(1, &mRbo);
        glDeleteFramebuffers(1, &mFramebuffer);
    }

    FrameBuffer(const FrameBuffer &) = delete;
    FrameBuffer(FrameBuffer &&) = delete;
    FrameBuffer &operator=(const FrameBuffer &) = delete;
    FrameBuffer &operator=(FrameBuffer &&) = delete;

    inline unsigned int GetFrameBuffer() const { return mFramebuffer; }
    inline unsigned int GetTextureColorBuffer() const { return mTextureColorbuffer; }
    inline unsigned int GetIntermediateFBO() const { return mIntermediateFBO; }
    inline unsigned int GetScreenTexture() const { return mEnableMsaa ? mScreenTexture : mTextureColorbuffer; }
    inline bool IsEnableMsaa() const { return mEnableMsaa; }
    inline unsigned int GetWidth() const { return mWidth; }
    inline unsigned int GetHeight() const { return mHeight; }

private:
    unsigned int mFramebuffer;
    unsigned int mTextureColorbuffer;
    unsigned int mRbo;
    unsigned int mWidth;
    unsigned int mHeight;
    // for msaa
    unsigned int mIntermediateFBO;
    unsigned int mScreenTexture;
    bool mEnableMsaa = false;
};
