########################################################################################
##	MIT License
########################################################################################
##	Copyright (c) 2012-2020 University of Bremen, Germany. 
##  	Copyright (c) 2015-2020 DFKI GmbH Bremen, Germany.
##  	Copyright (c) 2020 Johannes Kepler University Linz, Austria.
##
##	Permission is hereby granted, free of charge, to any person obtaining a copy
##	of this software and associated documentation files (the "Software"), to deal
##	in the Software without restriction, including without limitation the rights
##	to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
##	copies of the Software, and to permit persons to whom the Software is
##	furnished to do so, subject to the following conditions:
##
##	The above copyright notice and this permission notice shall be included in all
##	copies or substantial portions of the Software.
##
##	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
##	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
##	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
##	AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
##	LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
##	OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
##	SOFTWARE.
##########################################################################################

if ( NOT CRAVE_TIMEOUT )
  set(CRAVE_TIMEOUT 60)
endif()
include_directories (../src)
add_compile_definitions(CRAVE_ENABLE_LEGACY_CHECK_MACRO)

find_program(AWK awk)
if (AWK)
  message(STATUS "Use awk to search for tests")
  set(search_test_cmd ${AWK} -f search_tests.awk)
else()
  find_program(PYTHON python)
  if(PYTHON)
    message(STATUS "Use python to search for tests")
    set(search_test_cmd ${PYTHON} search_tests.py)
  endif()
endif()

if (NOT search_test_cmd)
  message(FATAL_ERROR "Cannot search for tests, either awk or python is required!")
endif()

if (CRAVE_ENABLE_EXPERIMENTAL AND TARGET UVM::uvm-systemc AND TARGET SystemC::systemc)
  add_executable(crave2uvm_test uvm/test_crave2uvm.cpp)
  target_include_directories(crave2uvm_test PRIVATE ${CMAKE_SOURCE_DIR}/src/include ${Boost_INCLUDE_DIRS})
  target_link_libraries(crave2uvm_test PRIVATE ${PROJECT_NAME}_systemc UVM::uvm-systemc)
  add_test(NAME crave2uvm_test COMMAND crave2uvm_test)
  set_tests_properties(crave2uvm_test PROPERTIES TIMEOUT ${CRAVE_TIMEOUT})
endif()

function (add_all_tests prog cfile)
  execute_process( COMMAND
    ${search_test_cmd} ${cfile}
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    OUTPUT_VARIABLE test_cases
  )
  
  string(REPLACE "\n" ";" test_cases "${test_cases}")
  foreach(test  ${test_cases})
    add_test("${prog}/${test}" ${prog} -t ${test})
    set_tests_properties ("${prog}/${test}" PROPERTIES TIMEOUT ${CRAVE_TIMEOUT})
  endforeach(test)
  
endfunction(add_all_tests)

add_library (${PROJECT_NAME}_boost_test ${STATIC_OR_SHARED} boost_test.cpp)
# boost_test.cpp compiles the header-only variant of Boost.Test, so the
# prebuilt unit_test_framework library must not be linked in addition.
link_libraries (${PROJECT_NAME}_boost_test ${PROJECT_NAME} Threads::Threads)
target_include_directories(${PROJECT_NAME}_boost_test PRIVATE ${Boost_INCLUDE_DIRS})

add_executable(solver_independent_tests core/solver_independent_tests.cpp)
add_all_tests(solver_independent_tests core/solver_independent_tests.cpp)

if (CRAVE_ENABLE_EXPERIMENTAL)
  add_executable(experimental_tests experimental/experimental_tests.cpp)
  add_all_tests(experimental_tests experimental/experimental_tests.cpp)
endif (CRAVE_ENABLE_EXPERIMENTAL)

if (CRAVE_ENABLE_EXPERIMENTAL AND TARGET SystemC::systemc)
  add_executable(experimental_SystemC experimental/test_ExperimentalSystemC.cpp)
  add_all_tests(experimental_SystemC experimental/test_ExperimentalSystemC.cpp)
  target_link_libraries(experimental_SystemC ${PROJECT_NAME}_systemc)
  if(TARGET ${PROJECT_NAME}_sc_main_stub)
    target_sources(experimental_SystemC PRIVATE $<TARGET_OBJECTS:${PROJECT_NAME}_sc_main_stub>)
  endif()
endif ()

if (CRAVE_ENABLE_EXPERIMENTAL AND TARGET SystemC::systemc AND TARGET UVM::uvm-systemc AND
    EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../src/include/crave2uvm.h")
  add_executable(crave2uvm_tests experimental/test_crave2uvm.cpp)
  add_all_tests(crave2uvm_tests experimental/test_crave2uvm.cpp)
  target_include_directories(crave2uvm_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../src/include)
  target_link_libraries(crave2uvm_tests UVM::uvm-systemc ${PROJECT_NAME}_systemc)
endif ()

if (metaSMT_USE_Boolector)
  add_executable(use_Boolector core/use_Boolector.cpp)
  add_all_tests(use_Boolector core/use_Boolector.cpp)
endif (metaSMT_USE_Boolector)

if (metaSMT_USE_CVC4)
  add_executable(use_CVC4 core/use_CVC4.cpp)
  add_all_tests(use_CVC4 core/use_CVC4.cpp)
endif (metaSMT_USE_CVC4)

if (metaSMT_USE_STP)
  add_executable(use_STP core/use_STP.cpp)
  add_all_tests(use_STP core/use_STP.cpp)
endif (metaSMT_USE_STP)

if (metaSMT_USE_SWORD)
  add_executable(use_SWORD core/use_SWORD.cpp)
  add_all_tests(use_SWORD core/use_SWORD.cpp)
endif (metaSMT_USE_SWORD)

if (metaSMT_USE_YICES2)
  add_executable(use_YICES2 core/use_Yices2.cpp)
  add_all_tests(use_YICES2 core/use_Yices2.cpp)
endif (metaSMT_USE_YICES2)

if (metaSMT_USE_Z3)
  add_executable(use_Z3 core/use_Z3.cpp)
  add_all_tests(use_Z3 core/use_Z3.cpp)
endif (metaSMT_USE_Z3)

#if (metaSMT_USE_CUDD)
#  add_executable(use_Cudd use_Cudd.cpp)
#  add_all_tests(use_Cudd use_Cudd.cpp)
#endif (metaSMT_USE_CUDD)

if(TARGET SystemC::systemc)
  add_executable (SystemC_Data core/test_SystemC_Data.cpp)
  add_all_tests( SystemC_Data core/test_SystemC_Data.cpp)
  target_link_libraries ( SystemC_Data Boost::filesystem ${PROJECT_NAME}_systemc)
  if(TARGET ${PROJECT_NAME}_sc_main_stub)
    target_sources(SystemC_Data PRIVATE $<TARGET_OBJECTS:${PROJECT_NAME}_sc_main_stub>)
  endif()
endif()

if(WITH_SYSTEMC)
  # the values generated in a SystemC process must not depend on the other processes
  add_executable (sysc_process_stability sysc/process_stability.cpp)
  target_link_libraries(sysc_process_stability ${PROJECT_NAME}_systemc)
  add_test (NAME sysc_process_stability
            COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:sysc_process_stability>
                    -P ${CMAKE_CURRENT_SOURCE_DIR}/sysc/process_stability.cmake)
  set_tests_properties (sysc_process_stability PROPERTIES TIMEOUT ${CRAVE_TIMEOUT})
endif()
