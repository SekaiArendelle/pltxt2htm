# Build riscv64-linux-musl pltxt2htm-cmd

## Debug mode
```sh
docker build -f cli/docker/riscv64-linux-musl/Dockerfile --build-arg mode=debug -t riscv64-linux-musl-pltxt2htm-cmd-debug .
docker run --rm riscv64-linux-musl-pltxt2htm-cmd-debug cat /pltxt2htm/cli/riscv64-linux-musl-pltxt2htm-cmd-debug.tar.xz > riscv64-linux-musl-pltxt2htm-cmd-debug.tar.xz
```

Clean up docker image
```sh
docker rmi riscv64-linux-musl-pltxt2htm-cmd-debug
```

## Release mode
```sh
docker build -f cli/docker/riscv64-linux-musl/Dockerfile --build-arg mode=release -t riscv64-linux-musl-pltxt2htm-cmd-release .
docker run --rm riscv64-linux-musl-pltxt2htm-cmd-release cat /pltxt2htm/cli/riscv64-linux-musl-pltxt2htm-cmd-release.tar.xz > riscv64-linux-musl-pltxt2htm-cmd-release.tar.xz
```

Clean up docker image
```sh
docker rmi riscv64-linux-musl-pltxt2htm-cmd-release
```
