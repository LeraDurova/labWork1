cmake_minimum_required(VERSION 4.1)
project(task2)

# 1. Путь к заголовкам
include_directories("C:/boost_1_87_0")

# 2. Путь к папке с .lib файлами
link_directories("C:/boost_1_87_0/stage/lib")

add_executable(task2 task2.cpp)

# 3. Имена файлов библиотек вручную (пример для Windows)
# Вам придется посмотреть точные названия файлов в папке lib
target_link_libraries(task2 PRIVATE
        libboost_thread-mgw13-mt-x64-1_87.a
        libboost_system-mgw13-mt-x64-1_87.a
)