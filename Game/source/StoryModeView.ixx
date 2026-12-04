/*
 *  StoryModeView.h
 *  Bumble Tales
 *
 *  Created by Robert Shoemate on 5/24/09.
 *  Copyright 2009 Conjured Realms LLC. All rights reserved.
 *
 */
module;

#include <engine/Engine.h>

#include <glm/glm.hpp>

export module CR.Game.StoryModeView;

import CR.Engine;

import CR.Game.ArcadeModeSaveInfo;
import CR.Game.BuildingHUD;
import CR.Game.BuildingLevels;
import CR.Game.CharacterHUD;
import CR.Game.CharacterLevels;
import CR.Game.Constants;
import CR.Game.Event;
import CR.Game.InputButton;
import CR.Game.IView;
import CR.Game.ResourcePuzzle;
import CR.Game.SettingsSaveInfo;
import CR.Game.SplashScreen;
import CR.Game.StarHUD;
import CR.Game.StoryModeHUD;
import CR.Game.StoryModeSaveInfo;
import CR.Game.StoryModeStructures;
import CR.Game.Timer;
import CR.Game.Trophies;
import CR.Game.TrophySaveInfo;

import std;
import std.compat;

export namespace CR::Game {
	class StoryModeView : public IView {
	  public:
		StoryModeView();
		~StoryModeView() override;

		StoryModeView(const StoryModeView&)            = delete;
		StoryModeView& operator=(const StoryModeView&) = delete;

		// IView
		void Update() override;
		void Render() override;
		void PauseAnimation(bool pause) override;
		bool IsPaused() const override { return m_isPaused; }

		void OnPauseButtonPressed();
		void OnTriggerScoreScreen();

		// Star HUD
		void OnStarHUDButtonPressed();
		void PerformLevelUp();

		// Character HUD
		void OnCharacterHUDButtonPressed();

		// Building HUD
		void OnPowerUsed();

		// ResourcePuzzle
		void OnIncrementChain();
		void OnResourcesRetrieved(Constants::ResourceType rType, int cnt);

		void LoadFromSaveInfo(StoryModeSaveInfo* saveInfo);
		void LoadStarBonusSaveInfo(StoryModeSaveInfo* saveInfo);
		void WriteToSaveInfo(StoryModeSaveInfo* saveInfo);
		void LoadFromTrophySaveInfo(TrophySaveInfo* saveInfo);
		void WriteToTrophySaveInfo(TrophySaveInfo* saveInfo);
		void LoadArcadeBlocksCleared(ArcadeModeSaveInfo* saveInfo);
		void LoadFromSettingsSaveInfo(SettingsSaveInfo* saveInfo);

		CR::Utility::Event OnShowPauseMenu;
		CR::Utility::Event1<StoryModeScoreData*> OnShowScoreScreen;
		CR::Utility::Event OnShowCharacterBonusMenu;
		CR::Utility::Event OnShowStore;

		void SetCharacterBonus(CharacterName charName, int level);

		void TriggerTouchToEnterStore();
		int GetCurrentLevel() const { return storyModeHUD.GetLevel(); }

	  private:
		void DetectAndUpdateMedals();
		MedalType GetMedalForTile(Constants::ResourceType rType);
		void DetectAndUpdateTrophies();

		bool m_isPaused{false};
		ResourcePuzzle resourcePuzzle;
		CR::Engine::Graphics::Handles::Sprite backgroundSprite;
		InputButton pauseButton;
		StarHUD starHUDButton;
		StoryModeHUD storyModeHUD;
		CharacterHUD characterHUD;
		BuildingHUD buildingHUD;
		bool m_performLevelUp{false};
		bool m_isChaining{false};
		int m_chainCount{0};
		Trophies* trophies{nullptr};
		StoryModeScoreData m_scoreData;

		float m_levelTime{0};

		int totalPlayTime{0};
		int arcadeTotalPlayTime{0};

		// StoryModeSaveInfo
		std::vector<int> blocksCleared;
		std::vector<int> arcadeBlocksCleared;

		int largestChain{0};
		int largestMatch{0};

		int megaBlocksCleared{0};
		int qTilesCleared{0};

		int bronzeMedals{0};
		int silverMedals{0};
		int goldMedals{0};

		int receivedStars{0};
		bool gotWellRounded{false};
		bool gotMasterStoryTeller{false};

		bool hasOpenedStore{false};
		SplashScreen touchToEnterShop;

		CR::Engine::Graphics::Handles::Sprite hudClipSprite;

		CR::Engine::Audio::Handles::SoundFX m_shopOpenSound;
		CR::Engine::Audio::Handles::SoundFX m_levelUpSound;
		CR::Engine::Audio::Handles::Music m_storyMusic1;
		CR::Engine::Audio::Handles::Music m_storyMusic2;
	};
}    // namespace CR::Game

module :private;

namespace cecore  = CR::Engine::Core;
namespace ceaudio = CR::Engine::Audio;
namespace cegraph = CR::Engine::Graphics;
namespace cg      = CR::Game;

using namespace cecore::Literals;
using namespace cg::Constants;

namespace {
	constexpr uint8_t c_backgroundZ   = 0;
	constexpr uint8_t c_hudClipZ      = 7;
	constexpr uint8_t c_pauseButtonZ  = 20;
	constexpr int c_touchToEnterShopZ = 22;

	constexpr glm::vec2 c_puzzleOffset{6.0f, 140.0f};
	constexpr float c_puzzleSpacing = 2.0f;

	constexpr glm::vec2 c_pauseButtonPosition{520.0f, 20.0f};
	constexpr glm::vec2 c_starHUDPosition{420.0f, 8.0f};
	constexpr glm::ivec2 c_storyModeHUDCenter{212, 64};
	constexpr glm::vec2 c_characterHUDPosition{490.0f, 794.0f};
	constexpr glm::vec2 c_buildingHUDPosition{8.0f, 790.0f};
	constexpr glm::vec2 c_touchToEnterShopPosition{349.0f, 127.0f};

	constexpr float c_touchToEnterShopDelay = 3.0f;

	constexpr int c_maxStars = 90;
}    // namespace

cg::StoryModeView::StoryModeView() :
	resourcePuzzle(c_puzzleOffset, c_puzzleSpacing), storyModeHUD(c_storyModeHUDCenter.x, c_storyModeHUDCenter.y),
	buildingHUD(resourcePuzzle), blocksCleared(c_resourceTileTypes, 0), arcadeBlocksCleared(c_resourceTileTypes, 0),
	touchToEnterShop("ShopTouchToEnterShop"_hash64, c_touchToEnterShopDelay, c_touchToEnterShopZ) {
	cegraph::Sprites::Create("StoryModeBG"_hash64, backgroundSprite);
	cegraph::Sprites::SetZOrders(backgroundSprite, c_backgroundZ);
	cegraph::Sprites::SetPositions(backgroundSprite, glm::vec2{0.0f, 0.0f});

	touchToEnterShop.SetPosition(c_touchToEnterShopPosition.x, c_touchToEnterShopPosition.y);
	touchToEnterShop.SetFadeEffect(true);

	resourcePuzzle.OnIncrementChain += CR::Utility::Delegate(this, &StoryModeView::OnIncrementChain);
	resourcePuzzle.ResourcesRetrieved +=
		CR::Utility::Delegate2<StoryModeView, ResourceType, int>(this, &StoryModeView::OnResourcesRetrieved);

	pauseButton.SetSpriteAndBounds(c_pauseButtonPosition.x, c_pauseButtonPosition.y, "StoryModePause"_hash64,
								   c_pauseButtonZ);
	pauseButton.SetSound("shopopen"_hash64);
	pauseButton.OnClicked += CR::Utility::Delegate(this, &StoryModeView::OnPauseButtonPressed);

	starHUDButton.SetPosition(c_starHUDPosition.x, c_starHUDPosition.y);
	starHUDButton.OnClicked += CR::Utility::Delegate(this, &StoryModeView::OnStarHUDButtonPressed);

	characterHUD.SetPosition(c_characterHUDPosition.x, c_characterHUDPosition.y);
	characterHUD.OnClicked += CR::Utility::Delegate(this, &StoryModeView::OnCharacterHUDButtonPressed);

	buildingHUD.SetPosition(c_buildingHUDPosition.x, c_buildingHUDPosition.y);
	buildingHUD.OnPowerUsed += CR::Utility::Delegate(this, &StoryModeView::OnPowerUsed);

	cegraph::Sprites::Create("StoryModeHUDTop"_hash64, hudClipSprite);
	cegraph::Sprites::SetZOrders(hudClipSprite, c_hudClipZ);
	cegraph::Sprites::SetPositions(hudClipSprite, glm::vec2{0.0f, 0.0f});

	m_shopOpenSound = ceaudio::SoundFX::GetHandle("shopopen"_hash64);
	m_levelUpSound  = ceaudio::SoundFX::GetHandle("levelupfanfare"_hash64);
	m_storyMusic1   = ceaudio::Music::GetHandle("bgmStory1"_hash64);
	m_storyMusic2   = ceaudio::Music::GetHandle("bgmStory2"_hash64);
}

cg::StoryModeView::~StoryModeView() {
	cegraph::Sprites::Delete(backgroundSprite);
	cegraph::Sprites::Delete(hudClipSprite);
}

void cg::StoryModeView::Update() {
	if(!resourcePuzzle.IsPuzzleAnimating()) {
		// the chain ended since the puzzle finished animating
		if(m_isChaining) {
			if(m_chainCount > m_scoreData.largestChain) {
				m_scoreData.largestChain = m_chainCount;

				// store the largest chain as a record if possible
				if(m_scoreData.largestChain > largestChain) largestChain = m_scoreData.largestChain;
			}

			m_chainCount = 0;
			m_isChaining = false;
		}
	}

	if(m_performLevelUp) {
		// wait for the puzzle to finish chaining/animating to show the level up screen
		if(!resourcePuzzle.IsPuzzleAnimating()) {
			m_performLevelUp = false;
			PerformLevelUp();
			OnTriggerScoreScreen();
		}
	}

	if(!m_isPaused) { m_levelTime += Timer::GetTimePassed(); }

	resourcePuzzle.Update();
	pauseButton.Update();
	storyModeHUD.Update();
	starHUDButton.Update();
	characterHUD.Update();
	buildingHUD.Update();
	touchToEnterShop.Update();
}

void cg::StoryModeView::Render() {
	resourcePuzzle.Render();
	pauseButton.Render();
	storyModeHUD.Render();
	starHUDButton.Render();
	characterHUD.Render();
	buildingHUD.Render();
	touchToEnterShop.Render();
}

void cg::StoryModeView::OnIncrementChain() {
	m_isChaining = true;
	m_chainCount++;
}

void cg::StoryModeView::OnResourcesRetrieved(ResourceType rType, int cnt) {
	// Detect if this was the largest match
	if(cnt > largestMatch) largestMatch = cnt;

	if(rType == QTile) {
		blocksCleared[rType] += cnt;
		qTilesCleared += cnt;
	}

	// Resource Count Calculations
	if((int)rType < 6) {
		cnt += characterHUD.GetCharacterBonus().GetResourceBonus(rType);
		storyModeHUD.AddResources(rType, cnt);
		blocksCleared[(int)rType] += cnt;
	}

	m_scoreData.SetResourceCount(rType, m_scoreData.GetResourceCount(rType) + cnt);

	// A multi-tile was retrieved, player gets 3 of every basic resource
	if(rType == MTile) {
		blocksCleared[(int)rType] += cnt;
		megaBlocksCleared += cnt;

		for(int i = 0; i < 6; i++) {
			int rBonus = characterHUD.GetCharacterBonus().GetResourceBonus((ResourceType)i);
			storyModeHUD.AddResources((ResourceType)i, 3 * cnt + rBonus);
			m_scoreData.SetResourceCount((ResourceType)i,
										 m_scoreData.GetResourceCount((ResourceType)i) + 3 * cnt + rBonus);
			blocksCleared[i] += (3 * cnt) + rBonus;
		}
	}

	// Level up (needs to play level up animation first)
	if(storyModeHUD.ResourcesGathered()) { m_performLevelUp = true; }
}

void cg::StoryModeView::OnPauseButtonPressed() {
	OnShowPauseMenu();
}

void cg::StoryModeView::OnTriggerScoreScreen() {
	OnShowScoreScreen(&m_scoreData);
}

void cg::StoryModeView::PauseAnimation(bool pause) {
	m_isPaused = pause;
	resourcePuzzle.PauseAnimation(pause);
	storyModeHUD.PauseAnimation(pause);
	starHUDButton.PauseAnimation(pause);
	buildingHUD.PauseAnimation(pause);
	pauseButton.Disabled(pause);
	starHUDButton.Disabled(pause);
	characterHUD.Disabled(pause);
}

void cg::StoryModeView::OnStarHUDButtonPressed() {
	hasOpenedStore = true;
	OnShowStore();
}

void cg::StoryModeView::OnCharacterHUDButtonPressed() {
	ceaudio::SoundFX::Play(m_shopOpenSound);

	OnShowCharacterBonusMenu();
}

void cg::StoryModeView::OnPowerUsed() {
	m_scoreData.powersUsed++;
}

void cg::StoryModeView::PerformLevelUp() {
	ceaudio::SoundFX::Play(m_levelUpSound);

	storyModeHUD.PerformLevelUp();

	if(receivedStars < c_maxStars) {
		starHUDButton.AddStar();
		receivedStars++;
		m_scoreData.gotStar = true;
	} else {
		m_scoreData.gotStar = false;
	}

	totalPlayTime += (int)m_levelTime;

	m_scoreData.levelTime = (int)m_levelTime;
	m_levelTime           = 0;

	DetectAndUpdateMedals();
	DetectAndUpdateTrophies();

	qTilesCleared     = 0;
	megaBlocksCleared = 0;
}

void cg::StoryModeView::SetCharacterBonus(CharacterName charName, int level) {
	characterHUD.SetCharacter(charName, level);
	resourcePuzzle.SetDropRateBonusType(characterHUD.GetCharacterBonus().dropRateBonusType);
}

void cg::StoryModeView::TriggerTouchToEnterStore() {
	if(!hasOpenedStore) touchToEnterShop.StartSplash();
}

void cg::StoryModeView::DetectAndUpdateMedals() {
	int eGold   = 0;
	int eSilver = 0;
	int eBronze = 0;

	m_scoreData.tileMedals[Brick]   = GetMedalForTile(Brick);
	m_scoreData.tileMedals[Gold]    = GetMedalForTile(Gold);
	m_scoreData.tileMedals[Wood]    = GetMedalForTile(Wood);
	m_scoreData.tileMedals[Crystal] = GetMedalForTile(Crystal);
	m_scoreData.tileMedals[Leaf]    = GetMedalForTile(Leaf);
	m_scoreData.tileMedals[Diamond] = GetMedalForTile(Diamond);
	m_scoreData.tileMedals[QTile]   = GetMedalForTile(QTile);
	m_scoreData.tileMedals[MTile]   = GetMedalForTile(MTile);

	for(int i = 0; i < 7; i++) {
		if(m_scoreData.tileMedals[i] == GoldMedal)
			eGold++;
		else if(m_scoreData.tileMedals[i] == SilverMedal)
			eSilver++;
		else if(m_scoreData.tileMedals[i] == BronzeMedal)
			eBronze++;
	}

	// Chain Medal
	if(m_scoreData.largestChain >= 5) {
		m_scoreData.chainMedal = GoldMedal;
		eGold++;
	} else if(m_scoreData.largestChain >= 4) {
		m_scoreData.chainMedal = SilverMedal;
		eSilver++;
	} else if(m_scoreData.largestChain >= 3) {
		m_scoreData.chainMedal = BronzeMedal;
		eBronze++;
	} else {
		m_scoreData.chainMedal = NoMedal;
	}

	// Powers Used Medal
	if(m_scoreData.powersUsed >= 10) {
		m_scoreData.powersUsedMedal = GoldMedal;
		eGold++;
	} else if(m_scoreData.powersUsed >= 7) {
		m_scoreData.powersUsedMedal = SilverMedal;
		eSilver++;
	} else if(m_scoreData.powersUsed >= 4) {
		m_scoreData.powersUsedMedal = BronzeMedal;
		eBronze++;
	} else {
		m_scoreData.powersUsedMedal = NoMedal;
	}

	// Level Time Medal
	m_scoreData.levelTimeMedal = NoMedal;

	// Add medals to saved tally
	goldMedals += eGold;
	silverMedals += eSilver;
	bronzeMedals += eBronze;
}

cg::MedalType cg::StoryModeView::GetMedalForTile(ResourceType rType) {
	int rRequired = storyModeHUD.GetResourceRequirement();
	int bBonus    = (int)(rRequired * 1.5f);
	int sBonus    = (int)(rRequired * 2.0f);
	int gBonus    = (int)(rRequired * 2.5f);

	if(m_scoreData.resourceCount[rType] >= gBonus)
		return GoldMedal;
	else if(m_scoreData.resourceCount[rType] >= sBonus)
		return SilverMedal;
	else if(m_scoreData.resourceCount[rType] >= bBonus)
		return BronzeMedal;
	else
		return NoMedal;
}

void cg::StoryModeView::DetectAndUpdateTrophies() {
	std::vector<TrophyName> gotTrophies;
	gotTrophies.reserve(32);

	// CityMaster
	if(buildingHUD.GetCityMasterTrophy()) gotTrophies.push_back(CityMasterTrophy);

	// WellRounded
	if(gotWellRounded) gotTrophies.push_back(WellRoundedTrophy);

	// IHeartBumbles
	if(buildingHUD.GetIHeartBumblesTrophy()) gotTrophies.push_back(IHeartBumblesTrophy);

	// Master Story Teller
	if(gotMasterStoryTeller) gotTrophies.push_back(MasterStoryTellerTrophy);

	// BrickBreaker
	if(blocksCleared[Brick] + arcadeBlocksCleared[Brick] >= 5000) gotTrophies.push_back(BrickBreakerTrophy);

	// WoodChipper
	if(blocksCleared[Wood] + arcadeBlocksCleared[Wood] >= 6000) gotTrophies.push_back(WoodChipperTrophy);

	// LeafRaker
	if(blocksCleared[Leaf] + arcadeBlocksCleared[Leaf] >= 7000) gotTrophies.push_back(LeafRakerTrophy);

	// GoldMiner
	if(blocksCleared[Gold] + arcadeBlocksCleared[Gold] >= 8000) gotTrophies.push_back(GoldMinerTrophy);

	// CrystalClearer
	if(blocksCleared[Crystal] + arcadeBlocksCleared[Crystal] >= 9000) gotTrophies.push_back(CrystalClearerTrophy);

	// GemCollector
	if(blocksCleared[Diamond] + arcadeBlocksCleared[Diamond] >= 10000) gotTrophies.push_back(GemCollectorTrophy);

	// MasterPiece
	if(blocksCleared[MTile] + arcadeBlocksCleared[MTile] >= 500) gotTrophies.push_back(MasterPieceTrophy);

	// Resourceful
	if(blocksCleared[Brick] + blocksCleared[Wood] + blocksCleared[Leaf] + blocksCleared[Gold] + blocksCleared[Crystal] +
		   blocksCleared[Diamond] + blocksCleared[MTile] + blocksCleared[QTile] + arcadeBlocksCleared[Brick] +
		   arcadeBlocksCleared[Wood] + arcadeBlocksCleared[Leaf] + arcadeBlocksCleared[Gold] +
		   arcadeBlocksCleared[Crystal] + arcadeBlocksCleared[Diamond] + arcadeBlocksCleared[MTile] +
		   arcadeBlocksCleared[QTile] >=
	   100000) {
		gotTrophies.push_back(ResourcefulTrophy);
	}

	// OnTheLevel
	if(storyModeHUD.GetLevel() >= 50) gotTrophies.push_back(OnTheLevelTrophy);

	// Centurion
	if(storyModeHUD.GetLevel() >= 100) gotTrophies.push_back(CenturionTrophy);

	// MedalManiac
	if((bronzeMedals + silverMedals + goldMedals) >= 500) { gotTrophies.push_back(MedalManiacTrophy); }

	// HeavyMedal
	if(goldMedals >= 200) { gotTrophies.push_back(HeavyMedalTrophy); }

	// Power Hungry
	if(m_scoreData.powersUsed >= 10) gotTrophies.push_back(PowerHungryTrophy);

	// Simple Chain
	if(m_scoreData.largestChain >= 3) gotTrophies.push_back(SimpleChainTrophy);

	// Chain Reaction
	if(m_scoreData.largestChain >= 5) gotTrophies.push_back(ChainReactionTrophy);

	// Monster Chain
	if(m_scoreData.largestChain >= 10) gotTrophies.push_back(MonsterChainTrophy);

	// High Five
	if(largestMatch >= 5) gotTrophies.push_back(HighFiveTrophy);

	// Mega Match
	if(megaBlocksCleared >= 5) gotTrophies.push_back(MegaMatchTrophy);

	// The Wild Bunch
	if(qTilesCleared >= 5) gotTrophies.push_back(TheWildBunchTrophy);

	// Time on Your Hands
	if(totalPlayTime + arcadeTotalPlayTime >= 7200) gotTrophies.push_back(TimeOnYourHandsTrophy);

	// Dare Devil - ARCADE MODE ONLY
	// Old Fashioned - ARCADE MODE ONLY

	// Determine if any new trophies were gotten
	for(TrophyName trophy : gotTrophies) {
		if(!trophies->GetTrophy(trophy)) {
			trophies->SetTrophy(trophy, true);
			m_scoreData.gotTrophy = true;
		}
	}
}

void cg::StoryModeView::LoadFromSaveInfo(StoryModeSaveInfo* saveInfo) {
	storyModeHUD.SetLevel(saveInfo->GetLevel());

	LoadStarBonusSaveInfo(saveInfo);
	buildingHUD.ResetBuildingDelays();
	blocksCleared  = saveInfo->GetBlocksCleared();
	bronzeMedals   = saveInfo->GetBronzeMedals();
	silverMedals   = saveInfo->GetSilverMedals();
	goldMedals     = saveInfo->GetGoldMedals();
	totalPlayTime  = saveInfo->GetTotalPlayTime();
	largestMatch   = saveInfo->GetLargestMatch();
	largestChain   = saveInfo->GetLargestChain();
	hasOpenedStore = saveInfo->GetHasOpenedStore();

	int modLevel = (storyModeHUD.GetLevel() - 1) % 10;
	if(modLevel < 5)
		ceaudio::Music::Play(m_storyMusic1);
	else
		ceaudio::Music::Play(m_storyMusic2);
}

void cg::StoryModeView::LoadStarBonusSaveInfo(StoryModeSaveInfo* saveInfo) {
	starHUDButton.SetStars(saveInfo->GetStars());
	starHUDButton.SetMaxedOut(saveInfo->GetHasWonGame());
	receivedStars = saveInfo->GetStarsReceived();

	const CharacterLevels* cLevels = saveInfo->GetCharacterLevels();
	CharacterName cChar            = saveInfo->GetCurrentCharacter();
	characterHUD.SetCharacter(cChar, cLevels->GetCharacterLevel(cChar));

	constexpr std::array c_characters{Mayor,   Elder, Fireman, Dog,     Baker, Teacher,
									  Librarian, Romeo, Felicia, Bruiser, Marla, ChopChop};
	auto isMaxed = [cLevels](CharacterName charName) { return cLevels->GetCharacterLevel(charName) >= 5; };

	// Check for well rounded trophy
	if(std::ranges::any_of(c_characters, isMaxed)) { gotWellRounded = true; }

	// Check for master story teller trophy
	if(std::ranges::all_of(c_characters, isMaxed)) { gotMasterStoryTeller = true; }

	BuildingLevels* bLevels = saveInfo->GetBuildingLevels();
	buildingHUD.SetBuildingLevel(TownHall, bLevels->GetBuildingLevel(TownHall));
	buildingHUD.SetBuildingLevel(PoliceStation, bLevels->GetBuildingLevel(PoliceStation));
	buildingHUD.SetBuildingLevel(Firehouse, bLevels->GetBuildingLevel(Firehouse));
	buildingHUD.SetBuildingLevel(Lodge, bLevels->GetBuildingLevel(Lodge));
	buildingHUD.SetBuildingLevel(Theatre, bLevels->GetBuildingLevel(Theatre));
	buildingHUD.SetBuildingLevel(Greenhouse, bLevels->GetBuildingLevel(Greenhouse));
}

void cg::StoryModeView::WriteToSaveInfo(StoryModeSaveInfo* saveInfo) {
	saveInfo->SetLevel(storyModeHUD.GetLevel());
	saveInfo->SetStars(starHUDButton.GetStars());
	saveInfo->SetCurrentCharacter(characterHUD.GetCharacter());
	saveInfo->SetBlocksCleared(blocksCleared);
	saveInfo->SetBronzeMedals(bronzeMedals);
	saveInfo->SetSilverMedals(silverMedals);
	saveInfo->SetGoldMedals(goldMedals);
	saveInfo->SetTotalPlayTime(totalPlayTime);
	saveInfo->SetStarsReceived(receivedStars);
	saveInfo->SetLargestMatch(largestMatch);
	saveInfo->SetLargestChain(largestChain);
	saveInfo->SetHasOpenedStore(hasOpenedStore);
}

void cg::StoryModeView::LoadFromTrophySaveInfo(TrophySaveInfo* saveInfo) {
	trophies = saveInfo->GetTrophies();
}

void cg::StoryModeView::WriteToTrophySaveInfo(TrophySaveInfo* saveInfo) {
	saveInfo->SetTrophies(trophies);
}

void cg::StoryModeView::LoadArcadeBlocksCleared(ArcadeModeSaveInfo* saveInfo) {
	arcadeBlocksCleared = saveInfo->GetBlocksCleared();
	arcadeTotalPlayTime = saveInfo->GetTotalPlayTime();
}

void cg::StoryModeView::LoadFromSettingsSaveInfo(SettingsSaveInfo* saveInfo) {
	resourcePuzzle.SetHintsEnabled(saveInfo->GetOptionsHintsOn());
}
