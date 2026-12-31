cmake_minimum_required(VERSION 3.21)
project(chat-server CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)       # stop if the compiler doesn't support c++20, don't fall back to an older one

add_executable(chat_server src/main.cpp src/Socket.cpp src/Client.cpp)

target_compile_options(chat_server PRIVATE -Wall -Wextra)    # show most warnings

# Optional bug detectors, turn one on with:
#   cmake -S . -B build-asan -DSANITIZE=address    (memory bugs)
#   cmake -S . -B build-tsan -DSANITIZE=thread     (thread bugs)
set(SANITIZE "" CACHE STRING "address or thread")            # empty = normal build
if(SANITIZE)                                                 # only if I asked for one
  # compiling: put the detector in the code
  #   -g                        reports show file names and line numbers
  #   -O1                       light optimization, so it isn't too slow
  #   -fno-omit-frame-pointer   clearer list of which function called which
  target_compile_options(chat_server PRIVATE
    -fsanitize=${SANITIZE} -g -O1 -fno-omit-frame-pointer)

  # linking (joining the compiled files into one program): add the detector's own library
  target_link_options(chat_server PRIVATE -fsanitize=${SANITIZE})
endif()