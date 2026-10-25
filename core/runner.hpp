#pragma once

#include "windowManager.hpp"
#include "pipeline.hpp"
#include "scene/textureMesh.hpp"
#include "renderer.hpp"
#include "camera.hpp"
#include "scriptEngine.hpp"

namespace REngine::Core {
	class Runner {
		WindowManager window;
		vk::Device device;
		Pipeline pipeline;
		Renderer renderer;
		ScriptEngine scriptEngine;

		void Init();
		void MainLoop();
		void Cleanup();
	public: 
		int Run();
	};
}