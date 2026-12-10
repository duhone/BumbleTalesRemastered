/*
 *  SpecialSelector.h
 *  Bumble Tales
 *
 *  Created by Robert Shoemate on 7/3/09.
 *  Copyright 2009 Conjured Realms LLC. All rights reserved.
 *
 */
module;

#include <engine/Engine.h>

#include <glm/glm.hpp>

export module CR.Game.SpecialSelector;

import CR.Engine;

import CR.Game.Constants;
import CR.Game.IRenderable;
import CR.Game.Event;

import std;
import std.compat;

export namespace CR::Game {
	// Only drives the special animation timing, its sprite is never drawn. ResourceTile shows synced copies of it.
	class SpecialSelector : public IRenderable {
	  public:
		SpecialSelector();
		virtual ~SpecialSelector();

		// IRenderable
		void Update();
		void Render();
		void SetPosition(float xLoc, float yLoc);
		void PauseAnimation(bool pause);

		void SetTilePosition(int x, int y, float tileSpacing, glm::vec2 parentOffset);

		void ShowSelector2();
		void ShowSelector3();

		bool HideTiles() const;
		bool IsSelector3() const { return m_isSelector3; }

		CR::Utility::Event OnDoneAnimating;
		CR::Utility::Event OnExplodeTiles;

		int GetCurrFrame() const;
		CR::Engine::Graphics::Handles::Sprite GetSprite() const { return selectorSprite; }

	  private:
		enum class Type { Selector2, Selector3 };
		void SetupSprite(Type a_type);

		glm::vec2 offset{};
		CR::Engine::Graphics::Handles::Sprite selectorSprite;
		bool m_isSelector3{false};

		bool tilesExploded{false};
	};
}    // namespace CR::Game

module :private;

namespace cecore  = CR::Engine::Core;
namespace cegraph = CR::Engine::Graphics;
namespace cg      = CR::Game;

using namespace cecore::Literals;

cg::SpecialSelector::SpecialSelector() {
	SetupSprite(Type::Selector2);
}

cg::SpecialSelector::~SpecialSelector() {
	if(selectorSprite.isValid()) { cegraph::Sprites::Delete(selectorSprite); }
}

void cg::SpecialSelector::Update() {
	if(m_isSelector3) {
		bool animatingDone;
		cegraph::Sprites::AreAnimationsDone(selectorSprite, animatingDone);
		if(animatingDone) {
			OnDoneAnimating();
			ShowSelector2();
			tilesExploded = false;
		} else {
			if(GetCurrFrame() > 12) {
				if(!tilesExploded) {
					OnExplodeTiles();
					tilesExploded = true;
				}
			}
		}
	}
}

void cg::SpecialSelector::Render() {}

void cg::SpecialSelector::SetPosition(float xLoc, float yLoc) {
	offset.x = xLoc;
	offset.y = yLoc;

	cegraph::Sprites::SetPositions(selectorSprite, offset);
}

void cg::SpecialSelector::PauseAnimation(bool pause) {
	cegraph::Sprites::SetAnimationPauses(selectorSprite, pause);
}

void cg::SpecialSelector::SetTilePosition(int x, int y, float tileSpacing, glm::vec2 parentOffset) {
	// Return w/no changes if player touched out of puzzle's bounds
	if(x > (Constants::c_puzzleXTiles - 1) || x < 0 || y > (Constants::c_puzzleYTiles - 1) || y < 0) return;

	SetPosition(x * Constants::c_resourceTileWidth + Constants::c_resourceTileWidth / 2 + (x * tileSpacing) +
	                parentOffset.x,
	            y * Constants::c_resourceTileHeight + Constants::c_resourceTileHeight / 2 +
	                (y * tileSpacing) + parentOffset.y);
}

void cg::SpecialSelector::ShowSelector2() {
	SetupSprite(Type::Selector2);
}

void cg::SpecialSelector::ShowSelector3() {
	SetupSprite(Type::Selector3);
}

bool cg::SpecialSelector::HideTiles() const {
	if(GetCurrFrame() > 12)
		return true;
	else
		return false;
}

int cg::SpecialSelector::GetCurrFrame() const {
	uint16_t result;
	cegraph::Sprites::GetCurrentFrames(selectorSprite, result);
	return result;
}

void cg::SpecialSelector::SetupSprite(Type a_type) {
	if(selectorSprite.isValid()) { cegraph::Sprites::Delete(selectorSprite); }
	switch(a_type) {
		case Type::Selector2:
			cegraph::Sprites::Create("PiecesSelector2"_hash64, selectorSprite);
			cegraph::Sprites::SetPositions(selectorSprite, offset);
			cegraph::Sprites::SetZOrders(selectorSprite, 20);
			m_isSelector3 = false;
			break;
		case Type::Selector3:
			cegraph::Sprites::Create("PiecesSelector3"_hash64, selectorSprite);
			cegraph::Sprites::SetPositions(selectorSprite, offset);
			cegraph::Sprites::SetZOrders(selectorSprite, 20);
			cegraph::Sprites::StartAnimations(selectorSprite);
			m_isSelector3 = true;
			break;
	}
	// Hidden sprites don't animate, so keep it visible but fully transparent. Blending is premultiplied, so rgb
	// must be zeroed too or the sprite is drawn additively.
	cegraph::Sprites::SetColors(selectorSprite, glm::u8vec4{0, 0, 0, 0});
}