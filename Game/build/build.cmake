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

# Deploy bundle: cmake --build --preset profile --target deploy
# Creates <build>/deploy/<config>/ containing the exe, glslc.exe, and an Assets folder with the engine and
# game assets merged, plus the flatbuffer schemas in Assets/Schemas. Also produces a zip next to it.
find_program(CR_GLSLC glslc HINTS "$ENV{VULKAN_SDK}/Bin")
file(GLOB CR_DEPLOY_SCHEMA_DIRS "${root}/../conjure/Engine/Packages/*/source/schemas")

set(CR_DEPLOY_DIR "${CMAKE_BINARY_DIR}/deploy/$<CONFIG>")
set(CR_DEPLOY_COMMANDS
	COMMAND ${CMAKE_COMMAND} -E rm -rf "${CR_DEPLOY_DIR}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${CR_DEPLOY_DIR}/Assets"
	COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:BumbleTalesRemastered>" "${CR_DEPLOY_DIR}"
	COMMAND ${CMAKE_COMMAND} -E copy_directory "${root}/../conjure/Assets" "${CR_DEPLOY_DIR}/Assets"
	COMMAND ${CMAKE_COMMAND} -E copy_directory "${root}/../Assets" "${CR_DEPLOY_DIR}/Assets"
)
foreach(schemaDir ${CR_DEPLOY_SCHEMA_DIRS})
	list(APPEND CR_DEPLOY_COMMANDS
		COMMAND ${CMAKE_COMMAND} -E copy_directory "${schemaDir}" "${CR_DEPLOY_DIR}/Assets/Schemas")
endforeach()
if(CR_GLSLC)
	list(APPEND CR_DEPLOY_COMMANDS
		COMMAND ${CMAKE_COMMAND} -E copy "${CR_GLSLC}" "${CR_DEPLOY_DIR}")
else()
	message(WARNING "glslc not found (set VULKAN_SDK); the deploy bundle will not include glslc.exe")
endif()
list(APPEND CR_DEPLOY_COMMANDS
	COMMAND ${CMAKE_COMMAND} -E chdir "${CR_DEPLOY_DIR}" ${CMAKE_COMMAND} -E tar cf "${CMAKE_BINARY_DIR}/deploy/BumbleTalesRemastered-$<CONFIG>.zip" --format=zip .
)

# Example (Profile build, keeps the console up):
#   cmake --build --preset profile --target deploy
# Output: <build>/deploy/Profile/ and <build>/deploy/BumbleTalesRemastered-Profile.zip
add_custom_target(deploy
	${CR_DEPLOY_COMMANDS}
	DEPENDS BumbleTalesRemastered
	COMMENT "Creating deploy bundle in ${CR_DEPLOY_DIR}"
	VERBATIM
)
set_target_properties(deploy PROPERTIES FOLDER "Game")

endblock()