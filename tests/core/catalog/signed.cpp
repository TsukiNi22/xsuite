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
##  @file signed.cpp

File Description:
##  Unit tests of the signed documents
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/catalog/signed.hpp"
#include "tools/samples.hpp"
#include <x/testkit/suite/FakeFeed.hpp>
#include <gtest/gtest.h>
#include <string>

static constexpr const char* URL = "https://releases.test/document.json";

static void expect_code(const x::suite::Fetch& fetch, const std::string& key, const utils::exception::InternalCode code)
{
    try {
        (void)xsuite::catalog::fetch_signed(URL, {key}, fetch, 100);
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), code);
    }
}

/* ------------------------------- Signed ------------------------------- */

TEST(Signed, ReadsADocumentSignedByOneOfTheKeys)
{
    x::testkit::FakeFeed server;
    x::testkit::FakeFeed other;

    tests::tools::serve_signed(server, URL, "content");
    EXPECT_EQ(xsuite::catalog::fetch_signed(URL, {other.publicKey(), server.publicKey()}, server.fetch(), 100).content, "content");
}

TEST(Signed, RefusesAnotherKeyOrAChangedContent)
{
    x::testkit::FakeFeed server;
    x::testkit::FakeFeed other;

    tests::tools::serve_signed(server, URL, "content");
    expect_code(server.fetch(), other.publicKey(), utils::exception::InternalCode::Encryption);
    expect_code(server.fetch(), "", utils::exception::InternalCode::Encryption);
    server.serve(URL, "changed");
    expect_code(server.fetch(), server.publicKey(), utils::exception::InternalCode::Encryption);
}

TEST(Signed, ReportsWhatCannotBeDownloaded)
{
    x::testkit::FakeFeed server;

    expect_code(server.fetch(), server.publicKey(), utils::exception::InternalCode::Read);
    server.serve(URL, "content");
    expect_code(server.fetch(), server.publicKey(), utils::exception::InternalCode::Read);
}
