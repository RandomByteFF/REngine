#pragma once

#include "core/renderPass.hpp"
#include "scene/sceneTree.hpp"
#include "vulkan/vulkan_handles.hpp"
namespace REngine::Editor {
	class GameView {
		Core::RenderPass renderPass;
		bool running = false;
		std::shared_ptr<Scene::SceneTree> tree;
	public:
		void Initialize();
		int height = 1080;
		int width = 1920;
		void Render();
		void Stop();
		void SetTree(std::shared_ptr<Scene::SceneTree> tree);
		std::vector<vk::ImageView> GetImages();
	};
}