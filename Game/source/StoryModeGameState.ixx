/*
 *  StoryModeGameState.h
 *  Bumble Tales
 *
 *  Created by Robert Shoemate on 5/22/09.
 *  Copyright 2009 Conjured Realms LLC. All rights reserved.
 *
 */

export module CR.Game.StoryModeGameState;

import CR.Game.ArcadeModeSaveInfo;
import CR.Game.CharacterBonusView;
import CR.Game.CharacterLevels;
import CR.Game.Constants;
import CR.Game.Event;
import CR.Game.FSM;
import CR.Game.HelpMenuView;
import CR.Game.ISaveOnTerminate;
import CR.Game.IView;
import CR.Game.OptionsMenuView;
import CR.Game.PauseMenuView;
import CR.Game.SaveGameManager;
import CR.Game.ScrapbookMenuView;
import CR.Game.SettingsSaveInfo;
import CR.Game.ShopMenuView;
import CR.Game.StoryModeSaveInfo;
import CR.Game.StoryModeScoreView;
import CR.Game.StoryModeStructures;
import CR.Game.StoryModeView;
import CR.Game.TrophySaveInfo;

import CR.Engine;

import std;
import std.compat;

export namespace CR::Game {
	class StoryModeGameState : public CR::Utility::IState, public ISaveOnTerminate {
	  public:
		StoryModeGameState() = default;
		~StoryModeGameState() override;

		StoryModeGameState(const StoryModeGameState&)            = delete;
		StoryModeGameState& operator=(const StoryModeGameState&) = delete;

		// IState
		bool Begin() override;
		void End() override;
		int Process() override;

		// ISaveOnTerminate
		void OnSaveOnTerminate() override;

	  private:
		enum class SubviewType { None, Pause, Options, HowToPlay, Scrapbook, Score, CharacterBonus, Store };

		void OnShowMainMenu();
		void OnShowPauseMenu();
		void OnShowOptionsMenu();
		void OnShowHowToPlayMenu();
		void OnShowScrapbookMenu();
		void ShowWinningScrapbookMenu();
		void OnShowScoreScreen(StoryModeScoreData* scoreData);
		void OnShowCharacterBonusMenu();
		void OnShowStore();
		void OnCloseSubview();
		void OnCloseOptionsMenu();
		void OnCloseCharacterBonusMenu();
		void OnCloseStore();
		void OnCloseScoreView();
		void OnChangeCharacter();

		void PlayStoryMusic();
		void ReleaseViews();

		// The new subview replaces the current one at the start of the next Process, the current one may be the
		// caller.
		template<typename ViewT, typename... ArgsT>
		ViewT& RequestSubview(SubviewType type, ArgsT&&... args) {
			auto view          = std::make_unique<ViewT>(std::forward<ArgsT>(args)...);
			ViewT& result      = *view;
			requestSubview     = std::move(view);
			requestSubviewType = type;
			storyModeView->PauseAnimation(true);
			return result;
		}

		template<typename ViewT>
		ViewT* GetSubview(SubviewType type) {
			return subViewType == type ? static_cast<ViewT*>(subView.get()) : nullptr;
		}

		std::optional<StoryModeView> storyModeView;
		std::unique_ptr<IView> subView;
		SubviewType subViewType{SubviewType::None};
		std::unique_ptr<IView> requestSubview;
		SubviewType requestSubviewType{SubviewType::None};

		std::unique_ptr<StoryModeSaveInfo> storyModeSaveInfo;
		std::unique_ptr<SettingsSaveInfo> settingsSaveInfo;
		std::unique_ptr<TrophySaveInfo> trophySaveInfo;
		std::unique_ptr<ArcadeModeSaveInfo> arcadeModeSaveInfo;

		bool m_requestMainMenu{false};
		bool m_requestCloseSubview{false};
		bool m_requestWonGame{false};
	};
}    // namespace CR::Game

module :private;

namespace ceaudio = CR::Engine::Audio;
namespace cecore  = CR::Engine::Core;
namespace cg      = CR::Game;

using namespace cecore::Literals;

cg::StoryModeGameState::~StoryModeGameState() {
	ReleaseViews();
}

bool cg::StoryModeGameState::Begin() {
	storyModeSaveInfo.reset(GetSaveGameManager().LoadStoryModeSaveInfo());
	settingsSaveInfo.reset(GetSaveGameManager().LoadSettingsSaveInfo());
	trophySaveInfo.reset(GetSaveGameManager().LoadTrophySaveInfo());
	arcadeModeSaveInfo.reset(GetSaveGameManager().LoadArcadeModeSaveInfo());

	m_requestMainMenu     = false;
	m_requestCloseSubview = false;
	m_requestWonGame      = false;

	storyModeView.emplace();
	storyModeView->OnShowPauseMenu += CR::Utility::Delegate(this, &StoryModeGameState::OnShowPauseMenu);
	storyModeView->OnShowStore += CR::Utility::Delegate(this, &StoryModeGameState::OnShowStore);
	storyModeView->OnShowScoreScreen +=
		CR::Utility::Delegate1<StoryModeGameState, StoryModeScoreData*>(this, &StoryModeGameState::OnShowScoreScreen);
	storyModeView->OnShowCharacterBonusMenu +=
		CR::Utility::Delegate(this, &StoryModeGameState::OnShowCharacterBonusMenu);

	storyModeView->LoadFromSaveInfo(storyModeSaveInfo.get());
	storyModeView->LoadFromTrophySaveInfo(trophySaveInfo.get());
	storyModeView->LoadArcadeBlocksCleared(arcadeModeSaveInfo.get());
	storyModeView->LoadFromSettingsSaveInfo(settingsSaveInfo.get());
	GetSaveGameManager().SetCurrentSaveOnTerminate(this);
	return true;
}

void cg::StoryModeGameState::End() {
	OnSaveOnTerminate();
	GetSaveGameManager().SetCurrentSaveOnTerminate(nullptr);

	ReleaseViews();
	storyModeSaveInfo.reset();
	settingsSaveInfo.reset();
	trophySaveInfo.reset();
	arcadeModeSaveInfo.reset();
}

int cg::StoryModeGameState::Process() {
	if(requestSubview) {
		subView            = std::move(requestSubview);
		subViewType        = requestSubviewType;
		requestSubviewType = SubviewType::None;
	}

	if(!storyModeView->IsPaused()) { storyModeView->Update(); }

	if(subView) { subView->Update(); }

	storyModeView->Render();

	if(subView) { subView->Render(); }

	if(m_requestMainMenu) {
		m_requestMainMenu = false;
		return Constants::MAIN_MENU_STATE;
	}

	if(m_requestCloseSubview) {
		m_requestCloseSubview = false;

		subView.reset();
		subViewType = SubviewType::None;

		storyModeView->PauseAnimation(false);
	}

	if(m_requestWonGame) {
		storyModeSaveInfo->SetHasWonGame(true);
		GetSaveGameManager().SaveStoryModeSaveInfo(storyModeSaveInfo.get());
		GetSaveGameManager().SaveTrophySaveInfo(trophySaveInfo.get());
		ShowWinningScrapbookMenu();
		storyModeView->LoadStarBonusSaveInfo(storyModeSaveInfo.get());
		m_requestWonGame = false;
	}

	return CR::Utility::IState::UNCHANGED;
}

void cg::StoryModeGameState::OnShowMainMenu() {
	m_requestMainMenu = true;
}

void cg::StoryModeGameState::OnShowPauseMenu() {
	storyModeView->WriteToTrophySaveInfo(trophySaveInfo.get());

	PauseMenuView& view = RequestSubview<PauseMenuView>(SubviewType::Pause);
	view.OnMainMenuClicked += CR::Utility::Delegate(this, &StoryModeGameState::OnShowMainMenu);
	view.OnResumeGameClicked += CR::Utility::Delegate(this, &StoryModeGameState::OnCloseSubview);
	view.OnOptionsClicked += CR::Utility::Delegate(this, &StoryModeGameState::OnShowOptionsMenu);
	view.OnHowToPlayClicked += CR::Utility::Delegate(this, &StoryModeGameState::OnShowHowToPlayMenu);
	view.OnScrapbookClicked += CR::Utility::Delegate(this, &StoryModeGameState::OnShowScrapbookMenu);

	PlayStoryMusic();
}

void cg::StoryModeGameState::OnShowOptionsMenu() {
	OptionsMenuView& view = RequestSubview<OptionsMenuView>(SubviewType::Options, false);
	view.OnExitClicked += CR::Utility::Delegate(this, &StoryModeGameState::OnCloseOptionsMenu);
	view.LoadFromSaveInfo(settingsSaveInfo.get());
}

void cg::StoryModeGameState::OnCloseOptionsMenu() {
	if(OptionsMenuView* view = GetSubview<OptionsMenuView>(SubviewType::Options)) {
		view->WriteToSaveInfo(settingsSaveInfo.get());
	}
	GetSaveGameManager().SaveSettingsSaveInfo(settingsSaveInfo.get());
	storyModeView->LoadFromSettingsSaveInfo(settingsSaveInfo.get());
	OnShowPauseMenu();
}

void cg::StoryModeGameState::OnCloseCharacterBonusMenu() {
	if(CharacterBonusView* view = GetSubview<CharacterBonusView>(SubviewType::CharacterBonus)) {
		view->WriteToSaveInfo(storyModeSaveInfo.get());
		storyModeView->SetCharacterBonus(view->GetCurrentCharacter(), view->GetCurrentCharacterLevel());
	}
	OnCloseSubview();
}

void cg::StoryModeGameState::OnCloseStore() {
	ShopMenuView* view = GetSubview<ShopMenuView>(SubviewType::Store);
	if(view == nullptr) { return; }

	view->WriteToSaveInfo(storyModeSaveInfo.get());

	// Automatically select a character if one has been purchased and none is selected yet, the last one in the
	// list wins.
	if(storyModeSaveInfo->GetCurrentCharacter() == NoCharacter) {
		const CharacterLevels* cLevels = storyModeSaveInfo->GetCharacterLevels();
		for(int i = Mayor; i < NoCharacter; ++i) {
			const auto charName = static_cast<CharacterName>(i);
			if(cLevels->GetCharacterLevel(charName) > 0) { storyModeSaveInfo->SetCurrentCharacter(charName); }
		}
	}

	storyModeView->LoadStarBonusSaveInfo(storyModeSaveInfo.get());
	OnCloseSubview();

	// Buying everything in the store wins the game.
	if(!storyModeSaveInfo->GetHasWonGame() && view->GetHasEverything()) { m_requestWonGame = true; }
}

void cg::StoryModeGameState::OnShowHowToPlayMenu() {
	HelpMenuView& view = RequestSubview<HelpMenuView>(SubviewType::HowToPlay, false);
	view.OnExitClicked += CR::Utility::Delegate(this, &StoryModeGameState::OnShowPauseMenu);
}

void cg::StoryModeGameState::OnShowScrapbookMenu() {
	ScrapbookMenuView& view = RequestSubview<ScrapbookMenuView>(SubviewType::Scrapbook);
	view.OnExitClicked += CR::Utility::Delegate(this, &StoryModeGameState::OnShowPauseMenu);
	storyModeView->WriteToSaveInfo(storyModeSaveInfo.get());
	view.LoadFromSaveInfo(storyModeSaveInfo.get());
	view.LoadFromArcadeSaveInfo(arcadeModeSaveInfo.get());
	view.LoadFromTrophySaveInfo(trophySaveInfo.get());
}

void cg::StoryModeGameState::ShowWinningScrapbookMenu() {
	ScrapbookMenuView& view = RequestSubview<ScrapbookMenuView>(SubviewType::Scrapbook, true);
	view.OnExitClicked += CR::Utility::Delegate(this, &StoryModeGameState::OnShowPauseMenu);
	storyModeView->WriteToSaveInfo(storyModeSaveInfo.get());
	view.LoadFromSaveInfo(storyModeSaveInfo.get());
	view.LoadFromArcadeSaveInfo(arcadeModeSaveInfo.get());
	view.LoadFromTrophySaveInfo(trophySaveInfo.get());
}

void cg::StoryModeGameState::OnShowScoreScreen(StoryModeScoreData* scoreData) {
	StoryModeScoreView& view = RequestSubview<StoryModeScoreView>(SubviewType::Score, scoreData);
	view.OnResumeGameClicked += CR::Utility::Delegate(this, &StoryModeGameState::OnCloseScoreView);
}

void cg::StoryModeGameState::OnCloseScoreView() {
	OnCloseSubview();
	PlayStoryMusic();
	storyModeView->TriggerTouchToEnterStore();
}

void cg::StoryModeGameState::OnShowCharacterBonusMenu() {
	CharacterBonusView& view = RequestSubview<CharacterBonusView>(SubviewType::CharacterBonus);
	view.OnClose += CR::Utility::Delegate(this, &StoryModeGameState::OnCloseCharacterBonusMenu);
	view.OnChangeCharacter += CR::Utility::Delegate(this, &StoryModeGameState::OnChangeCharacter);
	view.LoadFromSaveInfo(storyModeSaveInfo.get());
}

void cg::StoryModeGameState::OnShowStore() {
	ShopMenuView& view = RequestSubview<ShopMenuView>(SubviewType::Store);
	view.OnClose += CR::Utility::Delegate(this, &StoryModeGameState::OnCloseStore);
	storyModeView->WriteToSaveInfo(storyModeSaveInfo.get());
	view.LoadFromSaveInfo(storyModeSaveInfo.get());
}

void cg::StoryModeGameState::OnCloseSubview() {
	m_requestCloseSubview = true;
}

void cg::StoryModeGameState::OnChangeCharacter() {
	if(CharacterBonusView* view = GetSubview<CharacterBonusView>(SubviewType::CharacterBonus)) {
		storyModeView->SetCharacterBonus(view->GetCurrentCharacter(), view->GetCurrentCharacterLevel());
	}
}

void cg::StoryModeGameState::OnSaveOnTerminate() {
	if(OptionsMenuView* view = GetSubview<OptionsMenuView>(SubviewType::Options)) {
		view->WriteToSaveInfo(settingsSaveInfo.get());
	}

	storyModeView->WriteToTrophySaveInfo(trophySaveInfo.get());
	storyModeView->WriteToSaveInfo(storyModeSaveInfo.get());
	GetSaveGameManager().SaveStoryModeSaveInfo(storyModeSaveInfo.get());
	GetSaveGameManager().SaveSettingsSaveInfo(settingsSaveInfo.get());
	GetSaveGameManager().SaveTrophySaveInfo(trophySaveInfo.get());
}

void cg::StoryModeGameState::PlayStoryMusic() {
	const int modLevel = (storyModeView->GetCurrentLevel() - 1) % 10;
	if(modLevel < 5) {
		ceaudio::Music::Play(ceaudio::Music::GetHandle("bgmStory1"_hash64));
	} else {
		ceaudio::Music::Play(ceaudio::Music::GetHandle("bgmStory2"_hash64));
	}
}

// Subviews first, the score view points into the story view.
void cg::StoryModeGameState::ReleaseViews() {
	requestSubview.reset();
	requestSubviewType = SubviewType::None;
	subView.reset();
	subViewType = SubviewType::None;
	storyModeView.reset();
}
