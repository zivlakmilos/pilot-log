qt_add_library(core STATIC
  Database.cpp

  DirtyProxyModel.cpp
  SearchProxyModel.cpp
)

target_link_libraries(core PRIVATE Qt6::Widgets Qt6::Sql)
target_include_directories(core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})

# Release builds keep the database in the user's data directory instead of next to the executable
target_compile_definitions(core PRIVATE $<$<CONFIG:Release,RelWithDebInfo,MinSizeRel>:PRODUCTION=1>)
