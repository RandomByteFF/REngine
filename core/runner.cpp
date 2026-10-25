#include "runner.hpp"
#include "input/mouse.hpp"
#include "input/keyboard.hpp"
#include "scene/portal.hpp"
#include "scene/sceneTree.hpp"
#include "scene/textureMesh.hpp"
#include "time.hpp"
#include "descriptorPool.hpp"
#include "loader/shader.hpp"
#include <iostream>
#include <memory>
#include <numbers>
#include "scene/deserializer.hpp"
#include <cstdlib>

namespace REngine::Core {
	void Runner::Init() {
		Instance::Initialize(window);
		device = Instance::GetInfo().device;
		
		renderer.Create();

		scriptEngine.Initialize();
		scriptEngine.RegisterTypes();
	}

	void Runner::MainLoop() {
		std::srand(std::time({}));
		Time::Start();
		while(window.Update()) {
			Time::Tick();
			Input::Mouse::RecordDelta();

			renderer.Render();

			Input::Keyboard::EndFrame();
			Input::Mouse::EndFrame();
			Loader::Shader::WatchCodeChange();
		}

		vkDeviceWaitIdle(device);
	}

	void Runner::Cleanup() {
		renderer.Destroy();
		
		DescriptorPool::Cleanup();
		
		REngine::Loader::Shader::Destroy();
		
		vkDestroyCommandPool(device, Instance::GetInfo().commandPool, nullptr);
		Instance::Destroy();
		vkDestroyDevice(device, nullptr);
		vkDestroySurfaceKHR(Instance::Get(), Instance::GetInfo().surface, nullptr);
		vkDestroyInstance(Instance::Get(), nullptr);
		window.Destroy();
	}

	int Runner::Run() {
		try	{
			ImGui::CreateContext();
			window.CreateWindow();
			Init();
			MainLoop();
			Cleanup();
		}
		catch(const std::exception& e) {
			std::cerr << e.what() << '\n';
			return EXIT_FAILURE;
		}

		return EXIT_SUCCESS;	
	}
}
