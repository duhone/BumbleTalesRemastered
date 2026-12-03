/*
 *  StoryModeScoreView.h
 *  Bumble Tales
 *
 *  Created by Robert Shoemate on 6/26/09.
 *  Copyright 2009 Conjured Realms LLC. All rights reserved.
 *
 */
module;

#include <glm/glm.hpp>

export module CR.Game.StoryModeScoreView;

import CR.Game.Constants;
import CR.Game.Event;
import CR.Game.InputButton;
import CR.Game.IView;
import CR.Game.NumberFont;
import CR.Game.RepeatedSpriteHelper;
import CR.Game.StoryModeStructures;
import CR.Game.TimeDisplay;
import CR.Game.YouGotSlider;

import CR.Engine;

import std;
import std.compat;

export namespace CR::Game {
	class StoryModeScoreView : public IView {
	  public:
		explicit StoryModeScoreView(StoryModeScoreData* scoreData);
		~StoryModeScoreView();

		StoryModeScoreView(const StoryModeScoreView&)            = delete;
		StoryModeScoreView& operator=(const StoryModeScoreView&) = delete;

		void Update() override;
		void Render() override;

		CR::Utility::Event OnResumeGameClicked;

	  private:
		void OnOkButtonPressed();
		void RenderMedal(MedalType mType, int xLoc, int yLoc);

		StoryModeScoreData* m_scoreData;
		CR::Engine::Graphics::Handles::Sprite scoreBaseSprite;
		InputButton okButton;
		NumberFont smallNumberFont;
		NumberFont bigNumberFont;
		TimeDisplay timeDisplay;
		YouGotSlider youGotSlider;
		RepeatedSpriteHelper m_spriteHelperMedals;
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

	struct ResourceRow {
		cg::Constants::ResourceType type;
		int numberX;
		int medalX;
		int y;
	};

	constexpr std::array<ResourceRow, cg::Constants::c_resourceTileTypes> c_resourceRows{{
		{cg::Constants::Brick, 148, 231, 272},
		{cg::Constants::Wood, 148, 231, 332},
		{cg::Constants::Leaf, 148, 231, 392},
		{cg::Constants::QTile, 148, 231, 452},
		{cg::Constants::Gold, 422, 505, 272},
		{cg::Constants::Crystal, 422, 505, 332},
		{cg::Constants::Diamond, 422, 505, 392},
		{cg::Constants::MTile, 422, 505, 452},
	}};

	constexpr int c_medalYOffset = -13;
}    // namespace

cg::StoryModeScoreView::StoryModeScoreView(StoryModeScoreData* scoreData) :
	m_scoreData(scoreData), smallNumberFont("ScoreFont_Score1"_hash64, c_contentZ),
	bigNumberFont("ScoreFont_Score2"_hash64, c_contentZ), timeDisplay("ScoreFont_Score2"_hash64, c_contentZ),
	youGotSlider(c_contentZ), m_spriteHelperMedals("ScoreMedalIcons"_hash64, c_contentZ) {
	cegraph::Sprites::Create("ScoreBase1"_hash64, scoreBaseSprite);
	cegraph::Sprites::SetPositions(scoreBaseSprite, glm::vec2(0, 0));
	cegraph::Sprites::SetZOrders(scoreBaseSprite, c_baseZ);

	okButton.SetSpriteAndBounds(192, 800, "ScoreButton_Ok"_hash64, c_contentZ);
	okButton.OnClicked += CR::Utility::Delegate(this, &StoryModeScoreView::OnOkButtonPressed);
	okButton.SetSound("shopopen"_hash64);

	smallNumberFont.SetAlignment(AlignFontRight);
	bigNumberFont.SetAlignment(AlignFontRight);

	timeDisplay.SetSeconds(scoreData->levelTime);

	youGotSlider.SetPosition(-421, 16);
	youGotSlider.SetSlideToPoint(9, 16);
	youGotSlider.SetTagDisplay(scoreData->gotTrophy, scoreData->gotStar);
}

cg::StoryModeScoreView::~StoryModeScoreView() {
	cegraph::Sprites::Delete(scoreBaseSprite);
}

void cg::StoryModeScoreView::Update() {
	okButton.Update();
	youGotSlider.Update();
}

void cg::StoryModeScoreView::Render() {
	okButton.Render();

	smallNumberFont.Begin();
	bigNumberFont.Begin();
	m_spriteHelperMedals.Start();

	for(const auto& row : c_resourceRows) {
		smallNumberFont.SetPosition((float)row.numberX, (float)row.y);
		smallNumberFont.RenderNumber(m_scoreData->GetResourceCount(row.type));
		RenderMedal(m_scoreData->tileMedals[row.type], row.medalX, row.y + c_medalYOffset);
	}

	bigNumberFont.SetPosition(474, 546);
	bigNumberFont.RenderNumber(m_scoreData->largestChain);
	RenderMedal(m_scoreData->chainMedal, 551, 537);

	bigNumberFont.SetPosition(474, 616);
	bigNumberFont.RenderNumber(m_scoreData->powersUsed);
	RenderMedal(m_scoreData->powersUsedMedal, 551, 607);

	timeDisplay.SetPosition(414, 696);
	timeDisplay.Render();
	RenderMedal(m_scoreData->levelTimeMedal, 551, 687);

	youGotSlider.Render();

	smallNumberFont.End();
	bigNumberFont.End();
	m_spriteHelperMedals.End();
}

void cg::StoryModeScoreView::RenderMedal(MedalType mType, int xLoc, int yLoc) {
	m_spriteHelperMedals.NewSprite();
	m_spriteHelperMedals.SetPosition(xLoc, yLoc);
	m_spriteHelperMedals.SetFrame((int)mType);
}

void cg::StoryModeScoreView::OnOkButtonPressed() {
	m_scoreData->Reset();

	if(OnResumeGameClicked.Size() > 0) OnResumeGameClicked();
}
