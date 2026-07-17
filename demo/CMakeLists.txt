find_package(SDL2 CONFIG REQUIRED)
find_package(OpenGL REQUIRED)

if(TARGET SDL2::SDL2)
  set(MUFORGE_SDL_TARGET SDL2::SDL2)
elseif(TARGET SDL2::SDL2-static)
  set(MUFORGE_SDL_TARGET SDL2::SDL2-static)
else()
  message(FATAL_ERROR "SDL2 target not found")
endif()

add_executable(muforge_demo
  main.c
  renderer.c
  renderer.h
  atlas.inl
)

target_link_libraries(muforge_demo
  PRIVATE
    muforge::muforge
    ${MUFORGE_SDL_TARGET}
    OpenGL::GL
)

if(TARGET SDL2::SDL2main)
  target_link_libraries(muforge_demo PRIVATE SDL2::SDL2main)
endif()

if(UNIX AND NOT APPLE)
  target_link_libraries(muforge_demo PRIVATE m)
endif()

muforge_set_warnings(muforge_demo)
muforge_enable_sanitizers(muforge_demo)