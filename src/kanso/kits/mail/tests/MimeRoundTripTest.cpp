#include <DataIO.h>
#include <MailAttachment.h>
#include <MailMessage.h>
#include <Message.h>
#include <mail_encoding.h>

#include "mail_crypt.h"

#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include <gtest/gtest.h>

namespace {

std::string
load_fixture(const char* name)
{
	std::string path = std::string(MAIL_FIXTURE_DIR) + "/" + name;
	FILE* file = fopen(path.c_str(), "rb");
	EXPECT_NE(file, nullptr) << path;
	if (file == NULL)
		return std::string();
	std::string bytes;
	char buf[1024];
	size_t n;
	while ((n = fread(buf, 1, sizeof(buf), file)) > 0)
		bytes.append(buf, n);
	fclose(file);
	return bytes;
}


BEmailMessage*
parse_fixture(const char* name)
{
	std::string bytes = load_fixture(name);
	if (bytes.empty())
		return NULL;
	// parseNow copies the body. The stream can go away with this function.
	BMemoryIO io(bytes.data(), bytes.size());
	BEmailMessage* message = new BEmailMessage();
	status_t status = message->SetToRFC822(&io, bytes.size(), true);
	EXPECT_EQ(status, B_OK) << name;
	if (status != B_OK) {
		delete message;
		return NULL;
	}
	return message;
}

}  // namespace


TEST(MAIL_Mime, Base64AndQuotedPrintableRoundTrip)
{
	const char* text = "Caf\xc3\xa9 \tline";
	char encoded[128];
	char decoded[128];

	ssize_t n = encode(base64, encoded, text, (off_t)strlen(text), 0);
	ASSERT_GT(n, 0);
	ssize_t back = decode(base64, decoded, encoded, n, 0);
	ASSERT_EQ(back, (ssize_t)strlen(text));
	EXPECT_EQ(std::string(decoded, back), text);

	n = encode(quoted_printable, encoded, text, (off_t)strlen(text), 0);
	ASSERT_GT(n, 0);
	back = decode(quoted_printable, decoded, encoded, n, 0);
	ASSERT_EQ(back, (ssize_t)strlen(text));
	EXPECT_EQ(std::string(decoded, back), text);

	// Header Q encoding writes a space as '_'. The decoder maps that back
	// only when underscore_is_space is set. A tab is also a space there.
	const char* header = "Caf\xc3\xa9 time";
	n = encode(quoted_printable, encoded, header, (off_t)strlen(header), 1);
	ASSERT_GT(n, 0);
	back = decode(quoted_printable, decoded, encoded, n, 1);
	ASSERT_EQ(back, (ssize_t)strlen(header));
	EXPECT_EQ(std::string(decoded, back), header);
}


TEST(MAIL_Mime, SimpleTextFixture)
{
	BEmailMessage* message = parse_fixture("simple-text.eml");
	ASSERT_NE(message, nullptr);
	EXPECT_STREQ(message->Subject(), "Hello");
	ASSERT_NE(message->From(), nullptr);
	EXPECT_NE(strstr(message->From(), "ada@example"), nullptr);
	ASSERT_NE(message->To(), nullptr);
	EXPECT_NE(strstr(message->To(), "bob@example"), nullptr);
	ASSERT_NE(message->BodyText(), nullptr);
	EXPECT_NE(strstr(message->BodyText(), "Hello from the fixture."), nullptr);
	delete message;
}


TEST(MAIL_Mime, Utf8QuotedPrintableFixture)
{
	BEmailMessage* message = parse_fixture("utf8-qp.eml");
	ASSERT_NE(message, nullptr);
	EXPECT_STREQ(message->Subject(), "Caf\xc3\xa9");
	ASSERT_NE(message->From(), nullptr);
	EXPECT_NE(strstr(message->From(), "Ada Lovelace"), nullptr);
	ASSERT_NE(message->BodyText(), nullptr);
	EXPECT_NE(strstr(message->BodyText(), "caf\xc3\xa9"), nullptr);
	delete message;
}


TEST(MAIL_Mime, MultipartBase64AttachmentFixture)
{
	BEmailMessage* message = parse_fixture("multipart-b64.eml");
	ASSERT_NE(message, nullptr);
	EXPECT_STREQ(message->Subject(), "Notes");
	ASSERT_NE(message->BodyText(), nullptr);
	EXPECT_NE(strstr(message->BodyText(), "See the note."), nullptr);

	bool found = false;
	for (int32 i = 0; i < message->CountComponents(); i++) {
		if (!message->IsComponentAttachment(i))
			continue;
		BMailAttachment* attachment = dynamic_cast<BMailAttachment*>(
			message->GetComponent(i, true));
		ASSERT_NE(attachment, nullptr);
		char name[256];
		ASSERT_EQ(attachment->FileName(name), B_OK);
		EXPECT_STREQ(name, "note.txt");
		BMallocIO decoded;
		ASSERT_EQ(attachment->GetDecodedData(&decoded), B_OK);
		std::string bytes(static_cast<const char*>(decoded.Buffer()),
			(size_t)decoded.BufferLength());
		EXPECT_NE(bytes.find("Hello attachment"), std::string::npos);
		found = true;
	}
	EXPECT_TRUE(found);
	delete message;
}


TEST(MAIL_Mime, ComposeRoundTrip)
{
	BEmailMessage message;
	message.SetFrom("Ada Lovelace <ada@example>");
	message.SetTo("Bob <bob@example>");
	message.SetSubject("Caf\xc3\xa9", B_MAIL_UTF8_CONVERSION, quoted_printable);
	message.SetBodyTextTo("A caf\xc3\xa9, please.\n");

	const char note[] = "Hello attachment";
	BSimpleMailAttachment* attachment = new BSimpleMailAttachment(
		note, sizeof(note) - 1, base64);
	attachment->SetFileName("note.txt");
	ASSERT_EQ(message.AddComponent(attachment), B_OK);

	BMallocIO rendered;
	ASSERT_EQ(message.RenderToRFC822(&rendered), B_OK);
	ASSERT_GT(rendered.BufferLength(), (ssize_t)0);

	BMemoryIO again(rendered.Buffer(), (size_t)rendered.BufferLength());
	BEmailMessage parsed;
	ASSERT_EQ(parsed.SetToRFC822(&again, (size_t)rendered.BufferLength(), true),
		B_OK);
	EXPECT_STREQ(parsed.Subject(), "Caf\xc3\xa9");
	ASSERT_NE(parsed.BodyText(), nullptr);
	EXPECT_NE(strstr(parsed.BodyText(), "caf\xc3\xa9"), nullptr);

	bool found = false;
	for (int32 i = 0; i < parsed.CountComponents(); i++) {
		if (!parsed.IsComponentAttachment(i))
			continue;
		BMailAttachment* part = dynamic_cast<BMailAttachment*>(
			parsed.GetComponent(i, true));
		ASSERT_NE(part, nullptr);
		BMallocIO decoded;
		ASSERT_EQ(part->GetDecodedData(&decoded), B_OK);
		std::string bytes(static_cast<const char*>(decoded.Buffer()),
			(size_t)decoded.BufferLength());
		EXPECT_NE(bytes.find("Hello attachment"), std::string::npos);
		found = true;
	}
	EXPECT_TRUE(found);
}


TEST(MAIL_Crypt, XorRoundTripIsNotPlaintext)
{
	const char* password = "secret-mail";
	BMessage settings;
	ASSERT_TRUE(set_passwd(&settings, "passwd", password));

	const void* stored = NULL;
	ssize_t length = 0;
	ASSERT_EQ(settings.FindData("passwd", B_RAW_TYPE, &stored, &length), B_OK);
	ASSERT_GT(length, (ssize_t)0);
	EXPECT_NE(std::string(static_cast<const char*>(stored),
		(size_t)strlen(password)), std::string(password));

	char* back = get_passwd(&settings, "passwd");
	ASSERT_NE(back, nullptr);
	EXPECT_STREQ(back, password);
	delete[] back;

	// The key is a fixed 32-byte string. A second pass restores the bytes.
	char once[8];
	char twice[8];
	passwd_crypt((char*)"abcdefg", once, 7);
	passwd_crypt(once, twice, 7);
	EXPECT_EQ(std::string(twice, 7), "abcdefg");
	EXPECT_NE(std::string(once, 7), "abcdefg");
}
