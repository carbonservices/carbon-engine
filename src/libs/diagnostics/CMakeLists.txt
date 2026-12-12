add_library(carbon-engine-diagnostics STATIC
    FeedbackApi.h
    ReleaseApi.h
    UpdateState.h
    PromptState.h
    PromptState.cpp
    DiagnosticCollector.h
    DiagnosticCollector.cpp
    FeedbackService.h
    FeedbackService.cpp
)

target_compile_features(carbon-engine-diagnostics PUBLIC cxx_std_20)
target_compile_definitions(carbon-engine-diagnostics PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN)

target_include_directories(carbon-engine-diagnostics PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../common
    ${CMAKE_CURRENT_SOURCE_DIR}/../system
)

target_link_libraries(carbon-engine-diagnostics PUBLIC
    carbon-engine-logging
    carbon-engine-common
    carbon-engine-system
    Qt6::Core
    Qt6::Network
)

if(WIN32)
    target_link_libraries(carbon-engine-diagnostics PRIVATE dxgi)
endif()
