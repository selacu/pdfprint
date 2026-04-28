cmake_minimum_required(VERSION 3.10)

# 检测可用的编译器
if(NOT CMAKE_CXX_COMPILER)
    message(STATUS "No C++ compiler specified. Checking for available compilers...")
    
    # 检查常见的编译器
    find_program(CLANGPP clang++)
    find_program(GPP g++)
    find_program(CL cl)
    
    if(CLANGPP)
        message(STATUS "Found clang++: ${CLANGPP}")
        set(CMAKE_CXX_COMPILER "${CLANGPP}" CACHE STRING "C++ compiler" FORCE)
    elseif(GPP)
        message(STATUS "Found g++: ${GPP}")
        set(CMAKE_CXX_COMPILER "${GPP}" CACHE STRING "C++ compiler" FORCE)
    elseif(CL)
        message(STATUS "Found MSVC cl: ${CL}")
        # MSVC会自动处理
    else()
        message(FATAL_ERROR "No C++ compiler found! Please install one of the following:
        - MinGW-w64 (g++)
        - LLVM/Clang (clang++)
        - Visual Studio (MSVC)
        
        For Windows users:
        1. MinGW-w64: Download from https://www.mingw-w64.org/ or use MSYS2
        2. Visual Studio: Install Visual Studio with 'Desktop development with C++' workload
        3. Or use 'build_with_mingw.bat' or 'build_with_vs.bat' scripts if available")
    endif()
endif()

project(PDFParser)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 输出编译器信息
message(STATUS "C++ compiler: ${CMAKE_CXX_COMPILER}")
message(STATUS "C++ compiler ID: ${CMAKE_CXX_COMPILER_ID}")

set(SOURCES
    main.cpp
    pdfobjects.cpp
    pdfparser.cpp
)

set(HEADERS
    pdfobjects.h
    pdfparser.h
)

add_executable(pdfparser ${SOURCES} ${HEADERS})

# 根据编译器设置警告选项
if(CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
    target_compile_options(pdfparser PRIVATE /W3)
    # MSVC特定设置
    target_compile_definitions(pdfparser PRIVATE _CRT_SECURE_NO_WARNINGS)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(pdfparser PRIVATE -Wall -Wextra -pedantic)
    # 可选：优化设置
    # target_compile_options(pdfparser PRIVATE -O2)
endif()

# 设置输出目录
set_target_properties(pdfparser PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

message(STATUS "PDFParser build configuration complete!")
message(STATUS "Run 'cmake --build .' to compile the project")
