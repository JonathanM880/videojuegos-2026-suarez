add_executable(s05_matrices_camara main.cpp)
target_link_libraries(s05_matrices_camara PRIVATE mini course_sdl)
course_warnings(s05_matrices_camara)
file(COPY sprite_sheet_movimiento.bmp DESTINATION ${CMAKE_CURRENT_BINARY_DIR})