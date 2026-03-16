# Version
cmake_minimum_required(VERSION 3.23)
#Project
project(OCLTP)
#wxWidgets
find_package(wxWidgets REQUIRED COMPONENTS net core base)
if(wxWidgets_USE_FILE) # not defined in CONFIG mode
    include(${wxWidgets_USE_FILE})
endif()
#Executable
add_executable(OCLTP WIN32)
#Executable output directory
set_target_properties(OCLTP PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin")
# Sub-projects
add_subdirectory(src)
#libraries
target_link_libraries(OCLTP ${wxWidgets_LIBRARIES})