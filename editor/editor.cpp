#include "editor.hpp"

#include "GLFW/glfw3.h"
#include "ImGuizmo.h"
#include "core/renderPass.hpp"
#include "core/renderStore.hpp"
#include "core/time.hpp"
#include "imgui.h"
#include "imgui_impl_vulkan.h"
#include "imgui_impl_glfw.h"
#include "core/instance.hpp"
#include "input/keyboard.hpp"
#include "input/mouse.hpp"
#include "scene/node.hpp"
#include "scene/sceneTree.hpp"
#include "theme.hpp"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_enums.hpp"
#include "vulkan/vulkan_structs.hpp"
#include <glm/gtc/type_ptr.hpp>
#include <memory>

namespace {
	constexpr float MOUSE_SENSITIVITY = 0.003f;
	constexpr float SCROLL_SENSITIVITY = 1.f;
	constexpr float SCROLL_FAST_SENSITIVITY = 5.f;
}

namespace REngine::Editor {
	void Editor::Initialize(std::shared_ptr<Core::Swapchain> swapchain) {
		renderPass.AddColorAttachment({.image = swapchain, .layoutInfo = {.finalLayout = vk::ImageLayout::ePresentSrcKHR}});

		auto info = Core::Instance::GetInfo();
		editorViewRP = (info.maxMsaa);
		editorViewRP.AddColorAttachment({.sampled = true, .layoutInfo = {.finalLayout = vk::ImageLayout::eShaderReadOnlyOptimal}});
		editorViewRP.SetDepthAttachment({});
		


		ImGui_ImplVulkan_InitInfo init_info = {};
		init_info.Instance = Core::Instance::Get();
		init_info.PhysicalDevice = info.physicalDevice;
		init_info.Device = info.device;
		init_info.QueueFamily = info.queues.graphicsFamily.value();
		init_info.Queue = info.graphicsQueue;
		init_info.DescriptorPoolSize = 100;
		init_info.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
		//TODO: understand why i need this here
		init_info.MinImageCount = info.MAX_FRAMES_IN_FLIGHT;
		init_info.ImageCount = init_info.MinImageCount;
		init_info.UseDynamicRendering = true;
		VkFormat cFormat = static_cast<VkFormat>(info.imageFormat.format);
		init_info.PipelineRenderingCreateInfo = {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR,
			.colorAttachmentCount = uint32_t(1),
			.pColorAttachmentFormats = &cFormat,
		};
		ImGui_ImplVulkan_Init(&init_info);

		ApplyTheme();
		ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;

		barrier.oldLayout = vk::ImageLayout::eColorAttachmentOptimal;
		barrier.newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
		barrier.srcQueueFamilyIndex = vk::QueueFamilyIgnored;
		barrier.dstQueueFamilyIndex = vk::QueueFamilyIgnored;
		barrier.srcAccessMask = vk::AccessFlagBits::eColorAttachmentWrite;
		barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;
		barrier.subresourceRange.aspectMask = vk::ImageAspectFlagBits::eColor;
		barrier.subresourceRange.baseMipLevel = 0;
		barrier.subresourceRange.baseArrayLayer = 0;
		barrier.subresourceRange.layerCount = 1;
		barrier.subresourceRange.levelCount = 1;

		editorCamera = Core::Camera(1., glm::vec3(0., 0., 6.), true);
		sceneTree = std::make_shared<Scene::SceneTree>();
		sceneTree->SetRoot(std::shared_ptr<Scene::Node>(new Scene::Node()));

		auto grid = std::shared_ptr<Grid>(new Grid());
		grid->SetDrawOrder(1);
		sceneTree->GetRoot()->AddChild(grid);
		grid->Create(*swapchain, editorViewRP);
		grid->editorOnly = true;
		grid->renderMask = 1 << 31;

		auto camera = std::shared_ptr<Core::Camera>(new Core::Camera());
		sceneTree->GetRoot()->AddChild(camera);
		sceneTree->SetActiveCamera(camera);
		camera->Rotation(glm::vec3(0., std::numbers::pi, 0.));
		camera->Position(glm::vec3(0.f, 0.7f, 0.f));
	}
	
	void Editor::AddTextures(vk::Sampler sampler) {
		this->sampler = sampler;
		for (auto i : editorViewRP.GetColorView(0).lock()->Views()) {
			renderedEditorViews.push_back(ImGui_ImplVulkan_AddTexture(sampler, i, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL));
		}
	}

	void Editor::GetInGameImages() {
		for (auto i : renderedInGameViews) {
			ImGui_ImplVulkan_RemoveTexture(i);
		}
		renderedInGameViews.clear();
		for (auto i : gameView.GetImages()) {
			renderedInGameViews.push_back(ImGui_ImplVulkan_AddTexture(sampler, i, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL));
		}
	}

	void Editor::Render(uint32_t imageIndex, vk::Extent2D extent) {
		if (destroyGame) {
			destroyGame = false;
			vkDeviceWaitIdle(Core::Instance::GetInfo().device);

			gameView.Stop();
			gameRunning = false;
		}
		sceneTree->Update(); // FIXME: this shouldn't be here
		auto cb = Core::RenderStore::Get().lock()->cb;
		if (Input::Mouse::Scroll() != 0.f) {
			orbitDistance -= Input::Mouse::Scroll() * (Input::Keyboard::IsDown(GLFW_KEY_LEFT_SHIFT) ? SCROLL_FAST_SENSITIVITY : SCROLL_SENSITIVITY);
			orbitDistance = std::clamp(orbitDistance, 0.1f, 100.f);
			editorCamera.Orbit(orbitCenter, orbitDistance, -orbitAngle);
		}
		if (Input::Mouse::IsDown(GLFW_MOUSE_BUTTON_MIDDLE)) {
			if (Input::Keyboard::IsDown(GLFW_KEY_LEFT_SHIFT)) {
				orbitCenter += editorCamera.Up() * Input::Mouse::Delta().y * MOUSE_SENSITIVITY;
				orbitCenter -= editorCamera.Right() * Input::Mouse::Delta().x * MOUSE_SENSITIVITY;
			}
			else {
				orbitAngle += Input::Mouse::Delta() * MOUSE_SENSITIVITY;
			}
			editorCamera.Orbit(orbitCenter, orbitDistance, -orbitAngle);
		}

		if (gameRunning) {
			gameView.Render();
		}


		auto info = Core::Instance::GetInfo();
		editorViewRP.Begin(info.swapchainExtent, info.currentFb);
		sceneTree->CallDrawlist([&cb, this](Scene::Drawable &j) {
			if (j.renderMask & (1 | 1 << 31)) {
				j.DrawFromView(cb.GetBuffer(), editorCamera);
			}
		});
		editorViewRP.End();

		ImGui_ImplVulkan_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();
		ImGuizmo::BeginFrame();
		if (Input::Keyboard::IsDown(GLFW_KEY_W)) op = ImGuizmo::TRANSLATE;
		if (Input::Keyboard::IsDown(GLFW_KEY_E)) op = ImGuizmo::ROTATE;
		if (Input::Keyboard::IsDown(GLFW_KEY_R)) op = ImGuizmo::SCALE;
		
        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);
        ImGui::SetNextWindowViewport(viewport->ID);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        auto window_flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
        window_flags |= ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;
		ImGui::Begin("REngine", nullptr, window_flags);
		ImGui::DockSpace(ImGui::GetID("REngineDockSpace"), ImVec2(0, 0), ImGuiDockNodeFlags_PassthruCentralNode);
		ImGui::End();
		ImGui::PopStyleVar(2);
		ImGui::Begin("Editor");
		
		ImVec2 size = ImGui::GetWindowSize();
		ImVec2 pos = ImGui::GetWindowPos();
		float aspect = float(size.x / size.y);
		if (abs(aspect - editorCamera.Aspect()) > 0.001) editorCamera.Aspect(aspect);
		size.x -= 20;
		size.y -= 40;
		ImGui::Image(ImTextureID(VkDescriptorSet(renderedEditorViews[imageIndex])), size);

		ImGuizmo::SetOrthographic(false);
		ImGuizmo::SetDrawlist();
		ImGuizmo::SetRect(pos.x, pos.y, size.x, size.y);
		glm::mat4 gizmoProj = editorCamera.P();
		gizmoProj[1][1] *= -1;

		if (sceneTreeGui.GetSelected().has_value()) {
			auto node = *sceneTreeGui.GetSelected();
			if (auto n3d = std::dynamic_pointer_cast<Scene::Node3D>(node)) {
				glm::mat4 parentGlobal(1.f);
				for (auto p = n3d->GetParent(); p; p = p->GetParent())
					parentGlobal = p->GetModel() * parentGlobal;

				glm::mat4 global = parentGlobal * n3d->GetModel();

				if (ImGuizmo::Manipulate(glm::value_ptr(editorCamera.V()), glm::value_ptr(gizmoProj), op, mode, glm::value_ptr(global)))
				{
					glm::mat4 local = glm::inverse(parentGlobal) * global;

					glm::vec3 s(glm::length(glm::vec3(local[0])), glm::length(glm::vec3(local[1])), glm::length(glm::vec3(local[2])));
					glm::mat3 r(glm::vec3(local[0]) / s.x, glm::vec3(local[1]) / s.y, glm::vec3(local[2]) / s.z);

					if (op & ImGuizmo::TRANSLATE) n3d->Position(glm::vec3(local[3]));
					if (op & ImGuizmo::ROTATE) n3d->RotationQuat(glm::quat_cast(r));
					if (op & ImGuizmo::SCALE) n3d->Scale(s);
				}
			}
		}

		bool gizmoBusy = ImGuizmo::IsUsing() || ImGuizmo::IsOver();

		ImGui::End();
		
		ImGui::Begin("Game");
		size = ImGui::GetWindowSize();
		gameView.height = size.y;
		gameView.width = size.x;
		size.x -= 20;
		size.y -= 40;
		if (gameRunning) {
			ImGui::Image(ImTextureID(VkDescriptorSet(renderedInGameViews[imageIndex])), size);
		}
		ImGui::End();
			
		ImGui::Begin("Debug");
		ImGui::Text(Input::Mouse::IsDown(GLFW_MOUSE_BUTTON_LEFT) ? "Pressed" : "Not pressed");
		glm::vec2 cursor = Input::Mouse::CursorPos();
		ImGui::Text(std::format("Cursor position: X: {}, Y: {}", cursor.x, cursor.y).c_str());
		glm::vec2 delta = Input::Mouse::Delta();
		ImGui::Text(std::format("Cursor delta: X: {}, Y: {}", delta.x, delta.y).c_str());
		aggreg += Core::Time::Delta();
		if (++samples == 60) {
			fps = 1. / (aggreg / 60);
			samples = 0;
			aggreg = 0;
		}
		ImGui::Text(std::format("FPS: {}", fps).c_str());
		if (gameRunning) {
			if (ImGui::Button("Stop")) {
				destroyGame = true;
			}
		}
		else {
			if (ImGui::Button("Run")) {
				gameRunning = true;
				gameView.Initialize();
				gameView.SetTree(sceneTree);
				GetInGameImages();
			}
		}
		ImGui::End();

		sceneTreeGui.Gui(sceneTree);
		inspector.Gui(sceneTreeGui.GetSelected());

		ImGui::Render();
		
		renderPass.Begin(extent, imageIndex);
		ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), cb.GetBuffer());
		renderPass.End();

		if (Input::Keyboard::IsDown(GLFW_KEY_LEFT_CONTROL) && Input::Keyboard::IsJustPressed(GLFW_KEY_S)) {
			serializer.SerializeTree(*sceneTree);
		}
	}

	void Editor::Recreate() {
		sceneTree->CallDrawlist([](Scene::Drawable &d) {
			d.Recreate();
		}); // FIXME: should be reworked
		renderedEditorViews.clear();
		AddTextures(sampler);
	}

	void Editor::Destroy() {
		sceneTree->Destroy();
		renderPass.Destroy();
		editorViewRP.Destroy();
		gameView.Stop();
		for (auto i : renderedInGameViews) {
			ImGui_ImplVulkan_RemoveTexture(i);
		}
		for (auto i : renderedEditorViews) {
			ImGui_ImplVulkan_RemoveTexture(i);
		}
		ImGui_ImplVulkan_Shutdown();
		ImGui_ImplGlfw_Shutdown();
		ImGui::DestroyContext();
	}
	
	Core::RenderPass Editor::GetRenderPass() {
		return editorViewRP;
	}
}