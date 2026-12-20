cmake_minimum_required(VERSION 3.21)
project(arena_allocator VERSION 0.1.0 LANGUAGES C)

# Стандарт C23
# set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Опции сборки
option(BUILD_SHARED_LIBS "Собирать динамическую библиотеку вместо статической" OFF)
option(ENABLE_ASAN "Включить AddressSanitizer и UBSan" OFF)
option(BUILD_EXAMPLES "Собирать примеры использования" ${PROJECT_IS_TOP_LEVEL})

# Поиск исходных файлов библиотеки
file(GLOB_RECURSE LIB_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c")

add_library(${PROJECT_NAME} ${LIB_SOURCES})
add_library(${PROJECT_NAME}::${PROJECT_NAME} ALIAS ${PROJECT_NAME})

target_compile_features(${PROJECT_NAME} PUBLIC c_std_23)
set_target_properties(${PROJECT_NAME} PROPERTIES C_EXTENSIONS OFF)

# Настройка путей к заголовкам
target_include_directories(${PROJECT_NAME}
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Настройка флагов компиляции и типов сборки (GCC / Clang / MSVC)
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE
        /W4
        $<$<CONFIG:Debug>:/Od /Zi>
        $<$<CONFIG:Release>:/O2>
    )
    if(ENABLE_ASAN)
        target_compile_options(${PROJECT_NAME} PUBLIC /fsanitize=address)
    endif()
else()
    target_compile_options(${PROJECT_NAME} PRIVATE
        -Wall -Wextra -Wpedantic
        $<$<CONFIG:Debug>:-O0 -g3>
        $<$<CONFIG:Release>:-O3 -DNDEBUG>
    )
    if(ENABLE_ASAN)
        target_compile_options(${PROJECT_NAME} PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer -g)
        target_link_options(${PROJECT_NAME} PUBLIC -fsanitize=address,undefined)
    endif()
endif()

# Сборка примеров из папки example/
if(BUILD_EXAMPLES)
    file(GLOB EXAMPLE_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/example/*.c")
    foreach(example_src ${EXAMPLE_SOURCES})
        get_filename_component(example_name ${example_src} NAME_WE)
        add_executable(example_${example_name} ${example_src})
        target_link_libraries(example_${example_name} PRIVATE ${PROJECT_NAME})
    endforeach()
endif()