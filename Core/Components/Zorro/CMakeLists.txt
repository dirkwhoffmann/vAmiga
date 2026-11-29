target_include_directories(VACore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(VACore PRIVATE

ZorroManager.cpp
ZorroBoard.cpp
RamExpansion.cpp
Z3RamExpansion.cpp
HdController.cpp
DiagBoard.cpp

)
