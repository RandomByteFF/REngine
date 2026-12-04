#pragma once

#include "sol/forward.hpp"
#include <sol/sol.hpp>
#include <filesystem>
#include <optional>
#include "scene/node.hpp"

namespace REngine::Core {
	class ScriptEngine {
	public:
		void Initialize();
		void RegisterTypes();
		static ScriptEngine &Get();
		std::optional<sol::environment> ReadScript(const std::filesystem::path &path, Scene::Node *node);
		template<typename... Args>
		bool CallFunctionIfExists(std::string func, sol::environment &env, Args&&... args) {
			sol::protected_function f = env[func];
			if (f.valid()) {
				auto r = f(std::forward<Args>(args)...);
				if (!r.valid()) {
					sol::error err = r;
					std::cerr << err.what() << std::endl;
					return false;
				}
			}
			return true;
		}
	private:
		inline static ScriptEngine* Instance;
		sol::state lua;
	};
}