/*
 *  ShopMenuView.h
 *  Bumble Tales
 *
 *  Created by Robert Shoemate on 7/4/09.
 *  Copyright 2009 Conjured Realms LLC. All rights reserved.
 *
 */
module;

#include <engine/Engine.h>

#include <glm/glm.hpp>

export module CR.Game.ShopMenuView;

import CR.Engine;

import CR.Game.Event;
import CR.Game.InputButton;
import CR.Game.IView;
import CR.Game.NumberFont;
import CR.Game.ShopListing;
import CR.Game.StoryModeSaveInfo;

import std;
import std.compat;

export namespace CR::Game {
	class ShopMenuView : public IView {
	  public:
		ShopMenuView();
		~ShopMenuView() override;
		ShopMenuView(const ShopMenuView&)            = delete;
		ShopMenuView& operator=(const ShopMenuView&) = delete;

		// IView
		void Update() override;
		void Render() override;

		void LoadFromSaveInfo(StoryModeSaveInfo* saveInfo);
		void WriteToSaveInfo(StoryModeSaveInfo* saveInfo);

		void OnCloseButtonPressed();
		void OnShopItemPlusClicked();
		void OnShopListingSplashFinished();

		bool GetHasEverything() const;

		CR::Utility::Event OnClose;

	  private:
		CR::Engine::Graphics::Handles::Sprite baseSprite;
		// Created before the close button so the listing's drag capture regions get input priority.
		ShopListing shopListing;
		InputButton closeButton;
		NumberFont numberFont;
		int m_numStars{0};
		bool hasWonGame{false};
		bool m_showingWinGameSplash{false};

		CR::Engine::Graphics::Handles::Sprite maxTag;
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

	constexpr glm::vec2 c_starCountCenter{586.0f, 54.0f};
	constexpr glm::vec2 c_maxTagCenter{574.0f, 58.0f};
}    // namespace

cg::ShopMenuView::ShopMenuView() : shopListing(306, 140), numberFont("ShopFont_ShopStar"_hash64, c_contentZ) {
	cegraph::Sprites::Create("ShopMenuBase"_hash64, baseSprite);
	cegraph::Sprites::SetPositions(baseSprite, glm::vec2(0, 0));
	cegraph::Sprites::SetZOrders(baseSprite, c_baseZ);

	closeButton.SetSpriteAndBounds(220, 856, "CharacterBonusMenuButton_Close"_hash64, c_contentZ);
	closeButton.OnClicked += CR::Utility::Delegate(this, &ShopMenuView::OnCloseButtonPressed);

	shopListing.ShopItemPlusClicked += CR::Utility::Delegate(this, &ShopMenuView::OnShopItemPlusClicked);
	shopListing.SplashFinished += CR::Utility::Delegate(this, &ShopMenuView::OnShopListingSplashFinished);

	glm::uvec2 digitSize{};
	cegraph::Sprites::GetSizes("ShopFont_ShopStar"_hash64, digitSize);
	glm::vec2 fontPosition = c_starCountCenter - glm::vec2(digitSize) / 2.0f;
	numberFont.SetPosition(fontPosition.x, fontPosition.y);

	cegraph::Sprites::Create("StoryModeMaxTag"_hash64, maxTag);
	cegraph::Sprites::SetZOrders(maxTag, c_contentZ);
	glm::uvec2 maxTagSize{};
	cegraph::Sprites::GetSizes(maxTag, maxTagSize);
	cegraph::Sprites::SetPositions(maxTag, c_maxTagCenter - glm::vec2(maxTagSize) / 2.0f);
	cegraph::Sprites::SetVisibilities(maxTag, false);

	ceaudio::SoundFX::Play(ceaudio::SoundFX::GetHandle("shopopen"_hash64));
}

cg::ShopMenuView::~ShopMenuView() {
	cegraph::Sprites::Delete(baseSprite);
	cegraph::Sprites::Delete(maxTag);
}

void cg::ShopMenuView::Update() {
	closeButton.Update();
	shopListing.Update();
}

void cg::ShopMenuView::Render() {
	closeButton.Render();
	shopListing.Render();

	numberFont.RenderNumber(m_numStars);
	numberFont.SetVisible(!hasWonGame);
	cegraph::Sprites::SetVisibilities(maxTag, hasWonGame);
}

void cg::ShopMenuView::OnShopItemPlusClicked() {
	int newStarCount = m_numStars - 1;

	if(newStarCount >= 0) {
		m_numStars = newStarCount;
		shopListing.SetStarCount(newStarCount);
	}
}

void cg::ShopMenuView::LoadFromSaveInfo(StoryModeSaveInfo* saveInfo) {
	shopListing.LoadFromLevelInfo(*saveInfo->GetCharacterLevels(), *saveInfo->GetBuildingLevels());

	m_numStars = saveInfo->GetStars();
	shopListing.SetStarCount(m_numStars);
	hasWonGame = saveInfo->GetHasWonGame();
}

void cg::ShopMenuView::WriteToSaveInfo(StoryModeSaveInfo* saveInfo) {
	shopListing.WriteToLevelInfo(*saveInfo->GetCharacterLevels(), *saveInfo->GetBuildingLevels());

	saveInfo->SetStars(m_numStars);
}

void cg::ShopMenuView::OnCloseButtonPressed() {
	if(m_showingWinGameSplash) { return; }

	if(!hasWonGame && GetHasEverything()) {
		// Display splash screen stating user has won game before closing this view and jumping to the scrapbook
		m_showingWinGameSplash = true;
		shopListing.DisplayWinGameSplash();
	} else {
		OnClose();
	}
}

bool cg::ShopMenuView::GetHasEverything() const {
	return shopListing.GetHasEverything();
}

void cg::ShopMenuView::OnShopListingSplashFinished() {
	if(m_showingWinGameSplash) { OnClose(); }
}
