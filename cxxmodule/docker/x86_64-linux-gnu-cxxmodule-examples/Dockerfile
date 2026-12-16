FROM debian:trixie-slim

# Match the dedicated cxxmodule-clang Pixi environment's Clang >= 23 minimum.
# Install the versioned toolchain from apt.llvm.org rather than the distro default.
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates wget gnupg \
    && wget -qO /etc/apt/trusted.gpg.d/llvm.asc https://apt.llvm.org/llvm-snapshot.gpg.key \
    && echo "deb [signed-by=/etc/apt/trusted.gpg.d/llvm.asc] http://apt.llvm.org/trixie/ llvm-toolchain-trixie-23 main" \
        > /etc/apt/sources.list.d/llvm-toolchain-23.list \
    && apt-get update \
    && apt-get install -y --no-install-recommends cmake ninja-build clang-23 \
    && rm -rf /var/lib/apt/lists/*

ENV PATH="/usr/lib/llvm-23/bin:${PATH}"

WORKDIR /pltxt2htm
COPY include/ /pltxt2htm/include/
COPY cmake/ /pltxt2htm/cmake/
COPY cxxmodule/ /pltxt2htm/cxxmodule/

WORKDIR /pltxt2htm/cxxmodule

RUN cmake -S examples -B examples/build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=clang++
RUN cmake --build examples/build -v
