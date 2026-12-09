/*
 *  ShopListing.h
 *  Bumble Tales
 *
 *  Created by Robert Shoemate on 7/8/09.
 *  Copyright 2009 Conjured Realms LLC. All rights reserved.
 *
 */
module;

#include <engine/Engine.h>

#include <glm/glm.hpp>

export module CR.Game.ShopListing;

import CR.Engine;

import CR.Game.BuildingItem;
import CR.Game.BuildingLevels;
import CR.Game.CharacterBonus;
import CR.Game.CharacterItem;
import CR.Game.CharacterLevels;
import CR.Game.Constants;
import CR.Game.Event;
import CR.Game.IInputObject;
import CR.Game.IRenderable;
import CR.Game.ScrollNub;
import CR.Game.SeparatorItem;
import CR.Game.ShopItem;
import CR.Game.SplashScreen;

import std;
import std.compat;

export namespace CR::Game {
	// Input priority depends on region creation order: the drag capture region (IInputObject::m_region) is
	// created first, then the scroll nub, then the items, and the list gap region last.
	class ShopListing : public IInputObject, public IRenderable {
	  public:
		ShopListing(int xLoc, int yLoc);
		~ShopListing() override;
		ShopListing(const ShopListing&)            = delete;
		ShopListing& operator=(const ShopListing&) = delete;

		// IRenderable
		void Update() override;
		void Render() override;
		void SetPosition(float xLoc, float yLoc) override;
		void PauseAnimation(bool pause) override;

		// IInputObject
		void FreeResources() override {}
		void Reset() override;

		void LoadFromLevelInfo(const CharacterLevels& cLevels, const BuildingLevels& bLevels);
		void WriteToLevelInfo(CharacterLevels& cLevels, BuildingLevels& bLevels) const;
		void DisplayWinGameSplash();

		void SetStarCount(int _value);

		void OnShopItemClicked(ShopItem* item);
		void OnShopItemPlusClicked(ShopItem* item);
		void OnNewEntrySplashFinished();

		bool GetHasEverything() const;
		bool IsBuildingLocked(BuildingName bName) const;

		CR::Utility::Event ShopItemPlusClicked;
		CR::Utility::Event SplashFinished;

	  private:
		void BeginListDrag();
		void UpdateListDrag();
		void ShowInfoSprite(uint64_t asset, int frame);

		glm::vec2 offset{};
		glm::vec2 minPos{};
		glm::vec2 maxPos{};
		Rect bounds{};
		ScrollNub m_scrollNub;
		std::vector<std::unique_ptr<ShopItem>> m_storeItems;
		CR::Engine::Input::Handles::Region m_gapRegion;
		bool m_listDragging{false};

		CR::Engine::Graphics::Handles::Sprite infoSprite;
		uint64_t m_infoSpriteAsset{0};
		bool m_showInfoSprite{false};
		CharacterBonus characterBonus;
		SplashScreen newEntrySplash;
		SplashScreen winGameSplash;
		std::array<CR::Engine::Audio::Handles::SoundFX, 2> m_purchaseSounds;

		float yDownPos{0.0f};
		bool nubTouchMode{true};

		bool autoScroll{false};
		int autoScrollStep{0};

		CR::Engine::Graphics::Handles::Scissor m_scissor;
	};
}    // namespace CR::Game

module :private;

namespace cecore  = CR::Engine::Core;
namespace ceinput = CR::Engine::Input;
namespace cegraph = CR::Engine::Graphics;
namespace ceaudio = CR::Engine::Audio;
namespace cg      = CR::Game;

using namespace cecore::Literals;

namespace {
	constexpr glm::ivec2 c_screenSize{640, 960};
	constexpr cg::Rect c_listBounds{120, 612, 40, 520};
	constexpr float c_listHeight      = 2092.0f;
	constexpr int c_autoScrollMinimum = 6;
	constexpr size_t c_itemCount      = 20;

	constexpr glm::vec2 c_infoCenter{320.0f, 780.0f};
	constexpr uint8_t c_infoZ   = 60;
	constexpr uint8_t c_splashZ = 75;

	bool ListBoundsContains(const glm::ivec2& point) {
		return point.x > c_listBounds.left && point.x < c_listBounds.left + c_listBounds.right &&
		       point.y > c_listBounds.top && point.y < c_listBounds.top + c_listBounds.bottom;
	}
}    // namespace

cg::ShopListing::ShopListing(int xLoc, int yLoc) :
    m_scrollNub(574, 144, 552), newEntrySplash("ShopNewEntryMessage"_hash64, 1.5f, c_splashZ),
    winGameSplash("ShopEpiloguePopup"_hash64, 2.0f, c_splashZ) {
	minPos = glm::vec2((float)xLoc, -c_listHeight);
	maxPos = glm::vec2((float)xLoc, (float)yLoc);
	bounds = c_listBounds;

	m_storeItems.reserve(c_itemCount);

	newEntrySplash.SetPosition(55, 390);
	newEntrySplash.SplashFinished += CR::Utility::Delegate(this, &ShopListing::OnNewEntrySplashFinished);
	winGameSplash.SetPosition(55, 307);
	winGameSplash.SplashFinished += CR::Utility::Delegate(this, &ShopListing::OnNewEntrySplashFinished);

	m_purchaseSounds = {ceaudio::SoundFX::GetHandle("purchase1"_hash64),
	                    ceaudio::SoundFX::GetHandle("purchase2"_hash64)};

	SetPosition(minPos.x, maxPos.y);

	cegraph::Scissors::Create(glm::ivec4{0, 120, 640, 608}, m_scissor);
}

cg::ShopListing::~ShopListing() {
	m_storeItems.clear();
	cegraph::Scissors::Delete(m_scissor);

	if(infoSprite.isValid()) { cegraph::Sprites::Delete(infoSprite); }
	if(m_gapRegion.isValid()) { ceinput::Regions::release(m_gapRegion); }
}

void cg::ShopListing::Update() {
	UpdateListDrag();

	if(!Disabled()) {
		m_scrollNub.Update();
		if(m_scrollNub.IsDown()) {
			nubTouchMode = true;
			autoScroll   = false;
		}
	}

	const Rect inputClip = Disabled() ? Rect{} : bounds;
	for(auto& item : m_storeItems) {
		item->SetInputClip(inputClip);
		item->Update();
	}

	if(!Disabled() && !m_listDragging && m_gapRegion.isValid()) {
		uint32_t state{};
		ceinput::Regions::getStates(m_gapRegion, state);
		if((state & ceinput::Regions::RegionStates::Pressed) != 0) { BeginListDrag(); }
	}

	// While the list is dragged, the capture region covers the whole screen so the items and nub can't take
	// the touch. Its origin is (0, 0) in both cases, which makes its cursor offset the screen position.
	if(m_listDragging) {
		ceinput::Regions::update(m_region, cecore::Rect2D<int32_t>{{0, 0}, c_screenSize});
	} else {
		ceinput::Regions::update(m_region, cecore::Rect2D<int32_t>{{0, 0}, {0, 0}});
	}

	if(nubTouchMode) {
		float nubPercent = m_scrollNub.GetVerticalPercent();
		float yRange     = maxPos.y - minPos.y;
		float yPos       = maxPos.y - (yRange * nubPercent);
		SetPosition(minPos.x, yPos);
	} else {
		float y1 = maxPos.y - offset.y;
		float y2 = maxPos.y - minPos.y;
		m_scrollNub.SetVerticalPercent(y1 / y2);

		if(autoScroll) { SetPosition(offset.x, offset.y + (float)autoScrollStep); }
	}

	newEntrySplash.Update();
	winGameSplash.Update();
}

void cg::ShopListing::Render() {
	for(auto& item : m_storeItems) { item->Render(); }

	m_scrollNub.Render();

	if(infoSprite.isValid()) { cegraph::Sprites::SetVisibilities(infoSprite, m_showInfoSprite); }

	newEntrySplash.Render();
	winGameSplash.Render();
}

void cg::ShopListing::DisplayWinGameSplash() {
	winGameSplash.StartSplash();
}

void cg::ShopListing::SetPosition(float xLoc, float yLoc) {
	offset = glm::vec2(xLoc, yLoc);

	if(offset.y > maxPos.y) {
		offset.y       = maxPos.y;
		autoScroll     = false;
		autoScrollStep = 0;
	} else if(offset.y < minPos.y) {
		offset.y       = minPos.y;
		autoScroll     = false;
		autoScrollStep = 0;
	}

	int ySpacing = 0;
	for(auto& item : m_storeItems) {
		item->SetPosition(offset.x, offset.y + (float)ySpacing);
		ySpacing += item->GetHeight();
	}
}

void cg::ShopListing::PauseAnimation([[maybe_unused]] bool pause) {}

void cg::ShopListing::Reset() {
	m_listDragging = false;
	autoScroll     = false;
	autoScrollStep = 0;
}

void cg::ShopListing::BeginListDrag() {
	glm::ivec2 cursor{};
	ceinput::Regions::getCursorOffsets(m_region, cursor);

	m_listDragging = true;
	yDownPos       = (float)cursor.y;
	nubTouchMode   = false;
	autoScroll     = false;
	autoScrollStep = 0;
}

void cg::ShopListing::UpdateListDrag() {
	if(!m_listDragging) { return; }

	uint32_t state{};
	ceinput::Regions::getStates(m_region, state);
	if((state & ceinput::Regions::RegionStates::Down) == 0) {
		if(std::abs(autoScrollStep) > c_autoScrollMinimum) { autoScroll = true; }
		m_listDragging = false;
		return;
	}

	glm::ivec2 cursor{};
	ceinput::Regions::getCursorOffsets(m_region, cursor);
	if(!ListBoundsContains(cursor)) { return; }

	float yDiff    = (float)cursor.y - yDownPos;
	yDownPos       = (float)cursor.y;
	autoScrollStep = (int)yDiff;

	SetPosition(offset.x, offset.y + yDiff);
}

void cg::ShopListing::ShowInfoSprite(uint64_t asset, int frame) {
	if(frame < 0) {
		m_showInfoSprite = false;
		return;
	}

	if(!infoSprite.isValid() || asset != m_infoSpriteAsset) {
		if(infoSprite.isValid()) { cegraph::Sprites::Delete(infoSprite); }
		cegraph::Sprites::Create(asset, infoSprite);
		cegraph::Sprites::SetZOrders(infoSprite, c_infoZ);
		m_infoSpriteAsset = asset;
	}

	cegraph::Sprites::SetFrames(infoSprite, (uint16_t)frame);

	glm::uvec2 infoSize{};
	cegraph::Sprites::GetSizes(infoSprite, infoSize);
	cegraph::Sprites::SetPositions(infoSprite, c_infoCenter - glm::vec2(infoSize) / 2.0f);

	m_showInfoSprite = true;
}

void cg::ShopListing::OnShopItemClicked(ShopItem* item) {
	BeginListDrag();

	switch(item->GetItemType()) {
		case Constants::ShopItemType::Building:
			ShowInfoSprite(item->GetInformationAsset(), item->GetLevel());
			break;
		case Constants::ShopItemType::Character: {
			CharacterName cName = static_cast<CharacterItem*>(item)->GetCharacterName();
			ShowInfoSprite(item->GetInformationAsset(),
			               characterBonus.GetBonusAsset(cName, item->GetLevel()));
			break;
		}
		case Constants::ShopItemType::Separator:
			break;
	}
}

void cg::ShopListing::OnShopItemPlusClicked(ShopItem* item) {
	ceaudio::SoundFX::Play(m_purchaseSounds[cecore::Random(0, (int)m_purchaseSounds.size() - 1)]);

	if(item->GetItemType() == Constants::ShopItemType::Character) {
		if(item->GetLevel() % 2 == 1) {
			Disabled(true);
			newEntrySplash.StartSplash();
		}
	}

	ShopItemPlusClicked();
}

void cg::ShopListing::OnNewEntrySplashFinished() {
	Disabled(false);
	SplashFinished();
}

bool cg::ShopListing::GetHasEverything() const {
	for(const auto& item : m_storeItems) {
		if(item->GetLevel() < 5 && item->GetLevel() != -1) { return false; }
	}

	return true;
}

void cg::ShopListing::LoadFromLevelInfo(const CharacterLevels& cLevels, const BuildingLevels& bLevels) {
	if(m_gapRegion.isValid()) { ceinput::Regions::release(m_gapRegion); }
	m_storeItems.clear();

	auto isBuildingLocked = [this](BuildingName bName) { return IsBuildingLocked(bName); };

	m_storeItems.push_back(std::make_unique<SeparatorItem>(HeaderType::BuildingHeader));
	for(BuildingName bName : {TownHall, PoliceStation, Firehouse, Lodge, Theatre, Greenhouse}) {
		m_storeItems.push_back(
		    std::make_unique<BuildingItem>(bName, bLevels.GetBuildingLevel(bName), isBuildingLocked));
	}
	m_storeItems.push_back(std::make_unique<SeparatorItem>(HeaderType::CharacterHeader));
	for(CharacterName cName :
	    {Mayor, Elder, Fireman, Dog, Baker, Teacher, Librarian, Romeo, Felicia, Bruiser, Marla, ChopChop}) {
		m_storeItems.push_back(std::make_unique<CharacterItem>(cName, cLevels.GetCharacterLevel(cName)));
	}

	for(auto& item : m_storeItems) {
		item->OnClicked +=
		    CR::Utility::Delegate1<ShopListing, ShopItem*>(this, &ShopListing::OnShopItemClicked);
		item->OnPlusClicked +=
		    CR::Utility::Delegate1<ShopListing, ShopItem*>(this, &ShopListing::OnShopItemPlusClicked);
		item->SetScissor(m_scissor);
	}

	m_gapRegion = ceinput::Regions::create(
	    cecore::Rect2D<int32_t>{{bounds.left, bounds.top}, {bounds.right, bounds.bottom}});

	SetPosition(offset.x, offset.y);
}

void cg::ShopListing::WriteToLevelInfo(CharacterLevels& cLevels, BuildingLevels& bLevels) const {
	for(const auto& item : m_storeItems) {
		switch(item->GetItemType()) {
			case Constants::ShopItemType::Building: {
				const auto* bItem = static_cast<const BuildingItem*>(item.get());
				bLevels.SetBuildingLevel(bItem->GetBuildingName(), bItem->GetLevel());
				break;
			}
			case Constants::ShopItemType::Character: {
				const auto* cItem = static_cast<const CharacterItem*>(item.get());
				cLevels.SetCharacterLevel(cItem->GetCharacterName(), cItem->GetLevel());
				break;
			}
			case Constants::ShopItemType::Separator:
				break;
		}
	}
}

void cg::ShopListing::SetStarCount(int _value) {
	for(auto& item : m_storeItems) { item->SetStarCount(_value); }
}

bool cg::ShopListing::IsBuildingLocked(BuildingName bName) const {
	std::pair<size_t, size_t> characterItems{};
	switch(bName) {
		case TownHall:
			characterItems = {8, 9};
			break;
		case PoliceStation:
			characterItems = {13, 14};
			break;
		case Firehouse:
			characterItems = {10, 11};
			break;
		case Lodge:
			characterItems = {12, 19};
			break;
		case Theatre:
			characterItems = {17, 15};
			break;
		case Greenhouse:
			characterItems = {16, 18};
			break;
		default:
			return false;
	}

	if(m_storeItems.size() < c_itemCount) { return true; }

	return m_storeItems[characterItems.first]->GetLevel() <= 0 ||
	       m_storeItems[characterItems.second]->GetLevel() <= 0;
}
