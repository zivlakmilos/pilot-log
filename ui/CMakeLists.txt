qt_add_library(ui STATIC
  WBase.cpp

  WInstructors.cpp
  WAirplanes.cpp

  MainWindow.cpp
)
target_link_libraries(ui PUBLIC SARibbon PRIVATE core Qt6::Widgets Qt6::Sql)
target_include_directories(ui INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
