set(CMAKE_FOLDER "${CMAKE_FOLDER}/utility")

rv3_add_test(test.utility.box utility.box box.cpp)
rv3_add_test(test.utility.concepts utility.concepts concepts.cpp)
rv3_add_test(test.utility.common_type utility.common_type common_type.cpp)
rv3_add_test(test.utility.compare utility.compare compare.cpp)
rv3_add_test(test.utility.functional utility.functional functional.cpp)
rv3_add_test(test.utility.swap utility.swap swap.cpp)
rv3_add_test(test.utility.variant utility.variant variant.cpp)
rv3_add_test(test.utility.meta utility.meta meta.cpp)

# On Windows, CMake can find clang++ even when it cannot configure Objective-C++.
# CMake first supported Objective-C++ as a language in 3.16.
if(NOT WIN32 AND CMAKE_VERSION VERSION_GREATER_EQUAL 3.16)
  include(CheckLanguage)
  check_language(OBJCXX)
  if(CMAKE_OBJCXX_COMPILER)
    enable_language(OBJCXX)
    add_library(range.v3.utility.meta-objcxx OBJECT meta-objcxx.mm)
    target_link_libraries(range.v3.utility.meta-objcxx PRIVATE range-v3::meta)
    set_target_properties(range.v3.utility.meta-objcxx PROPERTIES
                          OBJCXX_STANDARD 14 OBJCXX_STANDARD_REQUIRED YES)
  endif()
endif()

rv3_add_test(test.utility.scope_exit utility.scope_exit scope_exit.cpp)
rv3_add_test(test.utility.semiregular_box utility.semiregular_box semiregular_box.cpp)
