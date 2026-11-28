/*
 *  StoryModeStructures.h
 *  Bumble Tales
 *
 *  Created by Robert Shoemate on 6/27/09.
 *  Copyright 2009 Conjured Realms LLC. All rights reserved.
 *
 */
export module CR.Game.StoryModeStructures;

import CR.Game.Constants;

import std;
import std.compat;

export namespace CR::Game {
	enum MedalType { NoMedal, BronzeMedal, SilverMedal, GoldMedal };

	struct StoryModeScoreData {
		std::array<int, Constants::c_resourceTileTypes> resourceCount{};
		int largestChain{};
		int levelTime{};
		int powersUsed{};
		bool gotTrophy{};
		bool gotStar{};

		std::array<MedalType, Constants::c_resourceTileTypes> tileMedals{};
		MedalType chainMedal{NoMedal};
		MedalType powersUsedMedal{NoMedal};
		MedalType levelTimeMedal{NoMedal};

		StoryModeScoreData() { Reset(); }

		void Reset() {
			resourceCount.fill(0);

			largestChain = 0;
			levelTime    = 0;
			powersUsed   = 0;
			gotTrophy    = false;
			gotStar      = false;
		}

		int GetResourceCount(Constants::ResourceType rType) const { return resourceCount[(size_t)rType]; }

		void SetResourceCount(Constants::ResourceType rType, int _value) { resourceCount[(size_t)rType] = _value; }
	};
}    // namespace CR::Game

module :private;
