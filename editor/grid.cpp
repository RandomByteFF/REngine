#include "grid.hpp"
#include "core/instance.hpp"
#include "core/descriptorPool.hpp"
#include "core/pipeline.hpp"
#include "scene/sceneTree.hpp"
#include <vulkan/vulkan_enums.hpp>

namespace REngine::Editor {
	void Grid::Create(Core::Swapchain swapchain, Core::RenderPass renderPass) {
		pipeline = std::make_shared<Core::Pipeline>();
		pipeline->SetLayout({{vk::DescriptorType::eUniformBuffer, vk::ShaderStageFlagBits::eVertex}});
		pipeline->SetSampleCount(Core::Instance::GetInfo().maxMsaa);
		pipeline->Create("gridVert.vert", "gridFrag.frag", renderPass, pipeline);

		descriptorSets = Core::DescriptorPool::CreateDescriptor(pipeline->GetLayout(), Core::Instance::GetInfo().MAX_FRAMES_IN_FLIGHT);
		
		VkDeviceSize bufferSize = 2 * sizeof(glm::mat4);
		uniformBuffers.resize(Core::Instance::GetInfo().MAX_FRAMES_IN_FLIGHT);
		
		for (size_t i = 0; i < Core::Instance::GetInfo().MAX_FRAMES_IN_FLIGHT; i++) {
			uniformBuffers[i].Create(bufferSize, vk::BufferUsageFlagBits::eUniformBuffer, true);
			Core::DescriptorPool::SetUniform(descriptorSets[i], 0, uniformBuffers[i]);
		}
	}

	void Grid::Bind(vk::CommandBuffer cb, Core::Camera &camera) {
		vp.V = camera.V();
		vp.P = camera.P();
		uniformBuffers[Core::Instance::GetInfo().currentFrame].CopyData(&vp, sizeof(vp));

		cb.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipeline->GetPipelineLayout(), 1, descriptorSets[Core::Instance::GetInfo().currentFrame], nullptr);
		cb.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline->GetPipeline());
	}

	void Grid::Update() {
	}
	
	void Grid::Draw(vk::CommandBuffer cb) {
		Bind(cb, *sceneTree->ActiveCamera());
		cb.draw(6, 1, 0, 0);
	}
	
	void Grid::DrawFromView(vk::CommandBuffer cb, Core::Camera &camera) {
		Bind(cb, camera);
		cb.draw(6, 1, 0, 0);
	}

	void Grid::Destroy() {
		Drawable::Destroy();
		Node3D::Destroy();
		for (auto i : uniformBuffers) {
			i.Destroy();
		}
		pipeline->Destroy();
		pipeline = nullptr;
	}

	void Grid::EnteredTree() {
		Node3D::EnteredTree();
		Scene::Drawable::Initialize(sceneTree);
	}
}