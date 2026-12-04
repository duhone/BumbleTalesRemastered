/*
 *  ArcadeModeGameState.h
 *  Bumble Tales
 *
 *  Created by Robert Shoemate on 7/30/09.
 *  Copyright 2009 Conjured Realms LLC. All rights reserved.
 *
 */

export module CR.Game.ArcadeModeGameState;

import CR.Game.ArcadeModeSaveInfo;
import CR.Game.ArcadeModeScoreView;
import CR.Game.ArcadeModeStructures;
import CR.Game.ArcadeModeView;
import CR.Game.CharacterBonusView;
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
import CR.Game.StoryModeSaveInfo;
import CR.Game.TrophySaveInfo;

import CR.Engine;

import std;
import std.compat;

export namespace CR::Game {
	class ArcadeModeGameState : public CR::Utility::IState, public ISaveOnTerminate {
	  public:
		ArcadeModeGameState() = default;
		~ArcadeModeGameState() override;

		ArcadeModeGameState(const ArcadeModeGameState&)            = delete;
		ArcadeModeGameState& operator=(const ArcadeModeGameState&) = delete;

		// IState
		bool Begin() override;
		void End() override;
		int Process() override;

		// ISaveOnTerminate
		void OnSaveOnTerminate() override;

	  private:
		enum class SubviewType { None, Pause, Options, HowToPlay, Scrapbook, Score, CharacterBonus };

		void OnShowMainMenu();
		void OnShowPauseMenu();
		void OnShowOptionsMenu();
		void OnCloseOptionsMenu();
		void OnShowHowToPlayMenu();
		void OnShowScrapbookMenu();
		void OnShowScoreScreen(ArcadeModeScoreData* scoreData);
		void OnShowCharacterBonusMenu();
		void OnCloseCharacterBonusMenu();
		void OnChangeCharacter();
		void OnStartNewGame();
		void OnCloseSubview();

		void PlayArcadeMusic();
		void ReleaseViews();

		// The new subview replaces the current one at the start of the next Process, the current one may be the
		// caller.
		template<typename ViewT, typename... ArgsT>
		ViewT& RequestSubview(SubviewType type, ArgsT&&... args) {
			auto view          = std::make_unique<ViewT>(std::forward<ArgsT>(args)...);
			ViewT& result      = *view;
			requestSubview     = std::move(view);
			requestSubviewType = type;
			arcadeModeView->PauseAnimation(true);
			return result;
		}

		template<typename ViewT>
		ViewT* GetSubview(SubviewType type) {
			return subViewType == type ? static_cast<ViewT*>(subView.get()) : nullptr;
		}

		std::optional<ArcadeModeView> arcadeModeView;
		std::unique_ptr<IView> subView;
		SubviewType subViewType{SubviewType::None};
		std::unique_ptr<IView> requestSubview;
		SubviewType requestSubviewType{SubviewType::None};

		std::unique_ptr<StoryModeSaveInfo> storyModeSaveInfo;
		std::unique_ptr<ArcadeModeSaveInfo> arcadeModeSaveInfo;
		std::unique_ptr<SettingsSaveInfo> settingsSaveInfo;
		std::unique_ptr<TrophySaveInfo> trophySaveInfo;

		bool m_requestMainMenu{false};
		bool m_requestCloseSubview{false};
	};
}    // namespace CR::Game

module :private;

namespace ceaudio = CR::Engine::Audio;
namespace cecore  = CR::Engine::Core;
namespace cg      = CR::Game;

using namespace cecore::Literals;

cg::ArcadeModeGameState::~ArcadeModeGameState() {
	ReleaseViews();
}

bool cg::ArcadeModeGameState::Begin() {
	storyModeSaveInfo.reset(GetSaveGameManager().LoadStoryModeSaveInfo());
	arcadeModeSaveInfo.reset(GetSaveGameManager().LoadArcadeModeSaveInfo());
	settingsSaveInfo.reset(GetSaveGameManager().LoadSettingsSaveInfo());
	trophySaveInfo.reset(GetSaveGameManager().LoadTrophySaveInfo());

	m_requestMainMenu     = false;
	m_requestCloseSubview = false;

	arcadeModeView.emplace();
	arcadeModeView->OnShowPauseMenu += CR::Utility::Delegate(this, &ArcadeModeGameState::OnShowPauseMenu);
	arcadeModeView->OnShowScoreScreen += CR::Utility::Delegate1<ArcadeModeGameState, ArcadeModeScoreData*>(
		this, &ArcadeModeGameState::OnShowScoreScreen);
	arcadeModeView->OnShowCharacterBonusMenu +=
		CR::Utility::Delegate(this, &ArcadeModeGameState::OnShowCharacterBonusMenu);

	arcadeModeView->LoadStarBonusSaveInfo(storyModeSaveInfo.get());
	arcadeModeView->LoadFromSaveInfo(arcadeModeSaveInfo.get());
	arcadeModeView->LoadFromTrophySaveInfo(trophySaveInfo.get());
	arcadeModeView->LoadFromSettingsSaveInfo(settingsSaveInfo.get());
	GetSaveGameManager().SetCurrentSaveOnTerminate(this);

	PlayArcadeMusic();
	return true;
}

void cg::ArcadeModeGameState::End() {
	OnSaveOnTerminate();
	GetSaveGameManager().SetCurrentSaveOnTerminate(nullptr);

	ReleaseViews();
	storyModeSaveInfo.reset();
	arcadeModeSaveInfo.reset();
	settingsSaveInfo.reset();
	trophySaveInfo.reset();
}

int cg::ArcadeModeGameState::Process() {
	if(requestSubview) {
		subView            = std::move(requestSubview);
		subViewType        = requestSubviewType;
		requestSubviewType = SubviewType::None;
	}

	if(!arcadeModeView->IsPaused()) { arcadeModeView->Update(); }

	if(subView) { subView->Update(); }

	arcadeModeView->Render();

	if(subView) { subView->Render(); }

	if(m_requestMainMenu) {
		m_requestMainMenu = false;
		return Constants::MAIN_MENU_STATE;
	}

	if(m_requestCloseSubview) {
		m_requestCloseSubview = false;

		subView.reset();
		subViewType = SubviewType::None;

		arcadeModeView->PauseAnimation(false);
	}

	return CR::Utility::IState::UNCHANGED;
}

void cg::ArcadeModeGameState::OnShowMainMenu() {
	m_requestMainMenu = true;
}

void cg::ArcadeModeGameState::OnShowPauseMenu() {
	PlayArcadeMusic();

	PauseMenuView& view = RequestSubview<PauseMenuView>(SubviewType::Pause);
	view.OnMainMenuClicked += CR::Utility::Delegate(this, &ArcadeModeGameState::OnShowMainMenu);
	view.OnResumeGameClicked += CR::Utility::Delegate(this, &ArcadeModeGameState::OnCloseSubview);
	view.OnOptionsClicked += CR::Utility::Delegate(this, &ArcadeModeGameState::OnShowOptionsMenu);
	view.OnHowToPlayClicked += CR::Utility::Delegate(this, &ArcadeModeGameState::OnShowHowToPlayMenu);
	view.OnScrapbookClicked += CR::Utility::Delegate(this, &ArcadeModeGameState::OnShowScrapbookMenu);
}

void cg::ArcadeModeGameState::OnShowOptionsMenu() {
	OptionsMenuView& view = RequestSubview<OptionsMenuView>(SubviewType::Options, false);
	view.OnExitClicked += CR::Utility::Delegate(this, &ArcadeModeGameState::OnCloseOptionsMenu);
	view.LoadFromSaveInfo(settingsSaveInfo.get());
}

void cg::ArcadeModeGameState::OnCloseOptionsMenu() {
	if(OptionsMenuView* view = GetSubview<OptionsMenuView>(SubviewType::Options)) {
		view->WriteToSaveInfo(settingsSaveInfo.get());
	}
	GetSaveGameManager().SaveSettingsSaveInfo(settingsSaveInfo.get());
	arcadeModeView->LoadFromSettingsSaveInfo(settingsSaveInfo.get());
	OnShowPauseMenu();
}

void cg::ArcadeModeGameState::OnShowHowToPlayMenu() {
	HelpMenuView& view = RequestSubview<HelpMenuView>(SubviewType::HowToPlay, false);
	view.OnExitClicked += CR::Utility::Delegate(this, &ArcadeModeGameState::OnShowPauseMenu);
}

void cg::ArcadeModeGameState::OnShowScrapbookMenu() {
	ScrapbookMenuView& view = RequestSubview<ScrapbookMenuView>(SubviewType::Scrapbook);
	view.OnExitClicked += CR::Utility::Delegate(this, &ArcadeModeGameState::OnShowPauseMenu);
	arcadeModeView->WriteToSaveInfo(arcadeModeSaveInfo.get());
	view.LoadFromSaveInfo(storyModeSaveInfo.get());
	view.LoadFromArcadeSaveInfo(arcadeModeSaveInfo.get());
	view.LoadFromTrophySaveInfo(trophySaveInfo.get());
}

void cg::ArcadeModeGameState::OnShowScoreScreen(ArcadeModeScoreData* scoreData) {
	ArcadeModeScoreView& view = RequestSubview<ArcadeModeScoreView>(SubviewType::Score, scoreData);
	view.OnYesClicked += CR::Utility::Delegate(this, &ArcadeModeGameState::OnStartNewGame);
	view.OnNoClicked += CR::Utility::Delegate(this, &ArcadeModeGameState::OnShowMainMenu);
}

void cg::ArcadeModeGameState::OnShowCharacterBonusMenu() {
	CharacterBonusView& view = RequestSubview<CharacterBonusView>(SubviewType::CharacterBonus);
	view.OnClose += CR::Utility::Delegate(this, &ArcadeModeGameState::OnCloseCharacterBonusMenu);
	view.OnChangeCharacter += CR::Utility::Delegate(this, &ArcadeModeGameState::OnChangeCharacter);
	view.LoadFromSaveInfo(storyModeSaveInfo.get());
}

void cg::ArcadeModeGameState::OnCloseCharacterBonusMenu() {
	if(CharacterBonusView* view = GetSubview<CharacterBonusView>(SubviewType::CharacterBonus)) {
		view->WriteToSaveInfo(storyModeSaveInfo.get());
		arcadeModeView->SetCharacterBonus(view->GetCurrentCharacter(), view->GetCurrentCharacterLevel());
	}
	OnCloseSubview();
}

void cg::ArcadeModeGameState::OnChangeCharacter() {
	if(CharacterBonusView* view = GetSubview<CharacterBonusView>(SubviewType::CharacterBonus)) {
		arcadeModeView->SetCharacterBonus(view->GetCurrentCharacter(), view->GetCurrentCharacterLevel());
	}
}

void cg::ArcadeModeGameState::OnStartNewGame() {
	OnCloseSubview();
}

void cg::ArcadeModeGameState::OnCloseSubview() {
	PlayArcadeMusic();
	m_requestCloseSubview = true;
}

void cg::ArcadeModeGameState::OnSaveOnTerminate() {
	if(OptionsMenuView* view = GetSubview<OptionsMenuView>(SubviewType::Options)) {
		view->WriteToSaveInfo(settingsSaveInfo.get());
	}

	arcadeModeView->WriteToSaveInfo(arcadeModeSaveInfo.get());
	arcadeModeView->WriteToTrophySaveInfo(trophySaveInfo.get());
	GetSaveGameManager().SaveArcadeModeSaveInfo(arcadeModeSaveInfo.get());
	GetSaveGameManager().SaveSettingsSaveInfo(settingsSaveInfo.get());
	GetSaveGameManager().SaveTrophySaveInfo(trophySaveInfo.get());
}

void cg::ArcadeModeGameState::PlayArcadeMusic() {
	ceaudio::Music::Play(ceaudio::Music::GetHandle("bgmArcade"_hash64));
}

// Subviews first, the score view points into the arcade view.
void cg::ArcadeModeGameState::ReleaseViews() {
	requestSubview.reset();
	requestSubviewType = SubviewType::None;
	subView.reset();
	subViewType = SubviewType::None;
	arcadeModeView.reset();
}
