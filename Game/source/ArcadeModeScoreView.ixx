/*
 *  ArcadeModeScoreView.h
 *  Bumble Tales
 *
 *  Created by Robert Shoemate on 8/3/09.
 *  Copyright 2009 Conjured Realms LLC. All rights reserved.
 *
 */
module;

#include <glm/glm.hpp>

export module CR.Game.ArcadeModeScoreView;

import CR.Game.ArcadeModeStructures;
import CR.Game.Event;
import CR.Game.InputButton;
import CR.Game.IView;
import CR.Game.NumberFont;
import CR.Game.TimeDisplay;
import CR.Game.YouGotSlider;

import CR.Engine;

import std;
import std.compat;

export namespace CR::Game {
	class ArcadeModeScoreView : public IView {
	  public:
		explicit ArcadeModeScoreView(ArcadeModeScoreData* scoreData);
		~ArcadeModeScoreView();

		ArcadeModeScoreView(const ArcadeModeScoreView&)            = delete;
		ArcadeModeScoreView& operator=(const ArcadeModeScoreView&) = delete;

		void Update() override;
		void Render() override;

		CR::Utility::Event OnYesClicked;
		CR::Utility::Event OnNoClicked;

	  private:
		void OnYesButtonPressed();
		void OnNoButtonPressed();

		ArcadeModeScoreData* m_scoreData;
		CR::Engine::Graphics::Handles::Sprite scoreBaseSprite;
		CR::Engine::Graphics::Handles::Sprite finalScoreSprite;
		CR::Engine::Graphics::Handles::Sprite highScoreSprite;
		YouGotSlider youGotSlider;
		InputButton yesButton;
		InputButton noButton;
		NumberFont bigNumberFont;
		NumberFont scoreNumberFont;
		TimeDisplay timeDisplay;
		CR::Engine::Audio::Handles::SoundFX m_resultSound;
	};
}    // namespace CR::Game

module :private;

namespace cecore  = CR::Engine::Core;
namespace cegraph = CR::Engine::Graphics;
namespace ceaudio = CR::Engine::Audio;
namespace cg      = CR::Game;

using namespace cecore::Literals;

namespace {
	constexpr uint8_t c_baseZ    = 50;
	constexpr uint8_t c_contentZ = 60;
}    // namespace

cg::ArcadeModeScoreView::ArcadeModeScoreView(ArcadeModeScoreData* scoreData) :
	m_scoreData(scoreData), youGotSlider(c_contentZ), bigNumberFont("ScoreFont_Score2"_hash64, c_contentZ),
	scoreNumberFont("ScoreFont_Score3"_hash64, c_contentZ), timeDisplay("ScoreFont_Score2"_hash64, c_contentZ) {
	cegraph::Sprites::Create("ScoreBase2"_hash64, scoreBaseSprite);
	cegraph::Sprites::SetPositions(scoreBaseSprite, glm::vec2(0, 0));
	cegraph::Sprites::SetZOrders(scoreBaseSprite, c_baseZ);

	cegraph::Sprites::Create("ScoreFinalScoreTag"_hash64, finalScoreSprite);
	cegraph::Sprites::SetPositions(finalScoreSprite, glm::vec2(174, 228));
	cegraph::Sprites::SetZOrders(finalScoreSprite, c_contentZ);

	cegraph::Sprites::Create("ScoreHighScoreTag"_hash64, highScoreSprite);
	cegraph::Sprites::SetPositions(highScoreSprite, glm::vec2(70, 414));
	cegraph::Sprites::SetZOrders(highScoreSprite, c_contentZ);

	yesButton.SetSpriteAndBounds(192, 800, "ScoreButton_Yes"_hash64, c_contentZ);
	yesButton.OnClicked += CR::Utility::Delegate(this, &ArcadeModeScoreView::OnYesButtonPressed);
	yesButton.SetSound("shopopen"_hash64);

	noButton.SetSpriteAndBounds(416, 800, "ScoreButton_No"_hash64, c_contentZ);
	noButton.OnClicked += CR::Utility::Delegate(this, &ArcadeModeScoreView::OnNoButtonPressed);
	noButton.SetSound("shopopen"_hash64);

	bigNumberFont.SetAlignment(AlignFontRight);
	scoreNumberFont.SetAlignment(AlignFontCenter);

	timeDisplay.SetSeconds(scoreData->levelTime);

	youGotSlider.SetPosition(-421, 16);
	youGotSlider.SetSlideToPoint(9, 16);
	youGotSlider.SetTagDisplay(scoreData->gotTrophy, false);

	m_resultSound = ceaudio::SoundFX::GetHandle(scoreData->newHighScore ? "arcadehigh1a"_hash64 :
																		  "arcadeover1a"_hash64);
	ceaudio::SoundFX::Play(m_resultSound);
}

cg::ArcadeModeScoreView::~ArcadeModeScoreView() {
	cegraph::Sprites::Delete(scoreBaseSprite);
	cegraph::Sprites::Delete(finalScoreSprite);
	cegraph::Sprites::Delete(highScoreSprite);
}

void cg::ArcadeModeScoreView::Update() {
	yesButton.Update();
	noButton.Update();
	youGotSlider.Update();
}

void cg::ArcadeModeScoreView::Render() {
	yesButton.Render();
	noButton.Render();

	cegraph::Sprites::SetVisibilities(highScoreSprite, m_scoreData->newHighScore);

	bigNumberFont.Begin();
	bigNumberFont.SetPosition(464, 514);
	bigNumberFont.RenderNumber(m_scoreData->largestChain);

	bigNumberFont.SetPosition(464, 640);
	bigNumberFont.RenderNumber(m_scoreData->level);

	bigNumberFont.SetPosition(464, 578);
	bigNumberFont.RenderNumber(m_scoreData->powersUsed);
	bigNumberFont.End();

	scoreNumberFont.SetPosition(317, 310);
	scoreNumberFont.RenderNumber(m_scoreData->score);

	timeDisplay.SetPosition(438, 702);
	timeDisplay.Render();

	youGotSlider.Render();
}

void cg::ArcadeModeScoreView::OnYesButtonPressed() {
	if(OnYesClicked.Size() > 0) OnYesClicked();
}

void cg::ArcadeModeScoreView::OnNoButtonPressed() {
	if(OnNoClicked.Size() > 0) OnNoClicked();
}
