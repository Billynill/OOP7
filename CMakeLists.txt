cmake_minimum_required(VERSION 3.16)
project(BalagurFateAsync)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(BalagurFateAsync
        main.cpp
)

# Указываем, что нужны потоки
target_compile_features(BalagurFateAsync PRIVATE cxx_std_17)