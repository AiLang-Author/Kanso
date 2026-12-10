#include <MediaFile.h>
#include <MediaFormats.h>
#include <MediaTrack.h>
#include <File.h>

#include <stdio.h>
#include <string.h>

#include <vector>

/* In-process file convert. Kanso's MediaConverter window is a separate
 * port; this program writes one input to an Ogg Vorbis file.
 */

namespace {

status_t convert(const char* input_path, const char* output_path)
{
	BFile input(input_path, B_READ_ONLY);
	status_t status = input.InitCheck();
	if (status != B_OK)
		return status;
	BMediaFile source(&input);
	status = source.InitCheck();
	if (status != B_OK)
		return status;

	BMediaTrack* source_track = NULL;
	for (int32 i = 0; i < source.CountTracks(); i++) {
		BMediaTrack* track = source.TrackAt(i);
		media_format encoded;
		if (track != NULL && track->EncodedFormat(&encoded) == B_OK
			&& encoded.type == B_MEDIA_ENCODED_AUDIO) {
			source_track = track;
			break;
		}
		source.ReleaseTrack(track);
	}
	if (source_track == NULL)
		return B_MEDIA_NO_HANDLER;

	media_format decoded;
	decoded.type = B_MEDIA_RAW_AUDIO;
	decoded.u.raw_audio.format = media_raw_audio_format::B_AUDIO_SHORT;
	status = source_track->DecodedFormat(&decoded);
	if (status != B_OK)
		return status;

	media_file_format ogg;
	memset(&ogg, 0, sizeof(ogg));
	bool found = false;
	int32 cookie = 0;
	media_file_format format;
	while (get_next_file_format(&cookie, &format) == B_OK) {
		if (strcmp(format.short_name, "ogg") == 0) {
			ogg = format;
			found = true;
			break;
		}
	}
	if (!found)
		return B_MEDIA_NO_HANDLER;

	media_format encoded;
	media_codec_info codec;
	int32 encoder = 0;
	status = get_next_encoder(&encoder, &ogg, &decoded, &encoded, &codec);
	if (status != B_OK)
		return status;

	BFile output(output_path, B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	status = output.InitCheck();
	if (status != B_OK)
		return status;
	BMediaFile dest(&output, &ogg);
	status = dest.InitCheck();
	if (status != B_OK)
		return status;
	BMediaTrack* dest_track = dest.CreateTrack(&decoded, &codec);
	if (dest_track == NULL || dest_track->InitCheck() != B_OK)
		return B_ERROR;
	status = dest.CommitHeader();
	if (status != B_OK)
		return status;

	int channels = decoded.u.raw_audio.channel_count;
	if (channels < 1)
		channels = 1;
	std::vector<int16_t> chunk(static_cast<size_t>(1024) * channels);
	for (;;) {
		int64 count = 1024;
		media_header header;
		status = source_track->ReadFrames(chunk.data(), &count, &header);
		if (status != B_OK)
			break;
		status = dest_track->WriteFrames(chunk.data(), count);
		if (status != B_OK)
			return status;
	}
	int64 none = 0;
	media_encode_info flush;
	status = dest_track->WriteFrames(NULL, none, &flush);
	if (status != B_OK)
		return status;
	return dest.CloseFile();
}

}

int main(int argc, char** argv)
{
	if (argc != 3) {
		fprintf(stderr, "usage: MediaConverter input output.ogg\n");
		return 2;
	}
	status_t status = convert(argv[1], argv[2]);
	if (status != B_OK) {
		fprintf(stderr, "MediaConverter: %s\n", strerror(status));
		return 1;
	}
	return 0;
}
