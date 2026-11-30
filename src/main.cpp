#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

enum class PanModifier {
	Shift,
	Control,
	Alt
};

class $modify(EdgePanEditorUI, EditorUI) {
	struct Fields {
		float m_edgeOffset = Mod::get()->getSettingValue<float>("edge-zone-size");
		float m_panSpeed = Mod::get()->getSettingValue<float>("pan-speed");

		bool m_secondarySpeedEnabled = Mod::get()->getSettingValue<bool>("enable-secondary-speed");
		float m_secondarySpeed = Mod::get()->getSettingValue<float>("secondary-pan-speed");
		PanModifier m_secondarySpeedKey = []() -> PanModifier {
			std::string secondarySpeedKey = Mod::get()->getSettingValue<std::string>("secondary-speed-modifier");
			if(secondarySpeedKey == "Ctrl") {
				return PanModifier::Control;
			} else if(secondarySpeedKey == "Alt") {
				return PanModifier::Alt;
			}
			return PanModifier::Shift;
		}();

		CCRect m_leftRect;
		CCRect m_rightRect;
		CCRect m_topRect;
		CCRect m_bottomRect;
	};

	bool init(LevelEditorLayer* editorLayer) {
		if (!EditorUI::init(editorLayer)) return false;

		auto fields = m_fields.self();
		auto winSize = CCDirector::get()->getWinSize();

		fields->m_leftRect = CCRect(0, 0, fields->m_edgeOffset, winSize.height);
		fields->m_rightRect = CCRect(winSize.width - fields->m_edgeOffset, 0, fields->m_edgeOffset, winSize.height);
		fields->m_topRect = CCRect(0, winSize.height - fields->m_edgeOffset, winSize.width, fields->m_edgeOffset);
		fields->m_bottomRect = CCRect(0, 0, winSize.width, fields->m_edgeOffset);

		CCScheduler::get()->scheduleSelector(
			schedule_selector(EdgePanEditorUI::updateEdgePan),
			this,
			0,
			false
		);

		return true;
	}

	void updateEdgePan(float dt) {
		if(m_editorLayer->m_playbackMode == PlaybackMode::Playing) return;

		auto fields = m_fields.self();
		auto kbd = CCKeyboardDispatcher::get();

		auto mousePos = getMousePos();
		auto delta = CCPoint{0.0f, 0.0f};
		auto panSpeed = fields->m_panSpeed;

		if(fields->m_secondarySpeedEnabled) {
			bool modifierPressed = false;
			switch(fields->m_secondarySpeedKey) {
				case PanModifier::Shift:
					modifierPressed = kbd->getShiftKeyPressed();
					break;
				case PanModifier::Control:
					modifierPressed = kbd->getControlKeyPressed();
					break;
				case PanModifier::Alt:
					modifierPressed = kbd->getAltKeyPressed();
					break;
			}
			if(modifierPressed) panSpeed = fields->m_secondarySpeed;
		}

		if(fields->m_leftRect.containsPoint(mousePos)) {
			delta.x += panSpeed;
		}
		if(fields->m_rightRect.containsPoint(mousePos)) {
			delta.x -= panSpeed;
		}
		if(fields->m_topRect.containsPoint(mousePos)) {
			delta.y -= panSpeed;
		}
		if(fields->m_bottomRect.containsPoint(mousePos)) {
			delta.y += panSpeed;
		}

		if(!delta.isZero()) {
			if(auto handlers = kbd->m_pHandlers) {
				if(handlers->count() > 0) {
					auto lastDelegate = static_cast<CCKeyboardHandler*>(handlers->lastObject())->getDelegate();
					if(typeinfo_cast<EditorUI*>(lastDelegate) || typeinfo_cast<EditorWindowPopup*>(lastDelegate)) {
						EditorUI::moveGamelayer(delta * dt * 60.0f);
						EditorUI::updateSlider();
					}
				}
			}
		}
	}
};