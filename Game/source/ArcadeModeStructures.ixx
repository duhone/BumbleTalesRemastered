/*
 *  ArcadeModeStructures.h
 *  Bumble Tales
 *
 *  Created by Robert Shoemate on 8/3/09.
 *  Copyright 2009 Conjured Realms LLC. All rights reserved.
 *
 */
export module CR.Game.ArcadeModeStructures;

import CR.Game.Constants;

import std;
import std.compat;

export namespace CR::Game {
	struct ArcadeModeScoreData {
		std::array<int, Constants::c_resourceTileTypes> resourceCount{};
		int largestChain{};
		int levelTime{};
		int powersUsed{};
		int score{};
		int level{};
		bool newHighScore{};
		bool gotTrophy{};

		ArcadeModeScoreData() { Reset(); }

		void Reset() {
			resourceCount.fill(0);

			largestChain = 0;
			levelTime    = 0;
			powersUsed   = 0;
			score        = 0;
			level        = 0;
			newHighScore = false;
			gotTrophy    = false;
		}

		int GetResourceCount(Constants::ResourceType rType) const { return resourceCount[(size_t)rType]; }

		void SetResourceCount(Constants::ResourceType rType, int _value) { resourceCount[(size_t)rType] = _value; }
	};
}    // namespace CR::Game

module :private;
