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
#include <x/testkit/suite/FakeFeed.hpp>
#include <x/testkit/Sandbox.hpp>
#include <x/app/paths/files.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <optional>

/* ------------------------------- Signed ------------------------------- */

TEST(Signed, TakesADocumentSignedByOneOfTheKeys)
{
    x::testkit::FakeFeed server;
    x::testkit::FakeFeed other;
    const x::suite::SignedDocument document{"content", server.sign("content")};

    EXPECT_TRUE(xsuite::catalog::signed_by(document, {other.publicKey(), server.publicKey()}));
}

TEST(Signed, RefusesAnotherKeyOrAChangedContent)
{
    x::testkit::FakeFeed server;
    x::testkit::FakeFeed other;
    const x::suite::SignedDocument document{"content", server.sign("content")};

    EXPECT_FALSE(xsuite::catalog::signed_by(document, {other.publicKey()}));
    EXPECT_FALSE(xsuite::catalog::signed_by(document, {""}));
    EXPECT_FALSE(xsuite::catalog::signed_by({"changed", document.signature}, {server.publicKey()}));
}

TEST(Signed, ReadsTheTwoFilesOfAFolder)
{
    x::testkit::Sandbox sandbox;
    x::testkit::FakeFeed server;
    const std::filesystem::path folder = sandbox.path("kept");

    x::app::write_file(folder / xsuite::catalog::DOCUMENT_FILE, "content");
    EXPECT_FALSE(xsuite::catalog::read_signed(folder, 100).has_value());
    x::app::write_file(folder / xsuite::catalog::SIGNATURE_FILE, server.sign("content"));

    const std::optional<x::suite::SignedDocument> document = xsuite::catalog::read_signed(folder, 100);

    ASSERT_TRUE(document.has_value());
    EXPECT_EQ(document->content, "content");
    EXPECT_THROW((void)xsuite::catalog::read_signed(folder, 3), utils::exception::IException);
}
