#pragma once

#include <GLFW/glfw3.h>
#include <string>
#include <glm/glm.hpp>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

class GUI {
public:
    GUI(GLFWwindow* window) {
        ImGui::CreateContext();

        mIo = &ImGui::GetIO();
        mIo->ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
        mIo->ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls
        ImGui::StyleColorsDark();
        ImGui_ImplGlfw_InitForOpenGL(window, true);
        ImGui_ImplOpenGL3_Init("#version 330");
        // bool show_demo_window = true;
        // bool show_another_window = false;
    }
    ~GUI() {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }

    GUI(const GUI &) = delete;
    GUI(GUI &&) = delete;
    GUI &operator=(const GUI &) = delete;
    GUI &operator=(GUI &&) = delete;
private:
    ImVec4 mClearColor = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);
    ImGuiIO* mIo;

public:
    void AddSlider(float& f, std::string label) {
        if (ImGui::CollapsingHeader("test")) {
            ImGui::SliderFloat(label.c_str(), &f, -10.0f, 10.0f);
        }
    }

    void AddVec3(glm::vec3& vec, std::string label, float min = -10.0f, float max = 10.0f) {
        ImGui::PushID(label.c_str());
        if (ImGui::CollapsingHeader(label.c_str())) {
            ImGui::SliderFloat("x", &vec.x, min, max);
            ImGui::SliderFloat("y", &vec.y, min, max);
            ImGui::SliderFloat("z", &vec.z, min, max);
        }
        ImGui::PopID();
    }

    void AddInt(int& value, std::string label, int min = 0, int max = 8) {
        ImGui::PushID(label.c_str());
        if (ImGui::CollapsingHeader(label.c_str())) {
            ImGui::SliderInt("value", &value, min, max);
        }
        ImGui::PopID();
    }

    void Process() {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        {
            static float f = 0.0f;
            static int counter = 0;

            ImGui::Begin("Debug");                          // Create a window called "Hello, world!" and append into it.

            ImGui::Text("This is some useful text.");               // Display some text (you can use a format strings too)
            // ImGui::Checkbox("Demo Window", &show_demo_window);      // Edit bools storing our window open/close state
            // ImGui::Checkbox("Another Window", &show_another_window);

            ImGui::SliderFloat("float", &f, 0.0f, 1.0f);            // Edit 1 float using a slider from 0.0f to 1.0f
            ImGui::ColorEdit3("clear color", (float*)&mClearColor); // Edit 3 floats representing a color

            if (ImGui::Button("Button"))                            // Buttons return true when clicked (most widgets return true when edited/activated)
                counter++;
            ImGui::SameLine();
            ImGui::Text("counter = %d", counter);

            ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / mIo->Framerate, mIo->Framerate);
        }
    }

    void Render() {
        ImGui::End();
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }
};
