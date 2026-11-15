add_executable(science_calculator
    main.cpp
    ScienceCalculator.cpp
)

add_library(lib_calculator
    Scientific.cpp
    History.cpp
)

target_include_directories(lib_calculator
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../include>
)

target_link_libraries(lib_calculator
    PUBLIC
        spdlog::spdlog
)

target_link_libraries(science_calculator
    PRIVATE
        lib_calculator
)

target_include_directories(science_calculator
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)
