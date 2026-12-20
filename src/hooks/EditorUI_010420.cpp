#include "../layers/ImportPopup.h"

#include <Geode/modify/EditorUI.hpp>
#include <Geode/binding/EditButtonBar.hpp>
#include <Geode/binding/GameManager.hpp>

using namespace geode::prelude;

// This hook adds a custom button
class $modify(MyEditorUI, EditorUI) {
	struct Fields {
		bool m_buttonAdded = false;
	};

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

	// Adds the button to the edit bar, if it exists. In GD 2.2091 the bar may not exist yet
	// when createMoveMenu runs (that crashed the editor), so everything is null-checked
	void tryAddButton() {
		if (m_fields->m_buttonAdded) return;
		if (!m_editButtonBar || !m_editButtonBar->m_buttonArray) return;

		auto* btn = this->getSpriteButton("geometrize2gd.png"_spr, menu_selector(MyEditorUI::onImgToGD), nullptr, 0.9f);
		if (!btn) return;

		m_editButtonBar->m_buttonArray->addObject(btn);
		m_fields->m_buttonAdded = true;

		// Checking settings and updating buttons
		auto rows = GameManager::sharedState()->getIntGameVariable("0049");
		auto columns = GameManager::sharedState()->getIntGameVariable("0050");
		m_editButtonBar->reloadItems(rows, columns);
	}

	void createMoveMenu() {
		// Calling the original function
		EditorUI::createMoveMenu();

		this->tryAddButton();
	}

	bool init(LevelEditorLayer* layer) {
		if (!EditorUI::init(layer)) return false;

		// Second chance, in case the bar was not ready inside createMoveMenu
		this->tryAddButton();
		if (!m_fields->m_buttonAdded) {
			log::warn("Geometrize2GD: edit button bar not found, button was not added");
		}

		return true;
	}
};
