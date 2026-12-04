#pragma once

#include "sol/forward.hpp"
#include <sol/sol.hpp>
#include <filesystem>
#include <optional>

namespace REngine::Core {
	class ScriptEngine {
	public:
		void Initialize();
		void RegisterTypes();
		static ScriptEngine &Get();
		std::optional<sol::environment> ReadScript(const std::filesystem::path &path);
		bool CallFunctionIfExists(std::string func, sol::environment env);
	private:
		inline static ScriptEngine* Instance;
		sol::state lua;
	};
}