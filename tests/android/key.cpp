/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author TsukiNi

File Name:
##  @file key.cpp

File Description:
##  Unit tests of the constants the Android application shares with the core
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include <x/suite/update/key.hpp>
#include <gtest/gtest.h>
#include <fstream>
#include <sstream>
#include <string>

TEST(AndroidKeys, HoldsTheKeyOfTheSuite)
{
    std::ifstream file(std::string(XSUITE_SOURCE_DIR) + "/android/java/dev/tsukini/xsuite/Keys.java");
    std::ostringstream content;
    std::string literal(x::suite::UPDATE_PUBLIC_KEY);

    ASSERT_TRUE(file.is_open());
    content << file.rdbuf();
    // As written in the Java source: \n for each end of line
    for (std::size_t at = literal.find('\n'); at != std::string::npos; at = literal.find('\n', at + 2))
        literal.replace(at, 1, "\\n");
    EXPECT_NE(content.str().find("\"" + literal + "\""), std::string::npos);
}
