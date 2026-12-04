block()

set(root "${CMAKE_CURRENT_LIST_DIR}/..")

set(CR_INTERFACE_HEADERS
)

set(CR_INTERFACE_MODULES
)

set(CR_IMPLEMENTATION
    ${root}/source/AppConfig.ixx
    ${root}/source/ArcadeModeGameState.ixx
    ${root}/source/ArcadeModeHUD.ixx
    ${root}/source/ArcadeModeSaveInfo.ixx
    ${root}/source/ArcadeModeScoreView.ixx
    ${root}/source/ArcadeModeStructures.ixx
    ${root}/source/ArcadeModeView.ixx
    ${root}/source/ArcadeRecords.ixx
    ${root}/source/BuildingButtonControl.ixx
    ${root}/source/BuildingHUD.ixx
    ${root}/source/BuildingItem.ixx
    ${root}/source/BuildingLevels.ixx
    ${root}/source/CharacterTale.ixx
    ${root}/source/ChainEffect.ixx
    ${root}/source/ChainEffectManager.ixx
    ${root}/source/CheckboxControl.ixx
    ${root}/source/CharacterBonus.ixx
    ${root}/source/CharacterBonusView.ixx
    ${root}/source/CharacterHUD.ixx
    ${root}/source/CharacterItem.ixx
    ${root}/source/CharacterLevels.ixx
    ${root}/source/CharacterStats.ixx
    ${root}/source/ConfirmEraseDialog.ixx
    ${root}/source/Constants.ixx
    ${root}/source/CounterFont.ixx
    ${root}/source/CrystalParticle.ixx
    ${root}/source/CrystalParticleSystem.ixx
    ${root}/source/Event.ixx
    ${root}/source/FSM.ixx
    ${root}/source/FunctionObjects.ixx
    ${root}/source/Game.ixx
    ${root}/source/HelpMenuScreen.ixx
    ${root}/source/HelpMenuView.ixx
    ${root}/source/HomeMenuScreen.ixx
    ${root}/source/HomeMenuView.ixx
    ${root}/source/IInputObject.ixx
    ${root}/source/InputButton.ixx
    ${root}/source/IParticle.ixx
    ${root}/source/IParticleSystem.ixx
    ${root}/source/IRenderable.ixx
    ${root}/source/ISavableView.ixx
    ${root}/source/ISaveOnTerminate.ixx
    ${root}/source/IScrapbookChapter.ixx
    ${root}/source/ITouchable.ixx
    ${root}/source/IView.ixx
    ${root}/source/main.cpp
    ${root}/source/MainMenuGameState.ixx
    ${root}/source/NumberFont.ixx
    ${root}/source/OptionsMenuScreen.ixx
    ${root}/source/OptionsMenuView.ixx
    ${root}/source/ParticleSystemManager.ixx
    ${root}/source/PauseMenuView.ixx
    ${root}/source/Property.ixx
    ${root}/source/RadioButtonControl.ixx
    ${root}/source/ResourceBar.ixx
    ${root}/source/RepeatedSpriteHelper.ixx
    ${root}/source/ResourcePuzzle.ixx
    ${root}/source/ResourceTile.ixx
    ${root}/source/SaveInfo.ixx
    ${root}/source/SavedGame.ixx
    ${root}/source/SaveGameManager.ixx
    ${root}/source/SBCharacterChapter.ixx
    ${root}/source/SBRecordChapter.ixx
    ${root}/source/SBTrophyChapter.ixx
    ${root}/source/SeparatorItem.ixx
    ${root}/source/ScrapbookMenuScreen.ixx
    ${root}/source/ScrapbookMenuView.ixx
    ${root}/source/ScrollNub.ixx
    ${root}/source/SettingsSaveInfo.ixx
    ${root}/source/ShopItem.ixx
    ${root}/source/ShopListing.ixx
    ${root}/source/ShopMenuView.ixx
    ${root}/source/StarMeter.ixx
    ${root}/source/SpecialSelector.ixx
    ${root}/source/SplashScreen.ixx
    ${root}/source/SplashScreenMenu.ixx
    ${root}/source/SplashScreenMenuView.ixx
    ${root}/source/StarHUD.ixx
    ${root}/source/StoryModeGameState.ixx
    ${root}/source/StoryModeHUD.ixx
    ${root}/source/StoryModeSaveInfo.ixx
    ${root}/source/StoryModeScoreView.ixx
    ${root}/source/StoryModeStructures.ixx
    ${root}/source/StoryModeView.ixx
    ${root}/source/StoryRecords.ixx
    ${root}/source/TileSelector.ixx
    ${root}/source/TimeDisplay.ixx
    ${root}/source/Timer.ixx
    ${root}/source/TimerBar.ixx
    ${root}/source/Trophies.ixx
    ${root}/source/TrophyButton.ixx
    ${root}/source/TrophySaveInfo.ixx
    ${root}/source/YouGotSlider.ixx
)

set(CR_BUILD_FILES
    ${root}/build/build.cmake
)

set(CR_SCHEMA_FILES
)

set(CR_GENERATED_FILES
)

add_executable(BumbleTalesRemastered 
)

settingsCR(BumbleTalesRemastered)

target_link_libraries(BumbleTalesRemastered PUBLIC
	engine
)

target_compile_definitions(BumbleTalesRemastered PRIVATE ASSETS_FOLDER="${root}/../Assets")

endblock()