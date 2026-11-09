cmake_minimum_required(VERSION 3.20)

project(m8c_cardputerzero LANGUAGES C)

include(CTest)
enable_testing()

add_subdirectory(platform/cardputerzero)
