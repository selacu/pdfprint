cmake_minimum_required(VERSION 3.10)
project(PDFParser)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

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

if(MSVC)
    target_compile_options(pdfparser PRIVATE /W3)
else()
    target_compile_options(pdfparser PRIVATE -Wall -Wextra)
endif()
