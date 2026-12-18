cmake_minimum_required(VERSION 3.20)#<-----------------------this is the minimum version of C++ this program will use
project(F1TelemetryComparer LANGUAGES CXX)#<--------------------------------------------------creates our program in c++

set(CMAKE_CXX_STANDARD 17)#<--------------------------------------------------------version of c++ which we will be using
set(CMAKE_CXX_STANDARD_REQUIRED ON)#<-----the program will fail rather than using an older version of c++ to make it work

find_package(raylib CONFIG REQUIRED)
# target_link_libraries(f1 PRIVATE raylib)
add_executable(f1 main.cpp)#<----------------------------------------------creates the executable for our expanding files
target_compile_options(f1 PRIVATE -Wall -Wextra)
target_link_libraries(f1 PRIVATE raylib)
