/*
 *  CounterFont.h
 *  Bumble Tales
 *
 *  Created by Robert Shoemate on 6/18/09.
 *  Copyright 2009 Conjured Realms LLC. All rights reserved.
 *
 */
module;

#include <glm/glm.hpp>

export module CR.Game.CounterFont;

import CR.Game.IRenderable;

import CR.Engine;

import std;
import std.compat;

export namespace CR::Game {
	class CounterFont : public IRenderable {
	  public:
		CounterFont(uint64_t fontAssetHash, int xLoc, int yLoc);
		virtual ~CounterFont();

		void Update();
		void Render();
		void SetPosition(float xLoc, float yLoc);
		void PauseAnimation([[maybe_unused]] bool pause) {};

		void SetCount(int cnt);
		int GetCount() { return m_count; }
		void Increment() {
			m_count++;
			UpdateDigits();
		}

	  private:
		constexpr static uint32_t c_numDigits = 3;

		glm::vec2 offset;
		int m_count;
		CR::Engine::Graphics::Handles::Sprite numberFont[c_numDigits];

		uint16_t digits[c_numDigits];

		void UpdateDigits();
	};
}    // namespace CR::Game

module :private;

namespace cecore  = CR::Engine::Core;
namespace cegraph = CR::Engine::Graphics;
namespace cg      = CR::Game;

cg::CounterFont::CounterFont(uint64_t fontAssetHash, int xLoc, int yLoc) {
	offset.x = (float)xLoc;
	offset.y = (float)yLoc;

	m_count = 1;
	cegraph::Sprites::Create({fontAssetHash, fontAssetHash, fontAssetHash}, numberFont);
	cegraph::Sprites::SetZOrders(numberFont, {20, 20, 20});

	for(uint32_t i = 0; i < c_numDigits; ++i) { digits[i] = 0; }

	UpdateDigits();
}

cg::CounterFont::~CounterFont() {
	cegraph::Sprites::Delete(numberFont);
}

void cg::CounterFont::Update() {}

void cg::CounterFont::Render() {
	int dSign = -1;

	// should all be same size, so use first
	glm::uvec2 fontSize{};
	cegraph::Sprites::GetSizes(numberFont[0], fontSize);
	cegraph::Sprites::SetFrames(numberFont, digits);

	glm::vec2 positions[c_numDigits];
	for(int i = 0; i < c_numDigits; i++) {
		positions[i] = glm::vec2(offset.x + (dSign * fontSize.x) + (3 * dSign), offset.y);

		dSign++;
	}
	cegraph::Sprites::SetPositions(numberFont, positions);
}

void cg::CounterFont::SetPosition(float xLoc, float yLoc) {
	offset.x = xLoc;
	offset.y = yLoc;
}

void cg::CounterFont::SetCount(int cnt) {
	m_count = cnt;
	UpdateDigits();
}

void cg::CounterFont::UpdateDigits() {
	// change to divide and shift
	int mNum      = m_count;
	int currDigit = 2;
	for(int i = 0; i < c_numDigits; i++) digits[i] = 0;

	// 999 is the maximum displayable number
	if(m_count <= 999) {
		while(mNum != 0) {
			digits[currDigit] = mNum % 10;
			mNum              = mNum / 10;

			currDigit--;
		}
	} else    // set the digits to 0, a * will be used in their place
	{
		for(int i = 0; i < 3; i++) digits[i] = 0;
	}
}
