/*
 *  CharacterItem.mm
 *  Bumble Tales
 *
 *  Created by Robert Shoemate on 7/7/09.
 *  Copyright 2009 Conjured Realms LLC. All rights reserved.
 *
 */
module;

#include <engine/Engine.h>

#include <glm/glm.hpp>

export module CR.Game.CharacterItem;

import CR.Engine;
import CR.Game.CharacterLevels;
import CR.Game.Constants;
import CR.Game.ShopItem;

import std;
import std.compat;

export namespace CR::Game {
	class CharacterItem : public ShopItem {
	  public:
		CharacterItem(CharacterName characterName, int level);
		~CharacterItem() override = default;

		Constants::ShopItemType GetItemType() const override { return Constants::ShopItemType::Character; }

		CharacterName GetCharacterName() const;

	  private:
		CharacterName m_characterName;
	};
}    // namespace CR::Game

module :private;

namespace cecore = CR::Engine::Core;
namespace cg     = CR::Game;

using namespace cecore::Literals;

namespace {
	constexpr std::array<uint64_t, cg::NoCharacter> c_itemSprites{
	    "ShopItem07"_hash64, "ShopItem08"_hash64, "ShopItem09"_hash64, "ShopItem10"_hash64,
	    "ShopItem11"_hash64, "ShopItem12"_hash64, "ShopItem13"_hash64, "ShopItem14"_hash64,
	    "ShopItem15"_hash64, "ShopItem16"_hash64, "ShopItem17"_hash64, "ShopItem18"_hash64,
	};
}    // namespace

cg::CharacterItem::CharacterItem(CharacterName characterName, int level) : m_characterName(characterName) {
	m_level          = level;
	m_infoAsset      = "ShopInfo_Characters"_hash64;
	m_infoDesignSize = glm::ivec2(424, 78);

	if(m_characterName < c_itemSprites.size()) { SetItemSprite(c_itemSprites[m_characterName]); }
}

cg::CharacterName cg::CharacterItem::GetCharacterName() const {
	return m_characterName;
}
