FROM debian:trixie-slim

# Match the dedicated cxxmodule-clang Pixi environment's Clang >= 23 minimum.
# Clang 21/22 crash (exit 139) building this C++ module example: reading the
# pltxt2htm module PCM reports "declaration ID out-of-range for AST file" and the
# frontend segfaults in SourceLocExpr::EvaluateInContext while constant-evaluating
# the function-local static constexpr Dragonbox cache in to_shortest_decimal.
# Fixed in Clang 23. Debian trixie ships only Clang 22 and no standalone Clang
# image provides 23, so install Clang 23 from apt.llvm.org.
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
