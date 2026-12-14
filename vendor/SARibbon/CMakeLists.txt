qt_add_library(SARibbon STATIC
  SARibbon.cpp
)

target_link_libraries(SARibbon PUBLIC Qt6::Widgets Qt6::Svg)
target_include_directories(SARibbon SYSTEM INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
# Amalgamated build without the optional QWindowKit frameless dependency
target_compile_definitions(SARibbon PUBLIC SARIBBON_USE_3RDPARTY_FRAMELESSHELPER=0)
# Upstream code uses some deprecated Qt APIs; keep our build output clean
target_compile_options(SARibbon PRIVATE $<$<CXX_COMPILER_ID:GNU,Clang>:-Wno-deprecated-declarations>)
