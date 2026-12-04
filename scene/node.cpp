#include "node.hpp"
#include "core/scriptEngine.hpp"
#include "core/time.hpp"
#include "sceneTree.hpp"
#include <iostream>
#include <optional>

namespace REngine::Scene {
	void Node::EnteredTree() {
		//TODO: This doesn't get called on root otherwise ID would get bumped one
		sceneTree = parent->sceneTree;
		sceneTree->EnterTree(this);
	}

	void Node::Update() {
		if (environment.has_value()) Core::ScriptEngine::Get().CallFunctionIfExists("update", *environment, Core::Time::Delta());
		for (auto i : children) i->Update();
	}

	void Node::ApplyTransforms() {
		auto mat = glm::mat4(1.f);
		for(auto i : children) {
			i->ApplyTransforms();
		}
	}

	Node *Node::GetParent() {
		return parent;
	}

	void Node::AddChild(std::shared_ptr<Node> child) {
		children.push_back(child);
		child->parent = this;
		child->EnteredTree();
		ApplyTransforms();
	}
	void Node::Destroy() {
		if (environment.has_value()) {
			environment.reset();
		}
		for (auto i : children) i->Destroy();
	}
	
	const std::vector<std::shared_ptr<Node>> &Node::Children() const {
		return children;
	}

	void Node::Traverse(const std::function<void(Node *)> &lambda){
		lambda(this);
		for (auto i : children) i->Traverse(lambda);
	}

	void Node::InitializeScript() {
		if (environment.has_value()) {
			environment.reset();
		}
		if (scriptPath != ""){
			environment = Core::ScriptEngine::Get().ReadScript(scriptPath, this);
		}
	}
}
