#if !defined(_WIN32) && __has_include(<unistd.h>) && __has_include(<sys/wait.h>)

    #include <unistd.h>
    #include <sys/wait.h>

    #include <cstdio>

    #include <pltxt2htm/details/panic.hh>
    #include <precompile.hh>

namespace {

void test_panic_basic() noexcept {
    int pipe_fds[2]{};
    if (::pipe(pipe_fds) == -1) [[unlikely]] {
        ::std::fprintf(stderr, "pipe() failed\n");
        ::pltxt2htm::details::trap();
    }

    auto pid = ::fork();
    if (pid == -1) [[unlikely]] {
        ::std::fprintf(stderr, "fork() failed\n");
        ::pltxt2htm::details::trap();
    }
    else if (pid == 0) {
        ::close(pipe_fds[0]);
        ::dup2(pipe_fds[1], STDERR_FILENO);
        ::close(pipe_fds[1]);

        ::pltxt2htm::details::panic<::pltxt2htm::details::U8LiteralString{u8"test_expression"},
                                    ::pltxt2htm::details::U8LiteralString{u8"test_file.cc"}, 42, 7,
                                    ::pltxt2htm::details::U8LiteralString{u8"test message"}>();
    }

    ::close(pipe_fds[1]);

    char8_t buffer[4096]{};
    char8_t discarded[4096]{};
    ::std::size_t total_read{};
    // Drain before waiting: a native trace may exceed the pipe capacity. Keep
    // the diagnostic prefix and discard any remaining output until EOF.
    while (true) {
        auto const available = sizeof(buffer) - 1 - total_read;
        auto* const destination = available == 0 ? discarded : buffer + total_read;
        auto const count = available == 0 ? sizeof(discarded) : available;
        auto const n = ::read(pipe_fds[0], destination, count);
        if (n <= 0) {
            break;
        }
        if (available != 0) {
            total_read += static_cast<::std::size_t>(n);
        }
    }
    ::close(pipe_fds[0]);

    int wait_status{};
    ::waitpid(pid, ::std::addressof(wait_status), 0);

    pltxt2htm_test_assert_true(WIFSIGNALED(wait_status));
    pltxt2htm_test_assert_true(total_read > 0);

    constexpr auto expected_ls = ::pltxt2htm::details::concat(
        ::pltxt2htm::details::U8LiteralString{u8"Program panicked because "},
        ::pltxt2htm::details::U8LiteralString{u8"test_expression"},
        ::pltxt2htm::details::U8LiteralString{
            u8", please file a bug at \"https://github.com/SekaiArendelle/pltxt2htm/issues\" and attach the "
            u8"crash info along with the source text\n* in file: "},
        ::pltxt2htm::details::U8LiteralString{u8"test_file.cc"},
        ::pltxt2htm::details::U8LiteralString{u8"\n"
                                              "* in line: "},
        ::pltxt2htm::details::uint_to_literal_string<42>(),
        ::pltxt2htm::details::U8LiteralString{u8"\n"
                                              "* in column: "},
        ::pltxt2htm::details::uint_to_literal_string<7>(),
        ::pltxt2htm::details::U8LiteralString{u8"\n"
                                              "* with message: \""},
        ::pltxt2htm::details::U8LiteralString{u8"test message"}, ::pltxt2htm::details::U8LiteralString{u8"\"\n"});
    auto output = ::pltxt2htm::container::U8StringView{buffer, total_read};
    auto expected = ::pltxt2htm::container::U8StringView{expected_ls.cdata(), expected_ls.size()};
    // A native stack trace, when the platform provides one, is appended after the fixed
    // diagnostic and depends on the runtime environment, so only compare its prefix.
    pltxt2htm_test_assert_true(output.size() >= expected.size());
    pltxt2htm_test_assert_true(output.subview(0, expected.size()) == expected);
    #if defined(__APPLE__) && defined(__MACH__)
    // macOS panic diagnostics use the native backend after the fixed prefix.
    pltxt2htm_test_assert_true(output.subview(expected.size()).starts_with(u8"* stack trace:\n[0] "));
    #endif
}

} // namespace

int main() noexcept {
    test_panic_basic();
    return 0;
}

#else

    #warning "Skipping test_panic.cc because the platform does not support fork and pipe"

int main() noexcept {
    return 0;
}

#endif
