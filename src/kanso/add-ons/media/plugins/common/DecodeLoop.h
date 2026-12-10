#pragma once

#include <DecoderPlugin.h>

struct DecodeLoop;

DecodeLoop* decode_loop_open(int codec_id, const media_format* encoded,
	const void* extra, size_t extra_size, status_t* error);
void decode_loop_close(DecodeLoop* loop);
status_t decode_loop_negotiate(DecodeLoop* loop, media_format* decoded);
status_t decode_loop_seek(DecodeLoop* loop);
status_t decode_loop_pull(DecodeLoop* loop, Decoder* decoder, void* buffer,
	int64* frame_count, media_header* header);
