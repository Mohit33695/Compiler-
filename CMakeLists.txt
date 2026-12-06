cmake_minimum_required(VERSION 3.16)

project(QuizForge VERSION 1.0.0 LANGUAGES CXX)

find_package(BISON 3.0 REQUIRED)
find_package(FLEX 2.6 REQUIRED)

BISON_TARGET(QuizForgeParser
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/parser.y
    ${CMAKE_CURRENT_BINARY_DIR}/parser.tab.cpp
    DEFINES_FILE ${CMAKE_CURRENT_BINARY_DIR}/parser.tab.hh
)
FLEX_TARGET(QuizForgeLexer
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler/lexer.l
    ${CMAKE_CURRENT_BINARY_DIR}/lexer.flex.cpp
)
ADD_FLEX_BISON_DEPENDENCY(QuizForgeLexer QuizForgeParser)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(quizforge_core STATIC
    compiler/lexer.cpp
    compiler/parser.cpp
    ${BISON_QuizForgeParser_OUTPUTS}
    ${FLEX_QuizForgeLexer_OUTPUTS}
    compiler/ast.cpp
    compiler/semantic.cpp
    compiler/codegen.cpp
)

target_include_directories(quizforge_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/compiler
        ${CMAKE_CURRENT_BINARY_DIR}
)

target_compile_features(quizforge_core PUBLIC cxx_std_17)

add_executable(quizforge
    compiler/main.cpp
)

target_link_libraries(quizforge PRIVATE quizforge_core)

if (MSVC)
    target_compile_options(quizforge_core PRIVATE /W4)
    target_compile_options(quizforge PRIVATE /W4)
else()
    target_compile_options(quizforge_core PRIVATE
        -Wall -Wextra -Wpedantic
    )
    target_compile_options(quizforge PRIVATE
        -Wall -Wextra -Wpedantic
    )
endif()

# GCC 8 and older need an explicit filesystem library on some platforms.
if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU"
    AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 9.0)
    target_link_libraries(quizforge_core PUBLIC stdc++fs)
endif()

include(CTest)

if (BUILD_TESTING)

    add_executable(quizforge_tests
        tests/test_quizforge.cpp
    )

    target_link_libraries(quizforge_tests PRIVATE quizforge_core)

    if (MSVC)
        target_compile_options(quizforge_tests PRIVATE /W4)
    else()
        target_compile_options(quizforge_tests PRIVATE
            -Wall -Wextra -Wpedantic
        )
    endif()

    add_test(
        NAME quizforge_unit_tests
        COMMAND quizforge_tests
    )

    foreach(example_name sample easy hard)
        add_test(
            NAME quizforge_example_${example_name}
            COMMAND quizforge
                "${CMAKE_CURRENT_SOURCE_DIR}/examples/${example_name}.quiz"
                --output
                "${CMAKE_CURRENT_BINARY_DIR}/test-output-${example_name}"
                --no-ast
                --quiet
        )
    endforeach()

    find_program(NODE_EXECUTABLE NAMES node)
    if (NODE_EXECUTABLE)
        foreach(example_name sample easy hard)
            add_test(
                NAME quizforge_generated_js_${example_name}
                COMMAND ${NODE_EXECUTABLE} --check
                    "${CMAKE_CURRENT_BINARY_DIR}/test-output-${example_name}/script.js"
            )
            set_tests_properties(
                quizforge_generated_js_${example_name}
                PROPERTIES
                    DEPENDS quizforge_example_${example_name}
            )
        endforeach()

        add_test(
            NAME quizforge_creator_export
            COMMAND ${NODE_EXECUTABLE}
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_creator_export.js"
                "$<TARGET_FILE:quizforge>"
                "${CMAKE_CURRENT_BINARY_DIR}"
        )
    endif()

endif()
