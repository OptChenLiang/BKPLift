add_executable(example_basic example_basic.cpp)
target_link_libraries(example_basic PRIVATE bkplift)

add_executable(example_separate example_separate.cpp)
target_link_libraries(example_separate PRIVATE bkplift)

add_executable(example_c_api example_c_api.c)
target_link_libraries(example_c_api PRIVATE bkplift)
