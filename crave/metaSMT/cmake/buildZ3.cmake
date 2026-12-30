include(ExternalProject)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(metaSMT_USE_SYSTEM_Z3 "Use pre-installed Z3 instead of building Z3 4.6.0 from source" OFF)

if(metaSMT_USE_SYSTEM_Z3)
    set(_METASMT_SYSTEM_Z3_CONFIG_DIR "")
    set(_METASMT_SYSTEM_Z3_INCLUDE_DIR "")
    set(_METASMT_SYSTEM_Z3_LIBRARY_DIR "")
    set(_METASMT_Z3_VERSION "4.8.0")

    find_package(Z3 CONFIG QUIET CONFIGS Z3Config.cmake)
    if(TARGET z3::libz3)
        if(NOT TARGET z3::z3)
            add_library(z3::z3 INTERFACE IMPORTED)
            target_link_libraries(z3::z3 INTERFACE z3::libz3)
        endif()
        set(_METASMT_SYSTEM_Z3_CONFIG_DIR "${Z3_DIR}")
        if(DEFINED Z3_VERSION_STRING AND NOT "${Z3_VERSION_STRING}" STREQUAL "")
            set(_METASMT_Z3_VERSION "${Z3_VERSION_STRING}")
        elseif(DEFINED Z3_VERSION AND NOT "${Z3_VERSION}" STREQUAL "")
            set(_METASMT_Z3_VERSION "${Z3_VERSION}")
        endif()
        message(STATUS "Use system Z3 ${_METASMT_Z3_VERSION} via Z3Config (${Z3_DIR})")
    else()
        find_package(Threads REQUIRED)
        find_path(Z3_INCLUDE_DIR NAMES z3++.h)
        find_library(Z3_LIBRARY NAMES z3 libz3)
        if(NOT Z3_INCLUDE_DIR OR NOT Z3_LIBRARY)
            message(FATAL_ERROR
                "metaSMT_USE_SYSTEM_Z3=ON but Z3 was not found. "
                "Install Z3 development files (z3++.h and libz3) or pass -DCMAKE_PREFIX_PATH / -DZ3_DIR.")
        endif()
        if(NOT TARGET z3::z3)
            add_library(z3::z3 UNKNOWN IMPORTED)
            set_target_properties(z3::z3 PROPERTIES
                IMPORTED_LOCATION "${Z3_LIBRARY}"
                INTERFACE_INCLUDE_DIRECTORIES "${Z3_INCLUDE_DIR}"
            )
            set_property(TARGET z3::z3 APPEND PROPERTY INTERFACE_LINK_LIBRARIES Threads::Threads)
        endif()
        set(_METASMT_SYSTEM_Z3_INCLUDE_DIR "${Z3_INCLUDE_DIR}")
        get_filename_component(_METASMT_SYSTEM_Z3_LIBRARY_DIR "${Z3_LIBRARY}" DIRECTORY)
        if(EXISTS "${Z3_INCLUDE_DIR}/z3_version.h")
            file(READ "${Z3_INCLUDE_DIR}/z3_version.h" _z3_ver_hdr)
            string(REGEX MATCH "#define[ \t]+Z3_MAJOR_VERSION[ \t]+([0-9]+)" _m1 "${_z3_ver_hdr}")
            set(_z3_maj "${CMAKE_MATCH_1}")
            string(REGEX MATCH "#define[ \t]+Z3_MINOR_VERSION[ \t]+([0-9]+)" _m2 "${_z3_ver_hdr}")
            set(_z3_min "${CMAKE_MATCH_1}")
            string(REGEX MATCH "#define[ \t]+Z3_BUILD_NUMBER[ \t]+([0-9]+)" _m3 "${_z3_ver_hdr}")
            set(_z3_pat "${CMAKE_MATCH_1}")
            if(NOT "${_z3_maj}" STREQUAL "" AND NOT "${_z3_min}" STREQUAL "" AND NOT "${_z3_pat}" STREQUAL "")
                set(_METASMT_Z3_VERSION "${_z3_maj}.${_z3_min}.${_z3_pat}")
            endif()
        endif()
        message(STATUS "Use system Z3 ${_METASMT_Z3_VERSION} (${Z3_LIBRARY}, ${Z3_INCLUDE_DIR})")
    endif()

    set(z3_CMAKE_CONFIG_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/z3)

    write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/z3-config-version.cmake
        VERSION ${_METASMT_Z3_VERSION}
        COMPATIBILITY AnyNewerVersion
    )

    configure_package_config_file(
        ${CMAKE_CURRENT_LIST_DIR}/z3-system-config.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/z3-config.cmake
        INSTALL_DESTINATION ${z3_CMAKE_CONFIG_DIR}
    )

    install(FILES
        ${CMAKE_CURRENT_BINARY_DIR}/z3-config.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/z3-config-version.cmake
        DESTINATION ${z3_CMAKE_CONFIG_DIR}
    )
    return()
endif()

set(install_dir ${CMAKE_INSTALL_PREFIX})
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(install_dir ${CMAKE_BINARY_DIR}/solvers/z3)
endif()

set(Z3_LIBDIR "${install_dir}/lib")
file(MAKE_DIRECTORY "${install_dir}/include")
file(MAKE_DIRECTORY "${Z3_LIBDIR}")

# check for prerequisites
find_package(Threads REQUIRED)
find_package(OpenMP)
if(OPENMP_FOUND)
  message(STATUS "Use Z3 with OpenMP")
else()
  set(Z3_OPENMP --noomp)
  message(STATUS "Use Z3 without OpenMP")
endif()

set(Z3_SOURCE_ARGS
    GIT_REPOSITORY https://github.com/Z3Prover/z3.git
    GIT_TAG z3-4.6.0
)

# Resolve local source if in offline mode
metasmt_resolve_local_source(z3 Z3_SOURCE_ARGS)

ExternalProject_Add(z3_ext
    ${Z3_SOURCE_ARGS}
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    UPDATE_COMMAND ""
    PATCH_COMMAND ${CMAKE_COMMAND} -E chdir <SOURCE_DIR> git apply -p0 ${CMAKE_CURRENT_LIST_DIR}/z3-z3-4.6.0__permutation_matrix.patch ${CMAKE_CURRENT_LIST_DIR}/z3-z3-4.6.0__lp_dependent_names.patch
    CONFIGURE_COMMAND <SOURCE_DIR>/configure --staticlib ${Z3_OPENMP} --prefix=${install_dir}
    BUILD_COMMAND make -C build -j${CRAVE_BUILD_JOBS}
    INSTALL_COMMAND make -C build install
    BUILD_IN_SOURCE 1
    BUILD_BYPRODUCTS ${Z3_LIBDIR}/libz3.a
    STEP_TARGETS download
)

# Register for export if in online mode
metasmt_register_dep_for_export(z3 z3_ext)

add_library(z3::z3 UNKNOWN IMPORTED)
set_target_properties(z3::z3 PROPERTIES
    IMPORTED_LOCATION ${Z3_LIBDIR}/libz3.a
    INTERFACE_INCLUDE_DIRECTORIES ${install_dir}/include
)
if(OPENMP_FOUND)
  set_property(TARGET z3::z3 APPEND PROPERTY INTERFACE_LINK_LIBRARIES OpenMP::OpenMP_CXX)
endif()
set_property(TARGET z3::z3 APPEND PROPERTY INTERFACE_LINK_LIBRARIES Threads::Threads)
add_dependencies(z3::z3 z3_ext)

set(z3_CMAKE_CONFIG_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/z3)
set(SOLVER_TARGET "z3::z3")
set(SOLVER_VARNAME "z3")
set(SOLVER_LIBNAME "libz3.a")
set(SOLVER_LIBDIR "lib")
set(SOLVER_INCLUDEDIR "include")
set(SOLVER_FIND_DEPS "find_dependency(Threads)")
set(SOLVER_SET_LINK_LIBS "set_property(TARGET z3::z3 APPEND PROPERTY INTERFACE_LINK_LIBRARIES Threads::Threads)")
if(OPENMP_FOUND)
  # only depend on OpenMP if Z3 has actually been built with it
  string(APPEND SOLVER_FIND_DEPS "\nfind_dependency(OpenMP)")
  string(APPEND SOLVER_SET_LINK_LIBS "\n    set_property(TARGET z3::z3 APPEND PROPERTY INTERFACE_LINK_LIBRARIES OpenMP::OpenMP_CXX)")
endif()

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/z3-config-version.cmake
    VERSION 4.6.0
    COMPATIBILITY AnyNewerVersion
)

configure_package_config_file(
    ${CMAKE_CURRENT_LIST_DIR}/solver-config.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/z3-config.cmake
    INSTALL_DESTINATION ${z3_CMAKE_CONFIG_DIR}
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/z3-config.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/z3-config-version.cmake
    DESTINATION ${z3_CMAKE_CONFIG_DIR}
)

message(STATUS "Use Z3 4.6.0 from ${install_dir}")
