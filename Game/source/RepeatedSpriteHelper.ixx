/*
 *  RepeatedSpriteHelper.h
 *  Bumble Tales
 *
 *  Created by Eric Duhon on 8/22/09.
 *  Copyright 2009 __MyCompanyName__. All rights reserved.
 *
 */
module;

#include <engine/Engine.h>

#include <glm/glm.hpp>

export module CR.Game.RepeatedSpriteHelper;

import CR.Engine;

import std;
import std.compat;

export namespace CR::Game {
	class RepeatedSpriteHelper {
	  public:
		RepeatedSpriteHelper(uint64_t _image, int _zInitial);
		~RepeatedSpriteHelper();
		void Start();
		void End(bool syncAnimations = false);
		void NewSprite();
		void SetPosition(int _x, int _y);
		void SetFrame(int _frame);
		void SetVisible(bool a_visible);
		void SetScissor(CR::Engine::Graphics::Handles::Scissor a_scissor);
		// void SetFrameRate(int _frameRate);
		// void SetImage(int _image);

	  private:
		bool m_visible{true};
		std::vector<CR::Engine::Graphics::Handles::Sprite> m_sprites;
		int m_currentSprite{-1};
		bool m_singleSetMode{};
		int m_zInitial{};
		uint64_t m_imageHash{};
		CR::Engine::Graphics::Handles::Scissor m_scissor;
	};
}    // namespace CR::Game

module :private;

namespace cecore  = CR::Engine::Core;
namespace cegraph = CR::Engine::Graphics;
namespace cg      = CR::Game;

cg::RepeatedSpriteHelper::RepeatedSpriteHelper(uint64_t _imageHash, int _zInitial) :
    m_imageHash(_imageHash), m_zInitial(_zInitial) {}

cg::RepeatedSpriteHelper::~RepeatedSpriteHelper() {
	for(const auto sprite : m_sprites) { cegraph::Sprites::Delete(sprite); }
}

void cg::RepeatedSpriteHelper::NewSprite() {
	++m_currentSprite;
	if(m_currentSprite >= m_sprites.size()) {
		// there was something called single set mode in old hoopty engine. no clue what it was for.
		cegraph::Sprites::Create(m_imageHash, m_sprites.emplace_back());
		cegraph::Sprites::SetZOrders(m_sprites.back(), (uint8_t)m_zInitial);
		cegraph::Sprites::SetVisibilities(m_sprites.back(), m_visible);
		cegraph::Sprites::SetScissors(m_sprites.back(), m_scissor);
	}
}

void cg::RepeatedSpriteHelper::SetPosition(int _x, int _y) {
	if(m_currentSprite != -1) { cegraph::Sprites::SetPositions(m_sprites[m_currentSprite], glm::vec2{_x, _y}); }
}

void cg::RepeatedSpriteHelper::SetFrame(int _frame) {
	if(m_currentSprite != -1) { cegraph::Sprites::SetFrames(m_sprites[m_currentSprite], (uint16_t)_frame); }
}

/* TODO: ill figure out what to do with this once I see it used. we used fixed frame rates these days for
smoothness. void cg::RepeatedSpriteHelper::SetFrameRate(int _frameRate) { if(m_currentSprite != -1)
m_sprites[m_currentSprite]->SetFrameRate(_frameRate);
}
*/

void cg::RepeatedSpriteHelper::Start() {
	m_currentSprite = -1;
}

void cg::RepeatedSpriteHelper::End(bool syncAnimations) {
	const size_t usedCount = static_cast<size_t>(m_currentSprite + 1);
	if(m_sprites.size() > usedCount) {
		for(size_t i = usedCount; i < m_sprites.size(); ++i) { cegraph::Sprites::Delete(m_sprites[i]); }
		m_sprites.resize(usedCount);
	}
	if(syncAnimations && m_sprites.size() > 1) {
		cegraph::Sprites::SyncAnimations(m_sprites[0], {m_sprites.begin() + 1, m_sprites.end()});
	}
}

void cg::RepeatedSpriteHelper::SetVisible(bool a_visible) {
	m_visible = a_visible;
	for(const auto sprite : m_sprites) { cegraph::Sprites::SetVisibilities(sprite, m_visible); }
}

void cg::RepeatedSpriteHelper::SetScissor(cegraph::Handles::Scissor a_scissor) {
	m_scissor = a_scissor;
	for(const auto sprite : m_sprites) { cegraph::Sprites::SetScissors(sprite, m_scissor); }
}

/* TODO: is this needed? if so need to recreate all the sprites
void cg::RepeatedSpriteHelper::SetImage(int _image) {
    m_image = _image;
}
*/
