#pragma once
#include "scene/drawable.hpp"
#include "scene/node3d.hpp"
#include "core/pipeline.hpp"
#include "core/buffer.hpp"
#include "core/renderPass.hpp"

namespace REngine::Editor {
	struct VP {
		glm::mat4 V;
		glm::mat4 P;
	};

	class Grid : public Scene::Drawable, public Scene::Node3D {
		std::shared_ptr<Core::Pipeline> pipeline;	
		std::vector<vk::DescriptorSet> descriptorSets;
		std::vector<Core::Buffer> uniformBuffers;
		VP vp;
	public:
		void Create(Core::Swapchain swapchain, Core::RenderPass renderPass);
		void Bind(vk::CommandBuffer cb, Core::Camera &camera);
		void Update() override;
		void Draw(vk::CommandBuffer cb) override;
		void DrawFromView(vk::CommandBuffer cb, Core::Camera &camera) override;
		void Destroy() override;
		void EnteredTree() override;
	};
}