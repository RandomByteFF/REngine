#pragma once
#include "scene/node.hpp"
#include "scene/sceneTree.hpp"
#include <optional>

namespace REngine::Editor {
	class SceneTree {
		void TraverseNode(const std::shared_ptr<Scene::Node> node, int &id);
		std::optional<std::shared_ptr<Scene::Node>> selected;
		std::optional<std::shared_ptr<Scene::Node>> candidate;
		bool dragging = false;
		void GenericPopup(std::shared_ptr<Scene::SceneTree> tree);
	public:
		void Gui(std::shared_ptr<Scene::SceneTree>);
		std::optional<std::shared_ptr<Scene::Node>> GetSelected();
	};
}