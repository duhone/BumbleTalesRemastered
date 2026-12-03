/*
 *  CharacterBonusView.h
 *  Bumble Tales
 *
 *  Created by Robert Shoemate on 6/30/09.
 *  Copyright 2009 Conjured Realms LLC. All rights reserved.
 *
 */
module;

#include <glm/glm.hpp>

export module CR.Game.CharacterBonusView;

import CR.Game.CharacterLevels;
import CR.Game.Event;
import CR.Game.InputButton;
import CR.Game.IView;
import CR.Game.RadioButtonControl;
import CR.Game.StoryModeSaveInfo;

import CR.Engine;

import std;
import std.compat;

export namespace CR::Game {
	class CharacterBonusView : public IView {
	  public:
		CharacterBonusView();
		~CharacterBonusView();

		CharacterBonusView(const CharacterBonusView&)            = delete;
		CharacterBonusView& operator=(const CharacterBonusView&) = delete;

		void Update() override;
		void Render() override;

		void LoadFromSaveInfo(StoryModeSaveInfo* saveInfo);
		void WriteToSaveInfo(StoryModeSaveInfo* saveInfo);

		CR::Utility::Event OnClose;
		CR::Utility::Event OnChangeCharacter;

		CharacterName GetCurrentCharacter() const { return currCharacter; }
		int GetCurrentCharacterLevel();

	  private:
		static constexpr int c_characterCount = 12;

		void OnRadioButtonSelected(int _value);
		void OnCloseButtonPressed();

		CR::Engine::Graphics::Handles::Sprite baseSprite;
		InputButton closeButton;
		std::array<RadioButtonControl, c_characterCount> m_radioButtons;
		CharacterName currCharacter;
		CharacterLevels* cLevels;
	};
}    // namespace CR::Game

module :private;

namespace cecore  = CR::Engine::Core;
namespace cegraph = CR::Engine::Graphics;
namespace cg      = CR::Game;

using namespace cecore::Literals;

namespace {
	constexpr uint8_t c_baseZ    = 50;
	constexpr uint8_t c_contentZ = 60;

	template<size_t... Is>
	std::array<cg::RadioButtonControl, sizeof...(Is)> MakeRadioButtons(std::index_sequence<Is...>) {
		return {{(static_cast<void>(Is), cg::RadioButtonControl("CharacterBonusMenuCharacterActive"_hash64,
																"CharacterBonusMenuCharacterDim1"_hash64,
																c_contentZ))...}};
	}
}    // namespace

cg::CharacterBonusView::CharacterBonusView() :
	m_radioButtons(MakeRadioButtons(std::make_index_sequence<c_characterCount>{})), currCharacter(NoCharacter),
	cLevels(nullptr) {
	cegraph::Sprites::Create("CharacterBonusMenuCharacterBonusBase"_hash64, baseSprite);
	cegraph::Sprites::SetPositions(baseSprite, glm::vec2(0, 0));
	cegraph::Sprites::SetZOrders(baseSprite, c_baseZ);

	closeButton.SetSpriteAndBounds(220, 840, "CharacterBonusMenuButton_Close"_hash64, c_contentZ);
	closeButton.OnClicked += CR::Utility::Delegate(this, &CharacterBonusView::OnCloseButtonPressed);
	closeButton.SetSound("shopopen"_hash64);

	int i = 0;
	for(int y = 0; y < 4; y++) {
		for(int x = 0; x < 3; x++) {
			m_radioButtons[i].SetPositionAndBounds(74 + x * 178, 150 + y * 168, 136, 136);
			m_radioButtons[i].OnRadioButtonSelected +=
				CR::Utility::Delegate1<CharacterBonusView, int>(this, &CharacterBonusView::OnRadioButtonSelected);
			m_radioButtons[i].SetValue(i);
			i++;
		}
	}
}

cg::CharacterBonusView::~CharacterBonusView() {
	cegraph::Sprites::Delete(baseSprite);
}

void cg::CharacterBonusView::Update() {
	closeButton.Update();

	for(auto& radioButton : m_radioButtons) { radioButton.Update(); }
}

void cg::CharacterBonusView::Render() {
	closeButton.Render();

	for(auto& radioButton : m_radioButtons) { radioButton.Render(); }
}

void cg::CharacterBonusView::LoadFromSaveInfo(StoryModeSaveInfo* saveInfo) {
	cLevels = saveInfo->GetCharacterLevels();

	for(int i = 0; i < c_characterCount; i++) {
		m_radioButtons[i].Disabled(cLevels->GetCharacterLevel(static_cast<CharacterName>(i)) <= 0);
	}
	currCharacter = saveInfo->GetCurrentCharacter();

	if(currCharacter != NoCharacter) { m_radioButtons[currCharacter].Select(); }
}

int cg::CharacterBonusView::GetCurrentCharacterLevel() {
	if(currCharacter != NoCharacter && cLevels != nullptr) { return cLevels->GetCharacterLevel(currCharacter); }

	return 0;
}

void cg::CharacterBonusView::WriteToSaveInfo(StoryModeSaveInfo* saveInfo) {
	saveInfo->SetCurrentCharacter(currCharacter);
}

void cg::CharacterBonusView::OnRadioButtonSelected(int _value) {
	for(auto& radioButton : m_radioButtons) {
		if(radioButton.GetValue() != _value) { radioButton.Deselect(); }
	}

	currCharacter = static_cast<CharacterName>(_value);
	OnChangeCharacter();
}

void cg::CharacterBonusView::OnCloseButtonPressed() {
	OnClose();
}
