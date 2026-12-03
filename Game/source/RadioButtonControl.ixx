/*
 *  RadioButtonControl.h
 *  Bumble Tales
 *
 *  Created by Robert Shoemate on 6/30/09.
 *  Copyright 2009 Conjured Realms LLC. All rights reserved.
 *
 */
module;

#include <glm/glm.hpp>

export module CR.Game.RadioButtonControl;

import CR.Game.IInputObject;
import CR.Game.Event;

import CR.Engine;

import std;
import std.compat;

export namespace CR::Game {
	class RadioButtonControl : public IInputObject {
	  public:
		RadioButtonControl(uint64_t selectedImgHash, uint64_t disabledImgHash, uint8_t zPos = 40);
		virtual ~RadioButtonControl();

		RadioButtonControl(const RadioButtonControl&)            = delete;
		RadioButtonControl& operator=(const RadioButtonControl&) = delete;

		// Input_Object
		void Update() override;
		void Render();

		void Reset() {};
		void FreeResources() {};

		void SetPositionAndBounds(int x, int y, int width, int height);

		void SetValue(int _value) { m_value = _value; }
		int GetValue() const { return m_value; }

		void Select();
		void Deselect() { m_isSelected = false; }

		CR::Utility::Event1<int> OnRadioButtonSelected;

	  private:
		Rect bounds;
		CR::Engine::Graphics::Handles::Sprite selectedSprite;
		CR::Engine::Graphics::Handles::Sprite disabledSprite;
		bool m_isSelected;
		std::vector<RadioButtonControl*> friendRadioButtons;
		int m_value{};
	};
}    // namespace CR::Game

module :private;

namespace cecore  = CR::Engine::Core;
namespace ceinput = CR::Engine::Input;
namespace cegraph = CR::Engine::Graphics;
namespace cg      = CR::Game;

cg::RadioButtonControl::RadioButtonControl(uint64_t selectedImgHash, uint64_t disabledImgHash, uint8_t zPos) {
	cegraph::Sprites::Create(disabledImgHash, disabledSprite);
	cegraph::Sprites::SetZOrders(disabledSprite, zPos);

	cegraph::Sprites::Create(selectedImgHash, selectedSprite);
	cegraph::Sprites::SetZOrders(selectedSprite, zPos);

	m_isSelected = false;
}

cg::RadioButtonControl::~RadioButtonControl() {
	cegraph::Sprites::Delete(disabledSprite);
	cegraph::Sprites::Delete(selectedSprite);
}

void cg::RadioButtonControl::Update() {
	if(PollClick(bounds) == ClickEvent::Pressed) {
		m_isSelected = true;
		OnRadioButtonSelected(m_value);
	}
}

void cg::RadioButtonControl::Render() {
	cegraph::Sprites::SetVisibilities(disabledSprite, m_disabled);
	cegraph::Sprites::SetVisibilities(selectedSprite, !m_disabled && m_isSelected);
}

void cg::RadioButtonControl::SetPositionAndBounds(int x, int y, int width, int height) {
	bounds.left   = x;
	bounds.top    = y;
	bounds.right  = width;
	bounds.bottom = height;

	glm::uvec2 disabledSize;
	glm::uvec2 selectedSize;
	cegraph::Sprites::GetSizes(disabledSprite, disabledSize);
	cegraph::Sprites::GetSizes(selectedSprite, selectedSize);

	// Both sprites share a center, offset from the top left of the bounds by half the disabled sprite's width
	const glm::vec2 center{x + disabledSize.x / 2.0f, y + disabledSize.x / 2.0f};
	cegraph::Sprites::SetPositions(disabledSprite, center - glm::vec2{disabledSize} / 2.0f);
	cegraph::Sprites::SetPositions(selectedSprite, center - glm::vec2{selectedSize} / 2.0f);
}

void cg::RadioButtonControl::Select() {
	if(!m_disabled) {
		m_isSelected = true;
		OnRadioButtonSelected(m_value);
	}
}
