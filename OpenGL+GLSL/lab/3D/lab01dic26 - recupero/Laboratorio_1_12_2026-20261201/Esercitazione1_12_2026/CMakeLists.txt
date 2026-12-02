cmake_minimum_required(VERSION 3.16)
project(Esercitazione1_12_2026 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

list(APPEND CMAKE_PREFIX_PATH /opt/homebrew /usr/local)

find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)

# GLM
find_package(glm CONFIG QUIET)
if(NOT glm_FOUND)
  find_path(GLM_INCLUDE_DIR glm/glm.hpp HINTS /opt/homebrew/include /usr/local/include)
  if(NOT GLM_INCLUDE_DIR)
    message(FATAL_ERROR "GLM non trovato. Installalo con: brew install glm")
  endif()
  add_library(glm INTERFACE)
  target_include_directories(glm INTERFACE "${GLM_INCLUDE_DIR}")
  set(GLM_TARGET glm)
else()
  set(GLM_TARGET glm::glm)
endif()

# Assimp (usato da ObjLoader.cpp)
find_package(assimp CONFIG QUIET)
if(NOT assimp_FOUND)
  find_library(ASSIMP_LIBRARY NAMES assimp HINTS /opt/homebrew/lib /usr/local/lib)
  find_path(ASSIMP_INCLUDE_DIR assimp/Importer.hpp HINTS /opt/homebrew/include /usr/local/include)
  if(NOT ASSIMP_LIBRARY)
    message(FATAL_ERROR "Assimp non trovato su macOS. Installalo con: brew install assimp")
  endif()
  add_library(assimp_ext UNKNOWN IMPORTED)
  set_target_properties(assimp_ext PROPERTIES IMPORTED_LOCATION "${ASSIMP_LIBRARY}")
  if(ASSIMP_INCLUDE_DIR)
    set_target_properties(assimp_ext PROPERTIES INTERFACE_INCLUDE_DIRECTORIES "${ASSIMP_INCLUDE_DIR}")
  endif()
  set(ASSIMP_TARGET assimp_ext)
else()
  set(ASSIMP_TARGET assimp::assimp)
endif()

set(DEPS "${CMAKE_CURRENT_SOURCE_DIR}/../CG_OpenGL_3D_Template/dependencies_GL_GLFW")
set(IMGUI "${DEPS}/ImGui")

# Libreria GLAD
add_library(glad STATIC "${DEPS}/glad.c")
target_include_directories(glad PUBLIC "${DEPS}/include")
target_link_libraries(glad PUBLIC ${CMAKE_DL_LIBS})

# Libreria ImGui
add_library(imgui STATIC
  "${IMGUI}/imgui.cpp"
  "${IMGUI}/imgui_draw.cpp"
  "${IMGUI}/imgui_tables.cpp"
  "${IMGUI}/imgui_widgets.cpp"
  "${IMGUI}/imgui_impl_glfw.cpp"
  "${IMGUI}/imgui_impl_opengl3.cpp"
)
target_include_directories(imgui PUBLIC "${IMGUI}" "${DEPS}/include")
target_compile_definitions(imgui PUBLIC GLFW_INCLUDE_NONE)
target_link_libraries(imgui PUBLIC glfw OpenGL::GL)

# Sorgenti condivisi (esclusi i due main_*)
file(GLOB ALL_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
list(FILTER ALL_SOURCES EXCLUDE REGEX ".*/main_.*\\.cpp$")

function(add_lab_target TARGET_NAME MAIN_FILE)
  add_executable(${TARGET_NAME} ${ALL_SOURCES} "${CMAKE_CURRENT_SOURCE_DIR}/src/${MAIN_FILE}")

  target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${DEPS}/include"
    "${IMGUI}"
  )

  target_link_libraries(${TARGET_NAME} PRIVATE
    glad
    imgui
    glfw
    ${OPENGL_LIBRARIES}
    ${GLM_TARGET}
    ${ASSIMP_TARGET}
  )

  if(APPLE)
    target_link_libraries(${TARGET_NAME} PRIVATE
      "-framework Cocoa"
      "-framework IOKit"
      "-framework CoreVideo"
    )
  endif()

  add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
      "${CMAKE_CURRENT_SOURCE_DIR}/shaders" "$<TARGET_FILE_DIR:${TARGET_NAME}>/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
      "${CMAKE_CURRENT_SOURCE_DIR}/textures" "$<TARGET_FILE_DIR:${TARGET_NAME}>/textures"
    COMMAND ${CMAKE_COMMAND} -E copy
      "$<TARGET_FILE:${TARGET_NAME}>" "${CMAKE_CURRENT_SOURCE_DIR}/${TARGET_NAME}"
  )
endfunction()

add_lab_target(Esercitazione_Geometrie "main_geometrie.cpp")
add_lab_target(Esercitazione_Neve "main_neve.cpp")
