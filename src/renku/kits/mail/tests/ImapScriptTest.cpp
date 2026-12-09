#include "Response.h"

#include <DataIO.h>

#include <string.h>

#include <gtest/gtest.h>

namespace {

void
parse(const char* text, IMAP::Response& response)
{
	BMemoryIO stream(text, strlen(text));
	try {
		response.Parse(stream, NULL);
	} catch (const IMAP::ParseException& error) {
		FAIL() << error.Message();
	} catch (const IMAP::StreamException& error) {
		FAIL() << "stream status " << error.Status();
	}
}

}  // namespace


// Scripted server bytes. No socket and no network: the IMAP add-on's parser
// reads them from memory.

TEST(MAIL_Imap, GreetingAndCapability)
{
	IMAP::Response response;
	parse("* OK [CAPABILITY IMAP4rev1 LITERAL+ AUTH=PLAIN] ready\r\n",
		response);
	EXPECT_TRUE(response.IsUntagged());
	EXPECT_TRUE(response.EqualsAt(0, "OK"));
	ASSERT_TRUE(response.IsListAt(1, '['));
	IMAP::ArgumentList& list = response.ListAt(1);
	EXPECT_TRUE(list.EqualsAt(0, "CAPABILITY"));
	EXPECT_TRUE(list.Contains("IMAP4rev1"));
	EXPECT_TRUE(list.Contains("AUTH=PLAIN"));
}


TEST(MAIL_Imap, TaggedLoginOk)
{
	IMAP::Response response;
	parse("A12 OK LOGIN completed\r\n", response);
	EXPECT_FALSE(response.IsUntagged());
	EXPECT_EQ(response.Tag(), 12u);
	EXPECT_TRUE(response.EqualsAt(0, "OK"));
	EXPECT_TRUE(response.EqualsAt(1, "LOGIN"));
}


TEST(MAIL_Imap, QuotedListAndModifiedUtf7)
{
	IMAP::Response response;
	parse("* LIST () \"/\" \"Caf&AOk-\"\r\n", response);
	EXPECT_TRUE(response.IsCommand("LIST"));
	ASSERT_TRUE(response.IsListAt(1, '('));
	EXPECT_EQ(response.ListAt(1).CountItems(), 0);
	EXPECT_TRUE(response.EqualsAt(2, "/"));
	EXPECT_TRUE(response.EqualsAt(3, "Caf&AOk-"));

	IMAP::RFC3501Encoding encoding;
	BString decoded = encoding.Decode("Caf&AOk-");
	EXPECT_EQ(std::string(decoded.String()), "Caf\xc3\xa9");
	BString encoded = encoding.Encode("Caf\xc3\xa9");
	EXPECT_EQ(std::string(encoding.Decode(encoded).String()), "Caf\xc3\xa9");
}


TEST(MAIL_Imap, FetchNumbers)
{
	IMAP::Response response;
	parse("* 3 FETCH (UID 42 FLAGS (\\Seen))\r\n", response);
	EXPECT_TRUE(response.IsNumberAt(0));
	EXPECT_EQ(response.NumberAt(0), 3u);
	EXPECT_TRUE(response.EqualsAt(1, "FETCH"));
	ASSERT_TRUE(response.IsListAt(2, '('));
	IMAP::ArgumentList& items = response.ListAt(2);
	EXPECT_TRUE(items.EqualsAt(0, "UID"));
	EXPECT_EQ(items.NumberAt(1), 42u);
	ASSERT_TRUE(items.IsListAt(3, '('));
	EXPECT_TRUE(items.ListAt(3).EqualsAt(0, "\\Seen"));
}
