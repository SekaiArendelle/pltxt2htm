// Disable stacktrace before doctest_config.hh can include any library headers.
// Its dynamic file/line/function output would break the exact diagnostic comparison.
#ifdef PLTXT2HTM_ENABLE_STACKTRACE
    #undef PLTXT2HTM_ENABLE_STACKTRACE
#endif

// The child must reach the default trap handler, without doctest reporting the signal.
#define DOCTEST_CONFIG_NO_POSIX_SIGNALS
#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest_config.hh>

#if !defined(_WIN32) && __has_include(<unistd.h>) && __has_include(<sys/wait.h>)

    #include <unistd.h>
    #include <sys/wait.h>

    #include <pltxt2htm/details/panic.hh>

TEST_CASE("panic prints the exact diagnostic and terminates" * doctest::test_suite("panic")) {
    int pipe_fds[2]{};
    REQUIRE(::pipe(pipe_fds) == 0);

    auto pid = ::fork();
    if (pid == -1) [[unlikely]] {
        ::close(pipe_fds[0]);
        ::close(pipe_fds[1]);
        REQUIRE(pid != -1);
    }
    else if (pid == 0) {
        ::close(pipe_fds[0]);
        if (::dup2(pipe_fds[1], STDERR_FILENO) == -1) {
            ::_exit(127);
        }
        ::close(pipe_fds[1]);

        ::pltxt2htm::details::panic<::pltxt2htm::details::U8LiteralString{u8"test_expression"},
                                    ::pltxt2htm::details::U8LiteralString{u8"test_file.cc"}, 42, 7,
                                    ::pltxt2htm::details::U8LiteralString{u8"test message"}>();
    }

    ::close(pipe_fds[1]);

    int wait_status{};
    auto const waited = ::waitpid(pid, ::std::addressof(wait_status), 0);

    CHECK(waited == pid);
    CHECK(WIFSIGNALED(wait_status));

    char8_t buffer[4096]{};
    ::std::size_t total_read{};
    while (total_read < sizeof(buffer) - 1) {
        auto n = ::read(pipe_fds[0], buffer + total_read, sizeof(buffer) - 1 - total_read);
        if (n <= 0) {
            break;
        }
        total_read += static_cast<::std::size_t>(n);
    }
    ::close(pipe_fds[0]);

    REQUIRE(total_read > 0);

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
        ::pltxt2htm::details::U8LiteralString{u8"test message"}, ::pltxt2htm::details::U8LiteralString{u8"\"\n\0"});
    auto output = ::pltxt2htm::container::U8StringView{buffer, total_read};
    auto expected = ::pltxt2htm::container::U8StringView{expected_ls.cdata(), expected_ls.size()};
    CHECK(output == expected);
}

#else

TEST_CASE("panic death test requires fork and pipe" * doctest::test_suite("panic") * doctest::skip()) {
}

#endif

int main(int argc, char** argv) {
    doctest::Context context;
    context.applyCommandLine(argc, argv);
    return context.run();
}
