#pragma once

/* ffmpeg 6 (host tests) and ffmpeg 4.4 (the image) share send/receive.
 * Channel layout is the part that moved. Callers that only write fields
 * stay free of libavutil; the helpers below are for the avcodec pieces.
 */

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavutil/channel_layout.h>
}

#if LIBAVCODEC_VERSION_MAJOR >= 59
typedef const AVCodec RenkuCodec;
#define RENKU_NEW_CHANNEL_LAYOUT 1
inline int renku_frame_channels(const AVFrame* frame)
{
	return frame->ch_layout.nb_channels;
}
inline int renku_ctx_channels(const AVCodecContext* ctx)
{
	return ctx->ch_layout.nb_channels;
}
inline void renku_set_ctx_channels(AVCodecContext* ctx, int channels)
{
	av_channel_layout_default(&ctx->ch_layout, channels);
}
#else
typedef AVCodec RenkuCodec;
inline int renku_frame_channels(const AVFrame* frame)
{
	return frame->channels;
}
inline int renku_ctx_channels(const AVCodecContext* ctx)
{
	return ctx->channels;
}
inline void renku_set_ctx_channels(AVCodecContext* ctx, int channels)
{
	ctx->channels = channels;
	ctx->channel_layout = av_get_default_channel_layout(channels);
}
#endif

/* The sample format the encoder takes first. FFmpeg 7.1 (libavcodec
 * 61.13) deprecates AVCodec::sample_fmts for avcodec_get_supported_config.
 */
inline AVSampleFormat renku_encoder_sample_fmt(const AVCodecContext* ctx,
	RenkuCodec* codec, AVSampleFormat fallback)
{
#if LIBAVCODEC_VERSION_INT >= AV_VERSION_INT(61, 13, 100)
	const void* fmts = NULL;
	int n = 0;
	if (avcodec_get_supported_config(ctx, codec,
			AV_CODEC_CONFIG_SAMPLE_FORMAT, 0, &fmts, &n) >= 0
		&& fmts != NULL && n > 0)
		return static_cast<const AVSampleFormat*>(fmts)[0];
	return fallback;
#else
	(void)ctx;
	return codec->sample_fmts != NULL ? codec->sample_fmts[0] : fallback;
#endif
}
