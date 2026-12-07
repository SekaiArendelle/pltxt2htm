#pragma once

#include "doctest_config.hh"

#include <pltxt2htm/parser.hh>

TEST_SUITE("md_rendered_code_font_size") {
    TEST_CASE("pixels-double") {
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(
                  u8"<pre><code><span style=\"font-size:12.5px;\">x</span></code></pre>") ==
              u8"<font=\"PhysicsLab-SarasaMonoSC SDF\">\n<size=25>x</size>\n</font>");
    }

    TEST_CASE("pixels-at-cap-boundary") {
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(
                  u8"<pre><code><span style=\"font-size:499999.5px;\">x</span></code></pre>") ==
              u8"<font=\"PhysicsLab-SarasaMonoSC SDF\">\n<size=999999>x</size>\n</font>");
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(
                  u8"<pre><code><span style=\"font-size:500000px;\">x</span></code></pre>") ==
              u8"<font=\"PhysicsLab-SarasaMonoSC SDF\">\n<size=1000000>x</size>\n</font>");
    }

    TEST_CASE("pixels-above-cap-saturate") {
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(
                  u8"<pre><code><span style=\"font-size:500001px;\">x</span></code></pre>") ==
              u8"<font=\"PhysicsLab-SarasaMonoSC SDF\">\n<size=1000000>x</size>\n</font>");
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(
                  u8"<pre><code><span style=\"font-size:1000000px;\">x</span></code></pre>") ==
              u8"<font=\"PhysicsLab-SarasaMonoSC SDF\">\n<size=1000000>x</size>\n</font>");
    }
}
