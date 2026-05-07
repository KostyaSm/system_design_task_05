cmake_minimum_required(VERSION 3.16)
project(fitness_tracker CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Поиск пакетов userver
find_package(userver REQUIRED)

# Исходные файлы проекта (включая новые модули кеширования и rate limiting)
set(SOURCES
    src/main.cpp
    src/handlers/auth_handlers.cpp
    src/handlers/user_handlers.cpp
    src/handlers/exercise_handlers.cpp
    src/handlers/workout_handlers.cpp
    src/cache/redis_cache.cpp
    src/rate_limiting/rate_limiter.cpp
)

# Заголовочные файлы
set(HEADERS
    src/handlers/auth_handlers.hpp
    src/handlers/user_handlers.hpp
    src/handlers/exercise_handlers.hpp
    src/handlers/workout_handlers.hpp
    src/cache/redis_cache.hpp
    src/rate_limiting/rate_limiter.hpp
)

# Создание исполняемого файла
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# Линковка библиотек userver + Redis клиент
target_link_libraries(${PROJECT_NAME} PRIVATE
    userver::client
    userver::redis_client
)

# Флаги компиляции
target_compile_options(${PROJECT_NAME} PRIVATE
    -Wall -Wextra -Werror -Wpedantic
    -Wno-deprecated-declarations
)

# Пути для include
target_include_directories(${PROJECT_NAME} PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

# Копирование конфигурации в билд-директорию
configure_file(configs/config.yaml ${CMAKE_BINARY_DIR}/configs/config.yaml COPYONLY)