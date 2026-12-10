/*
 *  ScrollNub.h
 *  Bumble Tales
 *
 *  Created by Robert Shoemate on 7/8/09.
 *  Copyright 2009 Conjured Realms LLC. All rights reserved.
 *
 */
module;

#include <engine/Engine.h>

#include <glm/glm.hpp>

export module CR.Game.ScrollNub;

import CR.Engine;

import CR.Game.IInputObject;
import CR.Game.IRenderable;
import CR.Game.ITouchable;

import std;
import std.compat;

export namespace CR::Game {
	class ScrollNub : public ITouchable, public IRenderable {
	  public:
		ScrollNub(int xLoc, int yLoc, int yRange);
		~ScrollNub() override;
		ScrollNub(const ScrollNub&)            = delete;
		ScrollNub& operator=(const ScrollNub&) = delete;

		// IRenderable
		void Update() override;
		void Render() override;
		void SetPosition(float xLoc, float yLoc) override;
		void PauseAnimation(bool pause) override;

		// returns 0 - 1 based on the nub position, min through max
		float GetVerticalPercent() const;
		void SetVerticalPercent(float _value);

		bool IsDown() const { return m_dragging; }

	  private:
		glm::vec2 offset{};
		CR::Engine::Graphics::Handles::Sprite nubSprite;
		glm::vec2 m_nubSize{};

		CR::Engine::Input::Handles::Region m_region;
		bool m_dragging{false};
		Rect bounds{};
		glm::vec2 minPos{};
		glm::vec2 maxPos{};
	};
}    // namespace CR::Game

module :private;

namespace cecore  = CR::Engine::Core;
namespace ceinput = CR::Engine::Input;
namespace cegraph = CR::Engine::Graphics;
namespace cg      = CR::Game;

using namespace cecore::Literals;

namespace {
	constexpr glm::ivec2 c_screenSize{640, 960};
	constexpr int32_t c_touchPadding = 20;
}    // namespace

cg::ScrollNub::ScrollNub(int xLoc, int yLoc, int yRange) {
	cegraph::Sprites::Create("ShopScrollCursor"_hash64, nubSprite);
	cegraph::Sprites::SetZOrders(nubSprite, 63);
	cegraph::Sprites::SetVisibilities(nubSprite, true);

	glm::uvec2 nubSize{};
	cegraph::Sprites::GetSizes(nubSprite, nubSize);
	m_nubSize = glm::vec2(nubSize);

	m_region = ceinput::Regions::create(cecore::Rect2D<int32_t>{{0, 0}, {0, 0}});

	minPos = glm::vec2((float)xLoc, (float)yLoc);
	maxPos = glm::vec2((float)xLoc, (float)(yLoc + yRange));

	SetPosition((float)xLoc, (float)yLoc);
	Render();
}

cg::ScrollNub::~ScrollNub() {
	cegraph::Sprites::Delete(nubSprite);
	ceinput::Regions::release(m_region);
}

void cg::ScrollNub::Update() {
	uint32_t state{};
	ceinput::Regions::getStates(m_region, state);

	if(m_dragging) {
		if((state & ceinput::Regions::RegionStates::Down) == 0) {
			m_dragging = false;
		} else {
			glm::ivec2 cursorOffset{};
			ceinput::Regions::getCursorOffsets(m_region, cursorOffset);
			SetPosition(offset.x, (float)cursorOffset.y);
		}
	} else if((state & ceinput::Regions::RegionStates::Pressed) != 0) {
		m_dragging = true;
	}

	// A captured touch keeps dragging the nub wherever it moves, so the region covers the whole screen
	// while dragging. Its origin is (0, 0), which makes the cursor offset the screen position.
	if(m_dragging) {
		ceinput::Regions::update(m_region, cecore::Rect2D<int32_t>{{0, 0}, c_screenSize});
	} else {
		ceinput::Regions::update(
		    m_region, cecore::Rect2D<int32_t>{{bounds.left, bounds.top}, {bounds.right, bounds.bottom}});
	}
}

void cg::ScrollNub::Render() {
	cegraph::Sprites::SetPositions(nubSprite, offset - m_nubSize / 2.0f);
}

void cg::ScrollNub::SetPosition(float xLoc, float yLoc) {
	yLoc = std::clamp(yLoc, minPos.y, maxPos.y);

	offset = glm::vec2(xLoc, yLoc);

	bounds.top    = (int)(yLoc - m_nubSize.y / 2) - c_touchPadding;
	bounds.bottom = (int)m_nubSize.y + 2 * c_touchPadding;
	bounds.left   = (int)(xLoc - m_nubSize.x / 2) - c_touchPadding;
	bounds.right  = (int)m_nubSize.x + 2 * c_touchPadding;
}

void cg::ScrollNub::PauseAnimation([[maybe_unused]] bool pause) {}

float cg::ScrollNub::GetVerticalPercent() const {
	float y1 = offset.y - minPos.y;
	float y2 = maxPos.y - minPos.y;
	return y1 / y2;
}

void cg::ScrollNub::SetVerticalPercent(float _value) {
	float y1      = maxPos.y - minPos.y;
	float yOffset = (y1 * _value) + minPos.y;
	SetPosition(offset.x, yOffset);
}
