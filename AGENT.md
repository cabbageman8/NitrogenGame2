This repo is porting the Python game Nitrogen to C++.

The new files for the port are under nitrogen_cpp.
The old game files are in the root of the repo.

Under nitrogen_cpp there are: 
 - src and include directories for the C++
 - tests directory for the unit tests
 - build directory for the build files to end up in
 - dev-container directory for the files which define the build environment
 - docs directory for software design documents
 
 See nitrogen_cpp/docs/AI-Dev-Environment-Diagram-1.drawio.png for a diagram explaining the development environment.
 
As the AI agent, you can use the "docker build" function from your tools list
to run the build and get the current build status.
 
 Your goal is to make a C++ game using SDL3, OpenGL, CMake, and Gtest which replicates the original python game.
