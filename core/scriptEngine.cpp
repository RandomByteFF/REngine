#include "scriptEngine.hpp"
#include "core/instance.hpp"
#include "glm/ext/vector_float3.hpp"
#include "scene/node.hpp"
#include "scene/node3d.hpp"
#include "sol/error.hpp"
#include "sol/forward.hpp"
#include "scene/node3d.hpp"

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

	std::optional<sol::environment> ScriptEngine::ReadScript(const std::filesystem::path &path, Scene::Node *node) {
		sol::load_result r = lua.load_file(path.string());
		if (!r.valid()) {
			sol::error err = r;
			std::cerr << err.what() << std::endl;
			return std::nullopt;
		}
		sol::environment env(lua, sol::create, lua.globals());
		if (auto n3d = dynamic_cast<Scene::Node3D *>(node)) {
			env["self"] = n3d;
		} else {
			env["self"] = node;
		}
		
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
		lua.set_function("engine_print", [](const std::string &s) { std::cout << s << std::endl; });

		lua.new_usertype<glm::vec3>("vec3",
			sol::constructors<glm::vec3(), glm::vec3(float, float, float)>(),
			"x", sol::property([](const glm::vec3 &v) { return v.x; }, [](glm::vec3 &v, float x) { v.x = x; }),
			"y", sol::property([](const glm::vec3 &v) { return v.y; }, [](glm::vec3 &v, float y) { v.y = y; }),
			"z", sol::property([](const glm::vec3 &v) { return v.z; }, [](glm::vec3 &v, float z) { v.z = z; }),
			sol::meta_function::addition, [](const glm::vec3 &a, const glm::vec3 &b) { return a + b; },
			sol::meta_function::subtraction, [](const glm::vec3 &a, const glm::vec3 &b) { return a - b; },
			sol::meta_function::multiplication, [](const glm::vec3 &a, float s) { return a * s; });

		lua.new_usertype<Scene::Node>("Node",
			"name", &Scene::Node::name);

		lua.new_usertype<Scene::Node3D>("Node3D",
			sol::base_classes, sol::bases<Scene::Node>(),
			"position", sol::property(
				sol::resolve<glm::vec3() const>(&Scene::Node3D::Position),
				sol::resolve<void(glm::vec3)>(&Scene::Node3D::Position)),
			"scale", sol::property(
				sol::resolve<glm::vec3() const>(&Scene::Node3D::Scale),
				sol::resolve<void(glm::vec3)>(&Scene::Node3D::Scale)),
			"rotation", sol::property(
				sol::resolve<glm::vec3() const>(&Scene::Node3D::Rotation),
				sol::resolve<void(glm::vec3)>(&Scene::Node3D::Rotation)),
			"global_position", sol::readonly_property(&Scene::Node3D::GlobalPosition),
			"rotate", &Scene::Node3D::Rotate,
			"forward", &Scene::Node3D::Forward,
			"right", &Scene::Node3D::Right,
			"up", &Scene::Node3D::Up);
	}

	ScriptEngine &ScriptEngine::Get() {
		return *Instance;
	}
}