#pragma once

#include <doctest_config.hh>

#if defined(__linux__)
    #include <asm/unistd.h>
    #include <sys/syscall.h>
    #include <sys/mman.h>
    #include <sys/utsname.h>
    #include <sys/wait.h>
    #include <unistd.h>

    #include <cerrno>
    #include <concepts>
    #include <cstdint>
    #include <cstring>
    #include <type_traits>

    #include <pltxt2htm/sys/linux/system_call.hh>

namespace linux_sys = ::pltxt2htm::sys_linux;

static_assert(linux_sys::system_call_fails(0) == false);
static_assert(linux_sys::system_call_fails(1) == false);
static_assert(linux_sys::system_call_fails(4095) == false);
static_assert(linux_sys::system_call_fails(-1) == true);
static_assert(linux_sys::system_call_fails(-4095) == true);
static_assert(linux_sys::system_call_fails(-4096) == false);
static_assert(linux_sys::system_call_fails(0u) == false);
static_assert(linux_sys::system_call_fails(4095u) == false);
static_assert(linux_sys::system_call_fails(4096u) == false);
static_assert(linux_sys::system_call_fails(-1l) == true);
static_assert(linux_sys::system_call_fails(-4096l) == false);

namespace pltxt2htm_test::details {

struct linux_syscall_pipe_fixture {
    int pipe_fds[2]{-1, -1};

    linux_syscall_pipe_fixture() {
        REQUIRE(::pipe(pipe_fds) == 0);
    }

    ~linux_syscall_pipe_fixture() {
        if (pipe_fds[0] != -1) {
            ::close(pipe_fds[0]);
        }
        if (pipe_fds[1] != -1) {
            ::close(pipe_fds[1]);
        }
    }
};

} // namespace pltxt2htm_test::details

TEST_SUITE("linux_syscall") {
    TEST_CASE("zero and one argument syscalls") {
        CHECK(linux_sys::system_call<__NR_getpid, long>() == static_cast<long>(::getpid()));

        struct utsname uts_buffer{};
        REQUIRE(linux_sys::system_call<__NR_uname, long>(::std::addressof(uts_buffer)) == 0);
        CHECK(uts_buffer.sysname[0] != '\0');
    }

    TEST_CASE("pipe2 creates a pair of descriptors") {
        int pipe_fds[2]{-1, -1};
        REQUIRE(linux_sys::system_call<__NR_pipe2, long>(pipe_fds, 0) == 0);
        CHECK(pipe_fds[0] >= 0);
        CHECK(pipe_fds[1] >= 0);
        CHECK(pipe_fds[0] != pipe_fds[1]);
        if (pipe_fds[0] >= 0) {
            CHECK(::close(pipe_fds[0]) == 0);
        }
        if (pipe_fds[1] >= 0 && pipe_fds[1] != pipe_fds[0]) {
            CHECK(::close(pipe_fds[1]) == 0);
        }
    }

    TEST_CASE_FIXTURE(::pltxt2htm_test::details::linux_syscall_pipe_fixture, "write sends bytes to a pipe") {
        constexpr char message[]{"pltxt2htm"};
        auto written = linux_sys::system_call<__NR_write, long>(pipe_fds[1], message, sizeof(message) - 1);
        REQUIRE(written == static_cast<long>(sizeof(message) - 1));

        REQUIRE(::close(pipe_fds[1]) == 0);
        pipe_fds[1] = -1;
        char drained[sizeof(message)]{};
        auto received = ::read(pipe_fds[0], drained, sizeof(message) - 1);
        REQUIRE(received == written);
        CHECK(::std::memcmp(drained, message, sizeof(message) - 1) == 0);
    }

    TEST_CASE_FIXTURE(::pltxt2htm_test::details::linux_syscall_pipe_fixture, "read receives bytes from a pipe") {
        constexpr char message[]{"pltxt2htm"};
        auto written = ::write(pipe_fds[1], message, sizeof(message) - 1);
        REQUIRE(written == static_cast<long>(sizeof(message) - 1));

        char drained[16]{};
        auto received = linux_sys::system_call<__NR_read, long>(pipe_fds[0], drained, sizeof(drained));
        REQUIRE(received == written);
        CHECK(::std::memcmp(drained, message, sizeof(message) - 1) == 0);
    }

    TEST_CASE_FIXTURE(::pltxt2htm_test::details::linux_syscall_pipe_fixture, "close rejects an already closed descriptor") {
        auto closed_fd = pipe_fds[0];
        REQUIRE(linux_sys::system_call<__NR_close, long>(closed_fd) == 0);
        pipe_fds[0] = -1;

        auto second_close = linux_sys::system_call<__NR_close, long>(closed_fd);
        CHECK(linux_sys::system_call_fails(second_close));
        CHECK(second_close == -EBADF);
    }

    TEST_CASE("close rejects a negative descriptor") {
        CHECK(linux_sys::system_call<__NR_close, long>(-1) == -EBADF);
    }

    TEST_CASE("read rejects a negative descriptor") {
        char buffer[16]{};
        CHECK(linux_sys::system_call<__NR_read, long>(-2, buffer, sizeof(buffer)) == -EBADF);
    }

    // Only exercise __NR_mmap on targets with the modern six-register signature.
    #if defined(__x86_64__) || defined(__aarch64__) || (defined(__riscv) && (__SIZEOF_SIZE_T__ == 8)) || \
        (defined(__loongarch__) && (__SIZEOF_SIZE_T__ == 8))
    TEST_CASE("six argument syscalls") {
        auto mapping =
            linux_sys::system_call<__NR_mmap, long>(nullptr, 4096, PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        REQUIRE_FALSE(linux_sys::system_call_fails(mapping));
        CHECK(linux_sys::system_call<__NR_munmap, long>(mapping, 4096) == 0);
    }
    #endif

    TEST_CASE("fast_exit leaves with the given code") {
        // fast_exit() is a [[noreturn]] raw __NR_exit_group; the child must leave with the given code.
        auto child_pid = ::fork();
        if (child_pid == 0) {
            linux_sys::fast_exit(42);
        }
        REQUIRE(child_pid != -1);

        int wait_status{};
        REQUIRE(::waitpid(child_pid, ::std::addressof(wait_status), 0) == child_pid);
        REQUIRE(WIFEXITED(wait_status));
        CHECK(WEXITSTATUS(wait_status) == 42);
    }
}

#else

TEST_CASE("Linux syscalls require __linux__" * doctest::test_suite("linux_syscall") * doctest::skip()) {
}

#endif
