#include "../layers/ImportPopup.h"

#include <Geode/modify/EditorUI.hpp>
#include <Geode/binding/EditButtonBar.hpp>
#include <Geode/binding/GameManager.hpp>

using namespace geode::prelude;

// Checks if a node (or any of its children) shows the given sprite frame
static bool showsFrame(CCNode* node, char const* frameName) {
	if (!node) return false;

	if (auto spr = typeinfo_cast<CCSprite*>(node)) {
		auto frame = CCSpriteFrameCache::get()->spriteFrameByName(frameName);
		if (frame && spr->isFrameDisplayed(frame)) return true;
	}

	for (auto child : CCArrayExt<CCNode*>(node->getChildren())) {
		if (showsFrame(child, frameName)) return true;
	}
	return false;
}

// Collects every EditButtonBar below a node
static void collectBars(CCNode* node, std::vector<EditButtonBar*>& out) {
	if (!node) return;

	for (auto child : CCArrayExt<CCNode*>(node->getChildren())) {
		if (auto bar = typeinfo_cast<EditButtonBar*>(child)) {
			out.push_back(bar);
		}
		collectBars(child, out);
	}
}

// The move menu is the bar that has the arrow buttons
static EditButtonBar* findMoveBar(CCNode* root) {
	std::vector<EditButtonBar*> bars;
	collectBars(root, bars);

	for (auto bar : bars) {
		if (!bar->m_buttonArray) continue;

		for (auto btn : CCArrayExt<CCNode*>(bar->m_buttonArray)) {
			if (showsFrame(btn, "edit_upBtn_001.png") ||
				showsFrame(btn, "edit_downBtn_001.png") ||
				showsFrame(btn, "edit_leftBtn_001.png") ||
				showsFrame(btn, "edit_rightBtn_001.png")) {
				return bar;
			}
		}
	}
	return nullptr;
}

// This hook adds a custom button
class $modify(MyEditorUI, EditorUI) {

	// Checks does there are selected objects. If so, creates ImportPopup
	void onImgToGD(CCObject*) {
		auto selectedObjs = CCArrayExt<GameObject*>(this->getSelectedObjects());

		if (selectedObjs.size() != 1) {
			return FLAlertLayer::create(
				"Info",
				"You have to choose <cg>exactly one</c> object to be the down-left corner of the image!",
				"OK"
			)->show();
		}

		auto importPopup = ImportPopup::create(selectedObjs[0]->getPosition());
		importPopup->show();
	}

	// GD 2.2091 does not fill m_editButtonBar inside createMoveMenu anymore (it crashed),
	// so we wait until the editor is built and look for the move bar in the node tree
	bool init(LevelEditorLayer* layer) {
		if (!EditorUI::init(layer)) return false;

		auto bar = findMoveBar(this);
		if (!bar) {
			log::warn("Geometrize2GD: move button bar not found, button was not added");
			return true;
		}

		auto* btn = this->getSpriteButton("geometrize2gd.png"_spr, menu_selector(MyEditorUI::onImgToGD), nullptr, 0.9f);
		if (!btn) return true;

		bar->m_buttonArray->addObject(btn);

		// Checking settings and updating buttons
		auto rows = GameManager::sharedState()->getIntGameVariable("0049");
		auto columns = GameManager::sharedState()->getIntGameVariable("0050");
		bar->reloadItems(rows, columns);

		return true;
	}
};
