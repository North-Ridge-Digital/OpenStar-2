# Copies the toolchain DLLs an executable needs (those found in DIRS, the compiler's bin directory) next to it (POST_BUILD, see CMakeLists.txt),
# so a test or tool started without the toolchain on PATH loads instead of raising the loader's "System Error" box for a missing DLL.
# System DLLs are left where they are.
# cmake -DEXE=<exe> -DDIRS=<dir> -P copy_runtime_dlls.cmake
if(POLICY CMP0207)
    cmake_policy(SET CMP0207 NEW)
endif()
file(TO_CMAKE_PATH "${DIRS}" dirs)
string(TOLOWER "${dirs}/" prefix)
# Only names that exist in the toolchain directory are resolved (and recursed into); walking every
# System32 dependency took seconds per executable.
file(GLOB toolchain_dlls RELATIVE "${dirs}" "${dirs}/*.dll")
set(include_regexes "")
foreach(name IN LISTS toolchain_dlls)
    # DLL names use only letters, digits, "_", "-", "." and "+"
    string(TOLOWER "${name}" escaped)
    string(REPLACE "." "\\." escaped "${escaped}")
    string(REPLACE "+" "\\+" escaped "${escaped}")
    list(APPEND include_regexes "^${escaped}$")
endforeach()
file(GET_RUNTIME_DEPENDENCIES EXECUTABLES "${EXE}" RESOLVED_DEPENDENCIES_VAR deps UNRESOLVED_DEPENDENCIES_VAR unresolved
     CONFLICTING_DEPENDENCIES_PREFIX conflicts DIRECTORIES "${dirs}"
     PRE_INCLUDE_REGEXES ${include_regexes} PRE_EXCLUDE_REGEXES ".*")
get_filename_component(dest "${EXE}" DIRECTORY)
foreach(dll IN LISTS deps)
    file(TO_CMAKE_PATH "${dll}" path)
    string(TOLOWER "${path}" lower)
    string(FIND "${lower}" "${prefix}" at)
    if(NOT at EQUAL 0)
        continue()
    endif()
    get_filename_component(name "${path}" NAME)
    # parallel links copy the same DLLs: a copy that loses the race to another one is not an error
    file(COPY_FILE "${path}" "${dest}/${name}" ONLY_IF_DIFFERENT RESULT ignored)
endforeach()
