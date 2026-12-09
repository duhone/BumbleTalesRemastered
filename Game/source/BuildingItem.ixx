/*
 *  BuildingItem.mm
 *  Bumble Tales
 *
 *  Created by Robert Shoemate on 7/7/09.
 *  Copyright 2009 Conjured Realms LLC. All rights reserved.
 *
 */
module;

#include <engine/Engine.h>

#include <glm/glm.hpp>

export module CR.Game.BuildingItem;

import CR.Engine;
import CR.Game.BuildingLevels;
import CR.Game.Constants;
import CR.Game.ShopItem;

import std;
import std.compat;

export namespace CR::Game {
	class BuildingItem : public ShopItem {
	  public:
		BuildingItem(BuildingName buildingName, int level,
		             std::move_only_function<bool(BuildingName)> isBuildingLocked);
		~BuildingItem() override;
		BuildingItem(const BuildingItem&)            = delete;
		BuildingItem& operator=(const BuildingItem&) = delete;

		Constants::ShopItemType GetItemType() const override { return Constants::ShopItemType::Building; }

		BuildingName GetBuildingName() const;

		void SetPosition(float xLoc, float yLoc) override;
		void Render() override;
		void Update() override;

		void SetScissor(CR::Engine::Graphics::Handles::Scissor a_scissor) override;

	  private:
		BuildingName m_buildingName;
		std::move_only_function<bool(BuildingName)> m_isBuildingLocked;
		bool isLocked{true};
		CR::Engine::Graphics::Handles::Sprite lockedItemsSprite;
	};
}    // namespace CR::Game

module :private;

namespace cecore  = CR::Engine::Core;
namespace cegraph = CR::Engine::Graphics;
namespace cg      = CR::Game;

using namespace cecore::Literals;

namespace {
	struct BuildingAssets {
		uint64_t item;
		uint64_t info;
		glm::ivec2 infoSize;
	};

	constexpr std::array<BuildingAssets, cg::NoBuilding> c_buildingAssets{{
	    {"ShopItem01"_hash64, "ShopInfo_Hall"_hash64, {478, 80}},
	    {"ShopItem02"_hash64, "ShopInfo_Police"_hash64, {482, 80}},
	    {"ShopItem03"_hash64, "ShopInfo_Fire"_hash64, {502, 78}},
	    {"ShopItem04"_hash64, "ShopInfo_Lodge"_hash64, {522, 78}},
	    {"ShopItem05"_hash64, "ShopInfo_Theatre"_hash64, {442, 80}},
	    {"ShopItem06"_hash64, "ShopInfo_Green"_hash64, {494, 80}},
	}};

	constexpr uint8_t c_lockZ = 74;
}    // namespace

cg::BuildingItem::BuildingItem(BuildingName buildingName, int level,
                               std::move_only_function<bool(BuildingName)> isBuildingLocked) :
    m_buildingName(buildingName), m_isBuildingLocked(std::move(isBuildingLocked)) {
	cegraph::Sprites::Create("ShopLocks"_hash64, lockedItemsSprite);
	cegraph::Sprites::SetZOrders(lockedItemsSprite, c_lockZ);
	cegraph::Sprites::SetFrames(lockedItemsSprite, (uint16_t)buildingName);

	m_level = level;

	if(m_buildingName < c_buildingAssets.size()) {
		const BuildingAssets& assets = c_buildingAssets[m_buildingName];
		SetItemSprite(assets.item);
		m_infoAsset      = assets.info;
		m_infoDesignSize = assets.infoSize;
	}

	SetPosition(offset.x, offset.y);
}

cg::BuildingItem::~BuildingItem() {
	cegraph::Sprites::Delete(lockedItemsSprite);
}

cg::BuildingName cg::BuildingItem::GetBuildingName() const {
	return m_buildingName;
}

void cg::BuildingItem::SetPosition(float xLoc, float yLoc) {
	ShopItem::SetPosition(xLoc, yLoc);

	glm::uvec2 lockSize{};
	cegraph::Sprites::GetSizes(lockedItemsSprite, lockSize);
	cegraph::Sprites::SetPositions(lockedItemsSprite, offset - glm::vec2(lockSize) / 2.0f);
}

void cg::BuildingItem::Update() {
	if(isLocked && m_isBuildingLocked) { isLocked = m_isBuildingLocked(m_buildingName); }
	m_plusLocked = isLocked;

	ShopItem::Update();
}

void cg::BuildingItem::Render() {
	ShopItem::Render();

	cegraph::Sprites::SetVisibilities(lockedItemsSprite, isLocked);
}

void cg::BuildingItem::SetScissor(CR::Engine::Graphics::Handles::Scissor a_scissor) {
	ShopItem::SetScissor(a_scissor);
	cegraph::Sprites::SetScissors(lockedItemsSprite, a_scissor);
}
