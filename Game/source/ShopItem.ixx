/*
 *  ShopItem.h
 *  Bumble Tales
 *
 *  Created by Robert Shoemate on 7/7/09.
 *  Copyright 2009 Conjured Realms LLC. All rights reserved.
 *
 */
module;

#include <engine/Engine.h>

#include <glm/glm.hpp>

export module CR.Game.ShopItem;

import CR.Engine;

import CR.Game.Constants;
import CR.Game.IRenderable;
import CR.Game.IInputObject;
import CR.Game.InputButton;
import CR.Game.Event;
import CR.Game.StarMeter;

import std;
import std.compat;

export namespace CR::Game {
	class ShopItem : public IRenderable {
	  public:
		ShopItem();
		virtual ~ShopItem();

		// IRenderable
		virtual void Update();
		virtual void Render();
		virtual void SetPosition(float xLoc, float yLoc);
		void PauseAnimation(bool pause);

		virtual Constants::ShopItemType GetItemType() const = 0;

		int GetLevel() const;
		void CancelLevelUp() { m_level--; }
		int GetHeight() const;

		uint64_t GetInformationAsset() const;
		glm::ivec2 GetInformationDesignSize() const { return m_infoDesignSize; }

		void SetStarCount(int _value);
		void PlusClicked();

		// Limits input to this screen rect, items scrolled outside of it can't be touched.
		void SetInputClip(const Rect& clip) { m_inputClip = clip; }

		virtual void SetScissor(CR::Engine::Graphics::Handles::Scissor a_scissor);

		CR::Utility::Event1<ShopItem*> OnClicked;
		CR::Utility::Event1<ShopItem*> OnPlusClicked;

	  protected:
		void SetItemSprite(uint64_t a_spriteHash);

		glm::vec2 offset;
		CR::Engine::Graphics::Handles::Sprite itemSprite;
		int m_level;
		int m_height;
		uint64_t m_infoAsset;
		glm::ivec2 m_infoDesignSize;

		Rect bounds;
		CR::Engine::Input::Handles::Region m_region;
		bool m_wasDown{false};

		bool isLevelable;
		StarMeter* starMeter;
		InputButton* plusButton;
		CR::Engine::Graphics::Handles::Sprite plusDimmerSprite;
		bool m_plusDimmed{false};
		bool m_plusLocked{false};

		bool disableInput;
		std::optional<Rect> m_inputClip;
		CR::Engine::Graphics::Handles::Scissor m_scissor;
	};
}    // namespace CR::Game

module :private;

namespace cecore  = CR::Engine::Core;
namespace ceinput = CR::Engine::Input;
namespace cegraph = CR::Engine::Graphics;
namespace cg      = CR::Game;

using namespace CR::Engine::Core::Literals;

namespace {
	cg::Rect Intersect(const cg::Rect& a, const cg::Rect& b) {
		int left   = std::max(a.left, b.left);
		int top    = std::max(a.top, b.top);
		int right  = std::min(a.left + a.right, b.left + b.right);
		int bottom = std::min(a.top + a.bottom, b.top + b.bottom);
		return cg::Rect{top, std::max(0, bottom - top), left, std::max(0, right - left)};
	}

	bool Contains(const cg::Rect& outer, const cg::Rect& inner) {
		return inner.left >= outer.left && inner.top >= outer.top &&
		       inner.left + inner.right <= outer.left + outer.right &&
		       inner.top + inner.bottom <= outer.top + outer.bottom;
	}
}    // namespace

cg::ShopItem::ShopItem() {
	disableInput = false;
	offset       = {0.0f, 0.0f};
	bounds       = {};

	// Regions created first get the cursor first, the plus button sits on top of the item region.
	plusButton = new InputButton();
	// Legacy had the item and plus button tied at z 400, keep the plus button above the item art.
	plusButton->SetSpriteAndBounds(0, 0, "ShopButton_Plus"_hash64, 62);
	plusButton->OnClicked += CR::Utility::Delegate(this, &ShopItem::PlusClicked);

	m_region = ceinput::Regions::create(cecore::Rect2D<int32_t>{{0, 0}, {0, 0}});

	m_level     = -1;
	m_height    = 150;
	m_infoAsset = 0;
	starMeter   = new StarMeter();

	cegraph::Sprites::Create("ShopPlusDimmer"_hash64, plusDimmerSprite);
	cegraph::Sprites::SetZOrders(plusDimmerSprite, 70);
	cegraph::Sprites::SetVisibilities(plusDimmerSprite, false);
}

cg::ShopItem::~ShopItem() {
	delete starMeter;
	delete plusButton;
	if(itemSprite.isValid()) { cegraph::Sprites::Delete(itemSprite); }
	cegraph::Sprites::Delete(plusDimmerSprite);
	ceinput::Regions::release(m_region);
}

void cg::ShopItem::SetItemSprite(uint64_t a_spriteHash) {
	if(itemSprite.isValid()) { cegraph::Sprites::Delete(itemSprite); }
	cegraph::Sprites::Create(a_spriteHash, itemSprite);
	cegraph::Sprites::SetZOrders(itemSprite, 60);
	cegraph::Sprites::SetVisibilities(itemSprite, true);
	cegraph::Sprites::SetScissors(itemSprite, m_scissor);
	ShopItem::SetPosition(offset.x, offset.y);
}

void cg::ShopItem::Update() {
	starMeter->SetFilledStars(m_level);
	starMeter->Update();

	m_plusDimmed = m_plusLocked || starMeter->GetStarIndicator() <= 0 || starMeter->GetFilledStars() >= 5;
	plusButton->SetVisible(m_level >= 0);
	bool plusClipped = m_inputClip.has_value() && !Contains(*m_inputClip, plusButton->GetBounds());
	plusButton->Disabled(disableInput || m_level < 0 || m_plusDimmed || plusClipped);
	plusButton->Update();

	Rect inputBounds = m_inputClip.has_value() ? Intersect(bounds, *m_inputClip) : bounds;
	if(disableInput || inputBounds.right <= 0 || inputBounds.bottom <= 0) {
		ceinput::Regions::update(m_region, cecore::Rect2D<int32_t>{{0, 0}, {0, 0}});
		m_wasDown = false;
		return;
	}
	ceinput::Regions::update(m_region, cecore::Rect2D<int32_t>{{inputBounds.left, inputBounds.top},
	                                                           {inputBounds.right, inputBounds.bottom}});

	uint32_t state{};
	ceinput::Regions::getStates(m_region, state);
	bool isDown = (state & ceinput::Regions::RegionStates::Down) != 0;
	if(isDown && !m_wasDown) { OnClicked(this); }
	m_wasDown = isDown;
}

void cg::ShopItem::Render() {
	starMeter->SetVisible(m_level >= 0);
	starMeter->Render();

	plusButton->Render();

	cegraph::Sprites::SetVisibilities(plusDimmerSprite, m_level >= 0 && m_plusDimmed);
}

void cg::ShopItem::SetPosition(float xLoc, float yLoc) {
	offset.x = xLoc;
	offset.y = yLoc;

	starMeter->SetPosition(offset.x - 125, offset.y - 8);
	plusButton->SetPosition((int)(offset.x + 164), (int)(offset.y - 10));
	cegraph::Sprites::SetPositions(plusDimmerSprite, glm::vec2{offset.x + 164, offset.y - 10});

	glm::uvec2 itemSize{0, 0};
	if(itemSprite.isValid()) { cegraph::Sprites::GetSizes(itemSprite, itemSize); }
	glm::vec2 itemTopLeft = offset - glm::vec2(itemSize) / 2.0f;
	if(itemSprite.isValid()) { cegraph::Sprites::SetPositions(itemSprite, itemTopLeft); }

	bounds.top    = (int)itemTopLeft.y;
	bounds.bottom = (int)itemSize.y;
	bounds.left   = (int)itemTopLeft.x;
	bounds.right  = (int)itemSize.x;
}

void cg::ShopItem::PauseAnimation([[maybe_unused]] bool pause) {}

int cg::ShopItem::GetLevel() const {
	return m_level;
}

int cg::ShopItem::GetHeight() const {
	return m_height;
}

uint64_t cg::ShopItem::GetInformationAsset() const {
	return m_infoAsset;
}

void cg::ShopItem::SetStarCount(int _value) {
	starMeter->SetStarIndicator(_value);
}

void cg::ShopItem::PlusClicked() {
	if(starMeter->GetStarIndicator() > 0 && m_level >= 0 && m_level < 5) {
		m_level++;
		OnPlusClicked(this);
	}
}

void cg::ShopItem::SetScissor(CR::Engine::Graphics::Handles::Scissor a_scissor) {
	m_scissor = a_scissor;
	if(itemSprite.isValid()) { cegraph::Sprites::SetScissors(itemSprite, m_scissor); }
	cegraph::Sprites::SetScissors(plusDimmerSprite, m_scissor);
	plusButton->SetScissor(m_scissor);
	starMeter->SetScissor(m_scissor);
}
