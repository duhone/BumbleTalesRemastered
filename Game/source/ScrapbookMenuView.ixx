/*
 *  ScrapbookMenuView.h
 *  Bumble Tales
 *
 *  Created by Robert Shoemate on 7/4/09.
 *  Copyright 2009 Conjured Realms LLC. All rights reserved.
 *
 */
module;

#include <glm/glm.hpp>

export module CR.Game.ScrapbookMenuView;

import CR.Game.IView;
import CR.Game.Event;
import CR.Game.IScrapbookChapter;
import CR.Game.InputButton;
import CR.Game.SBCharacterChapter;
import CR.Game.SBTrophyChapter;
import CR.Game.SBRecordChapter;
import CR.Game.StoryModeSaveInfo;
import CR.Game.ArcadeModeSaveInfo;
import CR.Game.TrophySaveInfo;
import CR.Game.BuildingLevels;
import CR.Game.CharacterLevels;

import CR.Engine;

import std;
import std.compat;

export namespace CR::Game {
	class ScrapbookMenuView : public IView {
	  public:
		ScrapbookMenuView(bool wonGame = false);
		virtual ~ScrapbookMenuView();

		void Update();
		void Render();

		void OnExitButtonClicked();
		void OnPrevButtonClicked();
		void OnNextButtonClicked();
		void OnCharactersButtonClicked();
		void OnRecordsButtonClicked();
		void OnTrophiesButtonClicked();

		void LoadFromArcadeSaveInfo(ArcadeModeSaveInfo* saveInfo);
		void LoadFromTrophySaveInfo(TrophySaveInfo* saveInfo);
		void LoadFromSaveInfo(StoryModeSaveInfo* saveInfo);

		Utility::Event OnExitClicked;

	  private:
		IScrapbookChapter* m_currChapter;
		CR::Engine::Graphics::Handles::Sprite baseSprite;
		CR::Engine::Graphics::Handles::Sprite rimSprite;

		InputButton* nextButton;
		InputButton* prevButton;
		InputButton* exitButton;

		InputButton* charactersButton;
		InputButton* recordsButton;
		InputButton* trophiesButton;

		CharacterLevels* characterLevels;
		BuildingLevels* buildingLevels;

		StoryModeSaveInfo* storyModeSaveInfo;
		ArcadeModeSaveInfo* arcadeModeSaveInfo;
		TrophySaveInfo* trophySaveInfo;
	};
}    // namespace CR::Game

module :private;

namespace cecore  = CR::Engine::Core;
namespace ceaudio = CR::Engine::Audio;
namespace cegraph = CR::Engine::Graphics;
namespace cg      = CR::Game;

using namespace cecore::Literals;

cg::ScrapbookMenuView::ScrapbookMenuView(bool wonGame) {
	cegraph::Sprites::Create("ScrapbookBG"_hash64, baseSprite);
	cegraph::Sprites::SetPositions(baseSprite, glm::vec2(0, 0));
	cegraph::Sprites::SetZOrders(baseSprite, 50);

	cegraph::Sprites::Create("ScrapbookCategoryRim"_hash64, rimSprite);
	cegraph::Sprites::SetPositions(rimSprite, glm::vec2(11, 13));
	cegraph::Sprites::SetZOrders(rimSprite, 80);

	exitButton = new InputButton();
	exitButton->SetSpriteAndBounds(224, 864, "ScrapbookButton_Exit"_hash64, 90);
	exitButton->OnClicked += Utility::Delegate(this, &ScrapbookMenuView::OnExitButtonClicked);
	exitButton->SetSound("shopopen"_hash64);

	prevButton = new InputButton();
	prevButton->SetSpriteAndBounds(4, 864, "ScrapbookButton_LArrow"_hash64, 80);
	prevButton->OnClicked += Utility::Delegate(this, &ScrapbookMenuView::OnPrevButtonClicked);
	prevButton->SetSound("scrapbookpageturn1"_hash64);

	nextButton = new InputButton();
	nextButton->SetSpriteAndBounds(434, 864, "ScrapbookButton_RArrow"_hash64, 90);
	nextButton->OnClicked += Utility::Delegate(this, &ScrapbookMenuView::OnNextButtonClicked);
	nextButton->SetSound("scrapbookpageturn1"_hash64);

	charactersButton = new InputButton();
	charactersButton->SetSpriteAndBounds(2, 10, "ScrapbookButton_Characters"_hash64, 90);
	charactersButton->OnClicked += Utility::Delegate(this, &ScrapbookMenuView::OnCharactersButtonClicked);
	charactersButton->SetSound("shopopen"_hash64);

	recordsButton = new InputButton();
	recordsButton->SetSpriteAndBounds(212, 10, "ScrapbookButton_Records"_hash64, 90);
	recordsButton->OnClicked += Utility::Delegate(this, &ScrapbookMenuView::OnRecordsButtonClicked);
	recordsButton->SetSound("shopopen"_hash64);

	trophiesButton = new InputButton();
	trophiesButton->SetSpriteAndBounds(422, 10, "ScrapbookButton_Trophies"_hash64, 90);
	trophiesButton->OnClicked += Utility::Delegate(this, &ScrapbookMenuView::OnTrophiesButtonClicked);
	trophiesButton->SetSound("shopopen"_hash64);

	m_currChapter = new SBCharacterChapter(wonGame);

	auto musicHandle = ceaudio::Music::GetHandle("bgmScrapbook"_hash64);
	ceaudio::Music::Play(musicHandle);
}

cg::ScrapbookMenuView::~ScrapbookMenuView() {
	cegraph::Sprites::Delete(baseSprite);
	cegraph::Sprites::Delete(rimSprite);
	delete exitButton;
	delete prevButton;
	delete nextButton;
	delete charactersButton;
	delete recordsButton;
	delete trophiesButton;
	delete m_currChapter;
}

void cg::ScrapbookMenuView::Update() {
	m_currChapter->Update();
	nextButton->Update();
	prevButton->Update();
	exitButton->Update();
	charactersButton->Update();
	recordsButton->Update();
	trophiesButton->Update();
}

void cg::ScrapbookMenuView::Render() {
	prevButton->Render();
	exitButton->Render();
	nextButton->Render();
	charactersButton->Render();
	recordsButton->Render();
	trophiesButton->Render();
	m_currChapter->Render();
}

void cg::ScrapbookMenuView::OnExitButtonClicked() {
	OnExitClicked();
}

void cg::ScrapbookMenuView::OnPrevButtonClicked() {
	m_currChapter->PrevPage();
}

void cg::ScrapbookMenuView::OnNextButtonClicked() {
	m_currChapter->NextPage();
}

void cg::ScrapbookMenuView::OnCharactersButtonClicked() {
	if(m_currChapter->GetChapterType() == CharactersChapter) return;

	delete m_currChapter;
	m_currChapter = new SBCharacterChapter();
	((SBCharacterChapter*)m_currChapter)->SetHasWonGame(storyModeSaveInfo->GetHasWonGame());
	((SBCharacterChapter*)m_currChapter)->SetCharacterLevels(characterLevels);

	cegraph::Sprites::SetPositions(rimSprite, glm::vec2(11, 13));
}

void cg::ScrapbookMenuView::OnRecordsButtonClicked() {
	if(m_currChapter->GetChapterType() == RecordsChapter) return;

	delete m_currChapter;
	m_currChapter = new SBRecordChapter();
	((SBRecordChapter*)m_currChapter)->LoadFromArcadeSaveInfo(arcadeModeSaveInfo);
	((SBRecordChapter*)m_currChapter)->LoadFromStorySaveInfo(storyModeSaveInfo);

	cegraph::Sprites::SetPositions(rimSprite, glm::vec2(221, 13));
}

void cg::ScrapbookMenuView::OnTrophiesButtonClicked() {
	if(m_currChapter->GetChapterType() == TrophiesChapter) return;

	delete m_currChapter;
	m_currChapter = new SBTrophyChapter();
	((SBTrophyChapter*)m_currChapter)->LoadFromTrophySaveInfo(trophySaveInfo);

	cegraph::Sprites::SetPositions(rimSprite, glm::vec2(431, 13));
}

void cg::ScrapbookMenuView::LoadFromSaveInfo(StoryModeSaveInfo* saveInfo) {
	storyModeSaveInfo = saveInfo;

	characterLevels = saveInfo->GetCharacterLevels();
	buildingLevels  = saveInfo->GetBuildingLevels();

	if(m_currChapter != nullptr && m_currChapter->GetChapterType() == CharactersChapter) {
		((SBCharacterChapter*)m_currChapter)->SetCharacterLevels(characterLevels);
		((SBCharacterChapter*)m_currChapter)->SetHasWonGame(storyModeSaveInfo->GetHasWonGame());
	}
}

void cg::ScrapbookMenuView::LoadFromArcadeSaveInfo(ArcadeModeSaveInfo* saveInfo) {
	arcadeModeSaveInfo = saveInfo;
}

void cg::ScrapbookMenuView::LoadFromTrophySaveInfo(TrophySaveInfo* saveInfo) {
	trophySaveInfo = saveInfo;
}