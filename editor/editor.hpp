#pragma once

#include "core/IViews.hpp"
#include "core/Info.hpp"
#include "core/instance.hpp"
#include "core/swapchain.hpp"
#include "core/commandBuffer.hpp"
#include "scene/sceneTree.hpp"
#include "sceneTree.hpp"
#include "grid.hpp"
#include <memory>
#include "imgui.h"
#include "ImGuizmo.h"
#include "inspector.hpp"
#include "serializer.hpp"
#include "core/renderPass.hpp"
#include "vulkan/vulkan_handles.hpp"
#include "vulkan/vulkan_structs.hpp"
#include "gameView.hpp"

namespace REngine::Editor {
	class Editor {
		ImVec2 prevViewSize = {0, 0};

		Core::RenderPass renderPass;
		Core::RenderPass editorViewRP;
		GameView gameView;
		vk::ImageMemoryBarrier barrier;
		std::vector<vk::DescriptorSet> renderedEditorViews;
		std::vector<vk::DescriptorSet> renderedInGameViews;
		std::shared_ptr<Scene::SceneTree> sceneTree;
		SceneTree sceneTreeGui;
		Inspector inspector;
		Serializer serializer;
		vk::Sampler sampler;
		Core::Camera editorCamera;
		glm::vec2 orbitAngle = glm::vec2(0.f, 0.f);
		glm::vec3 orbitCenter = glm::vec3(0.f, 0.f, 0.f);
		float orbitDistance = 5.;
		float aggreg = 0;
		int samples = 0;
		float fps = 0;
		bool gameRunning = false;
		bool destroyGame = false;

		void GetInGameImages();
		ImGuizmo::OPERATION op = ImGuizmo::TRANSLATE;
		ImGuizmo::MODE mode = ImGuizmo::LOCAL;

	public:
		void Initialize(std::shared_ptr<Core::Swapchain> swapchain);
		void AddTextures(vk::Sampler sampler);
		void Render(uint32_t imageIndex, vk::Extent2D extent);
		Core::RenderPass GetRenderPass();

		void Recreate();
		void Destroy();
	};
}