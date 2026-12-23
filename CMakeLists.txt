cmake_minimum_required(VERSION 3.16)
project(servicedesk C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 99)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
foreach(config DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${config} ${CMAKE_BINARY_DIR}/bin)
endforeach()

add_executable(servicedesk WIN32 main.cpp sqlite3.c)
target_include_directories(servicedesk PRIVATE .)
target_link_libraries(servicedesk PRIVATE comctl32 comdlg32 ws2_32)

if(MSVC)
    target_compile_options(servicedesk PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:/utf-8>
        $<$<COMPILE_LANGUAGE:CXX>:/EHsc>)
    target_compile_definitions(servicedesk PRIVATE _CRT_SECURE_NO_WARNINGS)
    set_source_files_properties(sqlite3.c PROPERTIES COMPILE_OPTIONS "/w")
endif()

if(MINGW)
    target_compile_options(servicedesk PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-Wall -Wextra>)
endif()
