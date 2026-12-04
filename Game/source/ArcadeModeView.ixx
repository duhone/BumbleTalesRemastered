/*
 *  ArcadeModeView.h
 *  Bumble Tales
 *
 *  Created by Robert Shoemate on 7/30/09.
 *  Copyright 2009 Conjured Realms LLC. All rights reserved.
 *
 */
module;

#include <engine/Engine.h>

#include <glm/glm.hpp>

export module CR.Game.ArcadeModeView;

import CR.Engine;

import CR.Game.ArcadeModeHUD;
import CR.Game.ArcadeModeSaveInfo;
import CR.Game.ArcadeModeStructures;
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
import CR.Game.StoryModeSaveInfo;
import CR.Game.Timer;
import CR.Game.Trophies;
import CR.Game.TrophySaveInfo;

import std;
import std.compat;

export namespace CR::Game {
	class ArcadeModeView : public IView {
	  public:
		ArcadeModeView();
		~ArcadeModeView() override;

		ArcadeModeView(const ArcadeModeView&)            = delete;
		ArcadeModeView& operator=(const ArcadeModeView&) = delete;

		// IView
		void Update() override;
		void Render() override;
		void PauseAnimation(bool pause) override;
		bool IsPaused() const override { return m_isPaused; }

		void OnPauseButtonPressed();
		void OnTriggerScoreScreen();

		// ArcadeModeHud
		void OnTimerExpired();

		void PerformLevelUp();

		// Character HUD
		void OnCharacterHUDButtonPressed();

		// Building HUD
		void OnPowerUsed();

		// ResourcePuzzle
		void OnIncrementChain();
		void OnResourcesRetrieved(Constants::ResourceType rType, int cnt);
		void OnMoveMade();

		void LoadFromSaveInfo(ArcadeModeSaveInfo* saveInfo);
		void LoadStarBonusSaveInfo(StoryModeSaveInfo* saveInfo);
		void WriteToSaveInfo(ArcadeModeSaveInfo* saveInfo);
		void LoadFromTrophySaveInfo(TrophySaveInfo* saveInfo);
		void WriteToTrophySaveInfo(TrophySaveInfo* saveInfo);
		void LoadFromSettingsSaveInfo(SettingsSaveInfo* saveInfo);

		CR::Utility::Event OnShowPauseMenu;
		CR::Utility::Event1<ArcadeModeScoreData*> OnShowScoreScreen;
		CR::Utility::Event OnShowCharacterBonusMenu;

		void SetCharacterBonus(CharacterName charName, int level);

	  private:
		void DetectAndUpdateHighScores();
		void DetectAndUpdateTrophies();
		void ResetGame();

		bool m_isPaused{false};
		ResourcePuzzle resourcePuzzle;
		CR::Engine::Graphics::Handles::Sprite backgroundSprite;
		InputButton pauseButton;
		ArcadeModeHUD arcadeModeHUD;
		CharacterHUD characterHUD;
		BuildingHUD buildingHUD;
		bool m_performLevelUp{false};
		bool m_isChaining{false};
		int m_chainCount{0};
		int m_currentMoveScore{0};
		int m_sessionMoves{0};
		int m_sessionPowers{0};
		float m_sessionTime{0};

		ArcadeModeScoreData m_scoreData;

		float m_levelTime{0};

		int totalPlayTime{0};
		int storyTotalPlayTime{0};

		bool m_resetGame{false};
		bool playedArcadeReady{false};

		// ArcadeModeSaveInfo
		std::vector<int> highScores;
		std::vector<int> highScoresLevels;
		std::vector<int> blocksCleared;
		std::vector<int> storyBlocksCleared;

		int largestChain{0};
		int largestMatch{0};
		int maxPointsOnOneMove{0};
		int maxMovesInSession{0};
		int maxPowersUsedInSession{0};
		int longestSessionTime{0};

		Trophies* trophies{nullptr};
		int megaBlocksCleared{0};
		int qTilesCleared{0};
		bool gotArtOfScoreTrophy{false};
		bool gotMasterStrategistTrophy{false};
		bool gotOutOfTheGatesTrophy{false};
		bool gotDareDevil{false};
		int oldFashionedLevels{0};
		bool completedLevelWithNoPowers{true};

		CR::Engine::Graphics::Handles::Sprite hudClipSprite;

		CR::Engine::Audio::Handles::SoundFX m_arcadeReadySound;
		CR::Engine::Audio::Handles::SoundFX m_levelUpSound;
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
	constexpr uint8_t c_backgroundZ  = 0;
	constexpr uint8_t c_hudClipZ     = 7;
	constexpr uint8_t c_pauseButtonZ = 10;

	constexpr glm::vec2 c_puzzleOffset{6.0f, 140.0f};
	constexpr float c_puzzleSpacing = 2.0f;

	constexpr glm::vec2 c_pauseButtonPosition{520.0f, 20.0f};
	constexpr glm::ivec2 c_arcadeModeHUDCenter{260, 64};
	constexpr glm::vec2 c_characterHUDPosition{490.0f, 794.0f};
	constexpr glm::vec2 c_buildingHUDPosition{8.0f, 790.0f};

	constexpr int c_pointsPerResource = 25;
	constexpr int c_pointsPerLevel    = 200;
}    // namespace

cg::ArcadeModeView::ArcadeModeView() :
	resourcePuzzle(c_puzzleOffset, c_puzzleSpacing), arcadeModeHUD(c_arcadeModeHUDCenter.x, c_arcadeModeHUDCenter.y),
	buildingHUD(resourcePuzzle), blocksCleared(c_resourceTileTypes, 0), storyBlocksCleared(c_resourceTileTypes, 0) {
	cegraph::Sprites::Create("StoryModeBG"_hash64, backgroundSprite);
	cegraph::Sprites::SetZOrders(backgroundSprite, c_backgroundZ);
	cegraph::Sprites::SetPositions(backgroundSprite, glm::vec2{0.0f, 0.0f});

	resourcePuzzle.OnIncrementChain += CR::Utility::Delegate(this, &ArcadeModeView::OnIncrementChain);
	resourcePuzzle.ResourcesRetrieved +=
		CR::Utility::Delegate2<ArcadeModeView, ResourceType, int>(this, &ArcadeModeView::OnResourcesRetrieved);
	resourcePuzzle.MoveMade += CR::Utility::Delegate(this, &ArcadeModeView::OnMoveMade);

	pauseButton.SetSpriteAndBounds(c_pauseButtonPosition.x, c_pauseButtonPosition.y, "StoryModePause"_hash64,
								   c_pauseButtonZ);
	pauseButton.OnClicked += CR::Utility::Delegate(this, &ArcadeModeView::OnPauseButtonPressed);

	arcadeModeHUD.TimerExpired += CR::Utility::Delegate(this, &ArcadeModeView::OnTimerExpired);

	characterHUD.SetPosition(c_characterHUDPosition.x, c_characterHUDPosition.y);
	characterHUD.OnClicked += CR::Utility::Delegate(this, &ArcadeModeView::OnCharacterHUDButtonPressed);

	buildingHUD.SetPosition(c_buildingHUDPosition.x, c_buildingHUDPosition.y);
	buildingHUD.OnPowerUsed += CR::Utility::Delegate(this, &ArcadeModeView::OnPowerUsed);

	cegraph::Sprites::Create("StoryModeHUDTop"_hash64, hudClipSprite);
	cegraph::Sprites::SetZOrders(hudClipSprite, c_hudClipZ);
	cegraph::Sprites::SetPositions(hudClipSprite, glm::vec2{0.0f, 0.0f});

	m_arcadeReadySound = ceaudio::SoundFX::GetHandle("ArcadeReady"_hash64);
	m_levelUpSound     = ceaudio::SoundFX::GetHandle("levelupfanfare"_hash64);
}

cg::ArcadeModeView::~ArcadeModeView() {
	cegraph::Sprites::Delete(hudClipSprite);
	cegraph::Sprites::Delete(backgroundSprite);
}

void cg::ArcadeModeView::Update() {
	if(m_resetGame) { ResetGame(); }

	if(!resourcePuzzle.IsPuzzleAnimating()) {
		// the chain ended since the puzzle finished animating
		if(m_isChaining) {
			arcadeModeHUD.AddToScore(m_chainCount * m_currentMoveScore);
			m_currentMoveScore += m_chainCount * m_currentMoveScore;

			if(m_chainCount > m_scoreData.largestChain) {
				m_scoreData.largestChain = m_chainCount;

				// store the largest chain as a record if possible
				if(m_scoreData.largestChain > largestChain) largestChain = m_scoreData.largestChain;
			}

			m_chainCount = 0;
			m_isChaining = false;
		}

		// Detect max points on one move
		if(m_currentMoveScore > maxPointsOnOneMove) { maxPointsOnOneMove = m_currentMoveScore; }

		if(m_currentMoveScore >= 250) gotArtOfScoreTrophy = true;
		if(m_currentMoveScore >= 1000) gotMasterStrategistTrophy = true;

		m_currentMoveScore = 0;
	}

	if(m_performLevelUp) {
		// wait for the puzzle to finish chaining/animating to show the level up screen
		if(!resourcePuzzle.IsPuzzleAnimating()) {
			m_performLevelUp = false;
			PerformLevelUp();
		}
	}

	if(!m_isPaused) {
		m_levelTime += Timer::GetTimePassed();
		m_sessionTime += Timer::GetTimePassed();
	}

	resourcePuzzle.Update();
	pauseButton.Update();
	arcadeModeHUD.Update();
	characterHUD.Update();
	buildingHUD.Update();

	if(!playedArcadeReady) {
		ceaudio::SoundFX::Play(m_arcadeReadySound);
		playedArcadeReady = true;
	}
}

void cg::ArcadeModeView::Render() {
	resourcePuzzle.Render();
	pauseButton.Render();
	arcadeModeHUD.Render();
	characterHUD.Render();
	buildingHUD.Render();
}

void cg::ArcadeModeView::OnIncrementChain() {
	m_isChaining = true;
	m_chainCount++;
}

void cg::ArcadeModeView::OnResourcesRetrieved(ResourceType rType, int cnt) {
	// Detect if this was the largest match
	if(cnt > largestMatch) largestMatch = cnt;

	if(rType == QTile) {
		blocksCleared[rType] += cnt;
		qTilesCleared += cnt;
	}

	// Resource Count Calculations
	if((int)rType < 6) {
		cnt += characterHUD.GetCharacterBonus().GetResourceBonus(rType);
		arcadeModeHUD.AddResources(rType, cnt);
		arcadeModeHUD.AddToScore(cnt * c_pointsPerResource);
		m_currentMoveScore += (cnt * c_pointsPerResource);
		blocksCleared[(int)rType] += cnt;
	}

	m_scoreData.SetResourceCount(rType, m_scoreData.GetResourceCount(rType) + cnt);

	// A multi-tile was retrieved, player gets 3 of every basic resource
	if(rType == MTile) {
		blocksCleared[(int)rType] += cnt;
		megaBlocksCleared += cnt;

		for(int i = 0; i < 6; i++) {
			int rBonus = characterHUD.GetCharacterBonus().GetResourceBonus((ResourceType)i);
			arcadeModeHUD.AddResources((ResourceType)i, 3 * cnt + rBonus);
			m_scoreData.SetResourceCount((ResourceType)i,
										 m_scoreData.GetResourceCount((ResourceType)i) + 3 * cnt + rBonus);
			arcadeModeHUD.AddToScore(((3 * cnt) + rBonus) * c_pointsPerResource);
			m_currentMoveScore += (((3 * cnt) + rBonus) * c_pointsPerResource);
			blocksCleared[i] += (3 * cnt) + rBonus;
		}
	}

	// Level up (needs to play level up animation first)
	if(arcadeModeHUD.ResourcesGathered()) { m_performLevelUp = true; }
}

void cg::ArcadeModeView::OnMoveMade() {
	m_sessionMoves++;
}

void cg::ArcadeModeView::OnPauseButtonPressed() {
	OnShowPauseMenu();
}

void cg::ArcadeModeView::OnTriggerScoreScreen() {
	resourcePuzzle.DropTouchValue();
	OnShowScoreScreen(&m_scoreData);
}

void cg::ArcadeModeView::PauseAnimation(bool pause) {
	m_isPaused = pause;
	resourcePuzzle.PauseAnimation(pause);
	arcadeModeHUD.PauseAnimation(pause);
	buildingHUD.PauseAnimation(pause);
	pauseButton.Disabled(pause);
	characterHUD.Disabled(pause);
}

void cg::ArcadeModeView::OnCharacterHUDButtonPressed() {
	OnShowCharacterBonusMenu();
}

void cg::ArcadeModeView::OnPowerUsed() {
	m_scoreData.powersUsed++;
	m_sessionPowers++;
	completedLevelWithNoPowers = false;
}

void cg::ArcadeModeView::PerformLevelUp() {
	ceaudio::SoundFX::Play(m_levelUpSound);

	if(m_levelTime <= 10) gotOutOfTheGatesTrophy = true;

	if(arcadeModeHUD.GetCurrTime() <= 5) gotDareDevil = true;

	if(completedLevelWithNoPowers)
		oldFashionedLevels++;
	else
		oldFashionedLevels = 0;

	arcadeModeHUD.AddToScore(arcadeModeHUD.GetLevel() * c_pointsPerLevel);
	arcadeModeHUD.PerformLevelUp();
	completedLevelWithNoPowers = true;
}

void cg::ArcadeModeView::OnTimerExpired() {
	m_scoreData.levelTime = (int)m_levelTime;
	m_scoreData.level     = arcadeModeHUD.GetLevel();
	m_scoreData.score     = arcadeModeHUD.GetScore();

	totalPlayTime += (int)m_levelTime;
	m_levelTime = 0;
	DetectAndUpdateHighScores();
	DetectAndUpdateTrophies();
	megaBlocksCleared = 0;
	qTilesCleared     = 0;
	m_resetGame       = true;

	OnTriggerScoreScreen();
}

void cg::ArcadeModeView::ResetGame() {
	m_scoreData.Reset();
	m_resetGame = false;
	arcadeModeHUD.Reset();
	resourcePuzzle.ResetPuzzle();
	buildingHUD.ResetBuildingDelays();
	qTilesCleared     = 0;
	megaBlocksCleared = 0;
	ceaudio::SoundFX::Play(m_arcadeReadySound);
}

void cg::ArcadeModeView::DetectAndUpdateHighScores() {
	int currScore = arcadeModeHUD.GetScore();

	// high score list is in order, this loops from highest to lowest score
	for(size_t i = 0; i < highScores.size(); i++) {
		if(currScore > highScores[i]) {
			m_scoreData.newHighScore = true;

			// shift the rest of the scores down, and insert this one
			for(size_t j = highScores.size() - 1; j > i; j--) {
				highScores[j]       = highScores[j - 1];
				highScoresLevels[j] = highScoresLevels[j - 1];
			}

			highScores[i]       = m_scoreData.score;
			highScoresLevels[i] = m_scoreData.level;
			break;
		}
	}
}

void cg::ArcadeModeView::DetectAndUpdateTrophies() {
	std::vector<TrophyName> gotTrophies;
	gotTrophies.reserve(32);

	// CityMaster - STORY MODE ONLY
	// WellRounded - STORY MODE ONLY

	// IHeartBumbles
	if(buildingHUD.GetIHeartBumblesTrophy()) gotTrophies.push_back(IHeartBumblesTrophy);

	// BrickBreaker
	if(blocksCleared[Brick] + storyBlocksCleared[Brick] >= 5000) gotTrophies.push_back(BrickBreakerTrophy);

	// WoodChipper
	if(blocksCleared[Wood] + storyBlocksCleared[Wood] >= 6000) gotTrophies.push_back(WoodChipperTrophy);

	// LeafRaker
	if(blocksCleared[Leaf] + storyBlocksCleared[Leaf] >= 7000) gotTrophies.push_back(LeafRakerTrophy);

	// GoldMiner
	if(blocksCleared[Gold] + storyBlocksCleared[Gold] >= 8000) gotTrophies.push_back(GoldMinerTrophy);

	// CrystalClearer
	if(blocksCleared[Crystal] + storyBlocksCleared[Crystal] >= 9000) gotTrophies.push_back(CrystalClearerTrophy);

	// GemCollector
	if(blocksCleared[Diamond] + storyBlocksCleared[Diamond] >= 10000) gotTrophies.push_back(GemCollectorTrophy);

	// MasterPiece
	if(blocksCleared[MTile] + storyBlocksCleared[MTile] >= 500) gotTrophies.push_back(MasterPieceTrophy);

	// Resourceful
	if(blocksCleared[Brick] + blocksCleared[Wood] + blocksCleared[Leaf] + blocksCleared[Gold] + blocksCleared[Crystal] +
		   blocksCleared[Diamond] + blocksCleared[MTile] + blocksCleared[QTile] + storyBlocksCleared[Brick] +
		   storyBlocksCleared[Wood] + storyBlocksCleared[Leaf] + storyBlocksCleared[Gold] +
		   storyBlocksCleared[Crystal] + storyBlocksCleared[Diamond] + storyBlocksCleared[MTile] +
		   storyBlocksCleared[QTile] >=
	   100000) {
		gotTrophies.push_back(ResourcefulTrophy);
	}

	// OnTheLevel
	if(m_scoreData.level >= 50) gotTrophies.push_back(OnTheLevelTrophy);

	// Centurion
	if(m_scoreData.level >= 100) gotTrophies.push_back(CenturionTrophy);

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
	if(totalPlayTime + storyTotalPlayTime >= 7200) gotTrophies.push_back(TimeOnYourHandsTrophy);

	// Arcade Newbie
	if(m_scoreData.score >= 10000) gotTrophies.push_back(ArcadeNewbieTrophy);

	// Arcade Pro
	if(m_scoreData.score >= 100000) gotTrophies.push_back(ArcadeProTrophy);

	// Arcade Master
	if(m_scoreData.score >= 500000) gotTrophies.push_back(ArcadeMasterTrophy);

	// The Art of Score
	if(gotArtOfScoreTrophy) gotTrophies.push_back(TheArtOfScoreTrophy);

	// Master Strategist
	if(gotMasterStrategistTrophy) gotTrophies.push_back(MasterStrategistTrophy);

	// Great Streak
	if(m_scoreData.levelTime >= 180) gotTrophies.push_back(GreatStreakTrophy);

	// Wicked Streak
	if(m_scoreData.levelTime >= 300) gotTrophies.push_back(WickedStreakTrophy);

	// Insane Streak
	if(m_scoreData.levelTime >= 600) gotTrophies.push_back(InsaneStreakTrophy);

	// Energized
	if(m_scoreData.level >= 25) gotTrophies.push_back(EnergizedTrophy);

	// Out of the Gates
	if(gotOutOfTheGatesTrophy) gotTrophies.push_back(OutOfTheGatesTrophy);

	// Dare Devil
	if(gotDareDevil) gotTrophies.push_back(DareDevilTrophy);

	// Old Fashioned
	if(oldFashionedLevels >= 10) gotTrophies.push_back(OldFashionedTrophy);

	// Determine if any new trophies were gotten
	for(TrophyName trophy : gotTrophies) {
		if(!trophies->GetTrophy(trophy)) {
			trophies->SetTrophy(trophy, true);
			m_scoreData.gotTrophy = true;
		}
	}
}

void cg::ArcadeModeView::SetCharacterBonus(CharacterName charName, int level) {
	characterHUD.SetCharacter(charName, level);
	resourcePuzzle.SetDropRateBonusType(characterHUD.GetCharacterBonus().dropRateBonusType);
}

void cg::ArcadeModeView::LoadFromSaveInfo(ArcadeModeSaveInfo* saveInfo) {
	highScores             = saveInfo->GetHighScores();
	highScoresLevels       = saveInfo->GetHighScoresLevels();
	largestChain           = saveInfo->GetLargestChain();
	largestMatch           = saveInfo->GetLargestMatch();
	maxPointsOnOneMove     = saveInfo->GetMaxPointsOnOneMove();
	maxMovesInSession      = saveInfo->GetMaxMovesInSession();
	maxPowersUsedInSession = saveInfo->GetMaxPowersUsedInSession();
	longestSessionTime     = saveInfo->GetLongestSessionTime();
	blocksCleared          = saveInfo->GetBlocksCleared();
	totalPlayTime          = saveInfo->GetTotalPlayTime();
}

void cg::ArcadeModeView::LoadStarBonusSaveInfo(StoryModeSaveInfo* saveInfo) {
	const CharacterLevels* cLevels = saveInfo->GetCharacterLevels();
	CharacterName cChar            = saveInfo->GetCurrentCharacter();
	characterHUD.SetCharacter(cChar, cLevels->GetCharacterLevel(cChar));

	BuildingLevels* bLevels = saveInfo->GetBuildingLevels();
	buildingHUD.SetBuildingLevel(TownHall, bLevels->GetBuildingLevel(TownHall));
	buildingHUD.SetBuildingLevel(PoliceStation, bLevels->GetBuildingLevel(PoliceStation));
	buildingHUD.SetBuildingLevel(Firehouse, bLevels->GetBuildingLevel(Firehouse));
	buildingHUD.SetBuildingLevel(Lodge, bLevels->GetBuildingLevel(Lodge));
	buildingHUD.SetBuildingLevel(Theatre, bLevels->GetBuildingLevel(Theatre));
	buildingHUD.SetBuildingLevel(Greenhouse, bLevels->GetBuildingLevel(Greenhouse));

	buildingHUD.ResetBuildingDelays();

	storyBlocksCleared = saveInfo->GetBlocksCleared();
	storyTotalPlayTime = saveInfo->GetTotalPlayTime();
}

void cg::ArcadeModeView::WriteToSaveInfo(ArcadeModeSaveInfo* saveInfo) {
	// Detect and store max session moves
	if(m_sessionMoves > maxMovesInSession) maxMovesInSession = m_sessionMoves;

	if((int)m_sessionTime > longestSessionTime) longestSessionTime = (int)m_sessionTime;

	if(m_sessionPowers > maxPowersUsedInSession) maxPowersUsedInSession = m_sessionPowers;

	saveInfo->SetHighScores(highScores);
	saveInfo->SetHighScoresLevels(highScoresLevels);
	saveInfo->SetLargestChain(largestChain);
	saveInfo->SetLargestMatch(largestMatch);
	saveInfo->SetMaxPointsOnOneMove(maxPointsOnOneMove);
	saveInfo->SetMaxMovesInSession(maxMovesInSession);
	saveInfo->SetMaxPowersUsedInSession(maxPowersUsedInSession);
	saveInfo->SetLongestSessionTime(longestSessionTime);
	saveInfo->SetBlocksCleared(blocksCleared);
	saveInfo->SetTotalPlayTime(totalPlayTime);
}

void cg::ArcadeModeView::LoadFromTrophySaveInfo(TrophySaveInfo* saveInfo) {
	trophies = saveInfo->GetTrophies();
}

void cg::ArcadeModeView::WriteToTrophySaveInfo(TrophySaveInfo* saveInfo) {
	saveInfo->SetTrophies(trophies);
}

void cg::ArcadeModeView::LoadFromSettingsSaveInfo(SettingsSaveInfo* saveInfo) {
	resourcePuzzle.SetHintsEnabled(saveInfo->GetOptionsHintsOn());
}
