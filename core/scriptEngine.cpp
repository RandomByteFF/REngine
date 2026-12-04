#include "scriptEngine.hpp"
#include "core/instance.hpp"
#include "sol/error.hpp"
#include "sol/forward.hpp"

namespace REngine::Core {
	void ScriptEngine::Initialize() {
		Instance = this;
		lua.open_libraries(
			sol::lib::base,
			sol::lib::math,
			sol::lib::string,
			sol::lib::table,
			sol::lib::io
		);
	}

	std::optional<sol::environment> ScriptEngine::ReadScript(const std::filesystem::path &path) {
		sol::load_result r = lua.load_file(path.string());
		if (!r.valid()) {
			sol::error err = r;
			std::cerr << err.what() << std::endl;
			return std::nullopt;
		}
		sol::environment env(lua, sol::create, lua.globals());
		sol::protected_function chunk = r;
		sol::set_environment(env, chunk);
		sol::protected_function_result result = chunk();
		if (!result.valid()) {
			sol::error err = result;
			std::cerr << err.what() << std::endl;
			return std::nullopt;
		}
		return env;
	}

	void ScriptEngine::RegisterTypes() {
		lua.set_function("engine_print", [this]() {std::cout << "Hello there!";});
	}

	bool ScriptEngine::CallFunctionIfExists(std::string func, sol::environment env) {
		sol::protected_function f = env[func];
		if (f.valid()) {
			auto r = f();
			if (!r.valid()) {
				sol::error err = r;
				std::cerr << err.what() << std::endl;
				return false;
			}
		}
		return true;
	}

	ScriptEngine &ScriptEngine::Get() {
		return *Instance;
	}
}