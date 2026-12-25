cmake_minimum_required(VERSION 3.22.1)
project(massXbox360 LANGUAGES CXX)
add_library(massxbox360 SHARED shell.cpp)
target_compile_features(massxbox360 PRIVATE cxx_std_17)
