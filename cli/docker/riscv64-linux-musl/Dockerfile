FROM alpine:3.23 AS sysroot

ENV SYSROOT=/sysroots/riscv64-linux-musl
WORKDIR ${SYSROOT}

RUN wget https://dl-cdn.alpinelinux.org/alpine/v3.23/releases/riscv64/alpine-minirootfs-3.23.0-riscv64.tar.gz \
    && tar xf alpine-minirootfs-3.23.0-riscv64.tar.gz \
    && rm alpine-minirootfs-3.23.0-riscv64.tar.gz

RUN apk add --no-cache --no-scripts \
    --repository https://dl-cdn.alpinelinux.org/alpine/v3.23/main \
    --repository https://dl-cdn.alpinelinux.org/alpine/v3.23/community \
    --arch riscv64 \
    --root "${SYSROOT}" \
    linux-headers musl-dev libstdc++-dev gcc

FROM alpine:3.23 AS builder

RUN apk update && apk add --no-cache git xz clang lld cmake ninja

WORKDIR /pltxt2htm
# Copy the entire project to preserve git tracking history.
# A partial copy would distort pltxt2htm's git-tracked modification detection.
COPY ../../../ .

COPY --from=sysroot /sysroots /sysroots

WORKDIR /pltxt2htm/cli
ARG mode=debug
RUN cmake -S . -B build -G Ninja \
    -DCMAKE_BUILD_TYPE=${mode} \
    -DCMAKE_CXX_COMPILER=clang++ \
    -DCMAKE_CXX_FLAGS="-march=rv64gc -mabi=lp64d --target=riscv64-alpine-linux-musl --sysroot=/sysroots/riscv64-linux-musl" \
    -DCMAKE_EXE_LINKER_FLAGS="-fuse-ld=lld -static --target=riscv64-alpine-linux-musl --sysroot=/sysroots/riscv64-linux-musl/"
RUN cmake --build build -v
RUN cmake --install build --prefix riscv64-linux-musl-pltxt2htm-cmd-${mode}
RUN tar cJf riscv64-linux-musl-pltxt2htm-cmd-${mode}.tar.xz riscv64-linux-musl-pltxt2htm-cmd-${mode}/
