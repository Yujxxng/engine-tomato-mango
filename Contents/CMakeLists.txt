set(CONTENTS_HEADERS
		Source/UI/UIController.h
        Source/Game/WaveManager.h
		Source/Game/WavePool.h
		Source/Game/WaveColliderPool.h
		Source/Game/Wave/WaveEvent.h
		Source/Game/Wave/WaveEventFwd.h
)

set(CONTENTS_SOURCES
        Source/Main.cpp
		Source/UI/UIController.cpp
		Source/Game/GameState.cpp
        Source/Game/WaveSystem.cpp
        Source/Game/WavePool.cpp
        Source/Game/WaveColliderPool.cpp
        Source/Game/WaveManager.cpp
        Source/Game/LobbyState.cpp
		Source/Input/GameInput.h
		Source/Input/GameInput.cpp
		Source/NetTest/NetTestState.h
		Source/NetTest/NetTestState.cpp
		Source/NetTest/TestItemPool.h
		Source/NetTest/TestItemPool.cpp

)

add_executable(contents
        ${CONTENTS_SOURCES}
)

target_include_directories(contents
		PUBLIC
		${CMAKE_CURRENT_LIST_DIR}/Source
)

target_link_libraries(contents
        PRIVATE
        # Force inclusion of all object files in the static library for SystemRegistry
        $<LINK_LIBRARY:WHOLE_ARCHIVE, engine>
        project_options
)

target_compile_definitions(contents
		PRIVATE
		TMT_PROJECT_ROOT="${CMAKE_SOURCE_DIR}"
)

add_custom_command(TARGET contents POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_LIST_DIR}/Resources
        $<TARGET_FILE_DIR:contents>/Resources/Contents
)
