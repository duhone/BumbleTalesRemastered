/*
 *  PauseMenuView.h
 *  Bumble Tales
 *
 *  Created by Robert Shoemate on 6/25/09.
 *  Copyright 2009 Conjured Realms LLC. All rights reserved.
 *
 */
module;

#include <glm/glm.hpp>

export module CR.Game.PauseMenuView;

import CR.Game.IView;
import CR.Game.Event;
import CR.Game.InputButton;

import CR.Engine;

import std;
import std.compat;

export namespace CR::Game {
	class PauseMenuView : public IView {
	  public:
		PauseMenuView();
		~PauseMenuView();

		PauseMenuView(const PauseMenuView&)            = delete;
		PauseMenuView& operator=(const PauseMenuView&) = delete;

		void Update() override;
		void Render() override;

		CR::Utility::Event OnResumeGameClicked;
		CR::Utility::Event OnMainMenuClicked;
		CR::Utility::Event OnHowToPlayClicked;
		CR::Utility::Event OnOptionsClicked;
		CR::Utility::Event OnScrapbookClicked;

	  private:
		void OnResumeGameButtonPressed();
		void OnMainMenuButtonPressed();
		void OnHowToPlayButtonPressed();
		void OnOptionsButtonPressed();
		void OnScrapBookButtonPressed();

		CR::Engine::Graphics::Handles::Sprite pauseBackground;
		InputButton scrapBookButton;
		InputButton optionsButton;
		InputButton howToPlayButton;
		InputButton mainMenuButton;
		InputButton resumeGameButton;
	};
}    // namespace CR::Game

module :private;

namespace cecore  = CR::Engine::Core;
namespace cegraph = CR::Engine::Graphics;
namespace cg      = CR::Game;

using namespace cecore::Literals;

namespace {
	constexpr uint8_t c_backgroundZ = 50;
	constexpr uint8_t c_buttonZ     = 60;
}    // namespace

cg::PauseMenuView::PauseMenuView() {
	cegraph::Sprites::Create("PauseOptionsPauseMenu"_hash64, pauseBackground);
	cegraph::Sprites::SetPositions(pauseBackground, glm::vec2(0, 0));
	cegraph::Sprites::SetZOrders(pauseBackground, c_backgroundZ);

	resumeGameButton.SetSpriteAndBounds(104, 706, "PauseOptionsButton_ResumeGamePause"_hash64, c_buttonZ);
	resumeGameButton.OnClicked += CR::Utility::Delegate(this, &PauseMenuView::OnResumeGameButtonPressed);
	resumeGameButton.SetSound("shopopen"_hash64);

	mainMenuButton.SetSpriteAndBounds(104, 586, "PauseOptionsButton_MainMenu"_hash64, c_buttonZ);
	mainMenuButton.OnClicked += CR::Utility::Delegate(this, &PauseMenuView::OnMainMenuButtonPressed);
	mainMenuButton.SetSound("shopopen"_hash64);

	howToPlayButton.SetSpriteAndBounds(104, 466, "PauseOptionsButton_HowToPlay"_hash64, c_buttonZ);
	howToPlayButton.OnClicked += CR::Utility::Delegate(this, &PauseMenuView::OnHowToPlayButtonPressed);
	howToPlayButton.SetSound("shopopen"_hash64);

	optionsButton.SetSpriteAndBounds(104, 346, "PauseOptionsButton_OptionsPause"_hash64, c_buttonZ);
	optionsButton.OnClicked += CR::Utility::Delegate(this, &PauseMenuView::OnOptionsButtonPressed);
	optionsButton.SetSound("shopopen"_hash64);

	scrapBookButton.SetSpriteAndBounds(104, 226, "PauseOptionsButton_ScrapbookPause"_hash64, c_buttonZ);
	scrapBookButton.OnClicked += CR::Utility::Delegate(this, &PauseMenuView::OnScrapBookButtonPressed);
	scrapBookButton.SetSound("shopopen"_hash64);
}

cg::PauseMenuView::~PauseMenuView() {
	cegraph::Sprites::Delete(pauseBackground);
}

void cg::PauseMenuView::Update() {
	resumeGameButton.Update();
	mainMenuButton.Update();
	howToPlayButton.Update();
	optionsButton.Update();
	scrapBookButton.Update();
}

void cg::PauseMenuView::Render() {
	resumeGameButton.Render();
	mainMenuButton.Render();
	howToPlayButton.Render();
	optionsButton.Render();
	scrapBookButton.Render();
}

void cg::PauseMenuView::OnResumeGameButtonPressed() {
	if(OnResumeGameClicked.Size() > 0) OnResumeGameClicked();
}

void cg::PauseMenuView::OnMainMenuButtonPressed() {
	if(OnMainMenuClicked.Size() > 0) OnMainMenuClicked();
}

void cg::PauseMenuView::OnHowToPlayButtonPressed() {
	if(OnHowToPlayClicked.Size() > 0) OnHowToPlayClicked();
}

void cg::PauseMenuView::OnOptionsButtonPressed() {
	if(OnOptionsClicked.Size() > 0) OnOptionsClicked();
}

void cg::PauseMenuView::OnScrapBookButtonPressed() {
	if(OnScrapbookClicked.Size() > 0) OnScrapbookClicked();
}
