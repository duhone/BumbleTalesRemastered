export module CR.Game.Constants;

import std;
import std.compat;

export namespace CR::Game::Constants {
	// main menu game states
	constexpr int SPLASH_MENU_STATE    = 0;
	constexpr int HOME_MENU_STATE      = 1;
	constexpr int OPTIONS_MENU_STATE   = 2;
	constexpr int HELP_MENU_STATE      = 3;
	constexpr int SCRAPBOOK_MENU_STATE = 4;

	constexpr uint32_t MAIN_MENU_STATE   = 0;
	constexpr uint32_t STORY_MODE_STATE  = 1;
	constexpr uint32_t ARCADE_MODE_STATE = 2;

	constexpr int c_resourceTileWidth  = 88;
	constexpr int c_resourceTileHeight = 88;
	constexpr int c_resourceTileTypes  = 8;

	constexpr int c_puzzleXTiles          = 7;
	constexpr int c_puzzleYTiles          = 7;
	constexpr int c_tilesRequiredForMatch = 3;

	enum ResourceType {
		Leaf    = 0,
		Brick   = 1,
		Wood    = 2,
		Crystal = 3,
		Diamond = 4,
		Gold    = 5,
		MTile   = 6,
		QTile   = 7,
		NoTile,
		NUMResourceTypes
	};
	enum AnimationStatus { AnimationOff, AnimationOn };
	enum AnimationDirection { AnimateUp, AnimateDown, AnimateLeft, AnimateRight };

	enum class ShopItemType : uint8_t { Separator, Building, Character };

}    // namespace CR::Game::Constants