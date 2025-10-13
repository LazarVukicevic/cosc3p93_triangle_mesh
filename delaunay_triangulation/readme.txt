Prior to running command 'make', you need to grab the 'libraylib.a' from the raylib source and place it in project's 'lib' directory

Follow the steps below or follow in wiki: https://github.com/raysan5/raylib/wiki/Working-on-GNU-Linux

Steps:
1. Ensure you have GCC, make and git (sudo apt install build-essential git)
2. sudo apt install libasound2-dev libx11-dev libxrandr-dev libxi-dev libgl1-mesa-dev libglu1-mesa-dev libxcursor-dev libxinerama-dev libwayland-dev libxkbcommon-dev
3. git clone --depth 1 https://github.com/raysan5/raylib.git raylib
4. cd raylib/src/
5. make PLATFORM=PLATFORM_DESKTOP
6. while in the src directory of raylib, copy the 'libraylib.a' and paste it into the delaunay triangulation project's 'lib' directory
7. return to delaunay triangulation directory that contains delaunay.cpp and Makefile
8. run make command
9. start program by running ./delaunay

