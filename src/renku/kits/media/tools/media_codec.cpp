// One playback decoder. Reads a file, decodes one audio stream, resamples
// to the device rate, and publishes int16 periods on a connection ring.
// The ring fds are inherited. This process does not open a device.
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "ConnectionRing.h"

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/channel_layout.h>
#include <libavutil/error.h>
#include <libavutil/samplefmt.h>
#include <libswresample/swresample.h>
}

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <vector>

namespace {

struct Decoder {
	AVFormatContext*	fmt;
	AVCodecContext*		codec;
	SwrContext*			swr;
	AVPacket*			packet;
	AVFrame*			frame;
	int					stream;
};

void
decoder_init(Decoder* decoder)
{
	decoder->fmt = nullptr;
	decoder->codec = nullptr;
	decoder->swr = nullptr;
	decoder->packet = nullptr;
	decoder->frame = nullptr;
	decoder->stream = -1;
}

void
decoder_close(Decoder* decoder)
{
	swr_free(&decoder->swr);
	av_frame_free(&decoder->frame);
	av_packet_free(&decoder->packet);
	avcodec_free_context(&decoder->codec);
	avformat_close_input(&decoder->fmt);
}

const char*
av_text(int err)
{
	static char text[AV_ERROR_MAX_STRING_SIZE];
	av_strerror(err, text, sizeof(text));
	return text;
}

status_t
decoder_open(Decoder* decoder, const char* path, int rate, int channels)
{
	decoder_init(decoder);
	int err = avformat_open_input(&decoder->fmt, path, nullptr, nullptr);
	if (err < 0) {
		fprintf(stderr, "open %s: %s\n", path, av_text(err));
		return B_ERROR;
	}
	err = avformat_find_stream_info(decoder->fmt, nullptr);
	if (err < 0) {
		fprintf(stderr, "stream info: %s\n", av_text(err));
		return B_ERROR;
	}

#if LIBAVCODEC_VERSION_MAJOR >= 59
	const AVCodec* codec = nullptr;
#else
	AVCodec* codec = nullptr;
#endif
	decoder->stream = av_find_best_stream(decoder->fmt, AVMEDIA_TYPE_AUDIO,
		-1, -1, &codec, 0);
	if (decoder->stream < 0 || codec == nullptr) {
		fprintf(stderr, "no audio stream in %s\n", path);
		return B_ERROR;
	}

	decoder->codec = avcodec_alloc_context3(codec);
	if (decoder->codec == nullptr)
		return B_NO_MEMORY;
	AVStream* stream = decoder->fmt->streams[decoder->stream];
	err = avcodec_parameters_to_context(decoder->codec, stream->codecpar);
	if (err < 0) {
		fprintf(stderr, "parameters: %s\n", av_text(err));
		return B_ERROR;
	}
	err = avcodec_open2(decoder->codec, codec, nullptr);
	if (err < 0) {
		fprintf(stderr, "decoder: %s\n", av_text(err));
		return B_ERROR;
	}
#if LIBAVCODEC_VERSION_MAJOR >= 59
	if (decoder->codec->ch_layout.nb_channels <= 0)
		av_channel_layout_default(&decoder->codec->ch_layout, channels);

	AVChannelLayout outLayout;
	av_channel_layout_default(&outLayout, channels);
	err = swr_alloc_set_opts2(&decoder->swr, &outLayout, AV_SAMPLE_FMT_S16,
		rate, &decoder->codec->ch_layout, decoder->codec->sample_fmt,
		decoder->codec->sample_rate, 0, nullptr);
	av_channel_layout_uninit(&outLayout);
#else
	if (decoder->codec->channels <= 0) {
		decoder->codec->channels = channels;
		decoder->codec->channel_layout =
			av_get_default_channel_layout(channels);
	}
	decoder->swr = swr_alloc_set_opts(nullptr,
		av_get_default_channel_layout(channels), AV_SAMPLE_FMT_S16, rate,
		decoder->codec->channel_layout, decoder->codec->sample_fmt,
		decoder->codec->sample_rate, 0, nullptr);
	err = decoder->swr == nullptr ? AVERROR(ENOMEM) : 0;
#endif
	if (err < 0 || decoder->swr == nullptr || swr_init(decoder->swr) < 0) {
		fprintf(stderr, "resample: %s\n", err < 0 ? av_text(err) : "init");
		return B_ERROR;
	}

	decoder->packet = av_packet_alloc();
	decoder->frame = av_frame_alloc();
	if (decoder->packet == nullptr || decoder->frame == nullptr)
		return B_NO_MEMORY;
	return B_OK;
}

int
convert_into(SwrContext* swr, AVFrame* frame, std::vector<int16_t>* pending,
	int channels)
{
	int inSamples = frame != nullptr ? frame->nb_samples : 0;
	int outCount = swr_get_out_samples(swr, inSamples);
	if (outCount < 32)
		outCount = 32;
	std::vector<int16_t> chunk(static_cast<size_t>(outCount) * channels);
	uint8_t* planes[1] = { reinterpret_cast<uint8_t*>(chunk.data()) };
	const uint8_t** input = nullptr;
	if (frame != nullptr)
		input = const_cast<const uint8_t**>(frame->extended_data);
	int got = swr_convert(swr, planes, outCount, input, inSamples);
	if (got < 0)
		return got;
	pending->insert(pending->end(), chunk.begin(),
		chunk.begin() + static_cast<size_t>(got) * channels);
	return got;
}

status_t
publish_ready(renku::media::ConnectionRing* ring, std::vector<int16_t>* pending,
	uint32_t periodSamples)
{
	while (pending->size() >= periodSamples) {
		for (;;) {
			status_t error = renku::media::ring_publish(ring, pending->data(),
				periodSamples * sizeof(int16_t));
			if (error == B_WOULD_BLOCK) {
				usleep(1000);
				continue;
			}
			if (error != B_OK)
				return error;
			break;
		}
		pending->erase(pending->begin(), pending->begin() + periodSamples);
	}
	return B_OK;
}

status_t
drain_frames(Decoder* decoder, renku::media::ConnectionRing* ring,
	std::vector<int16_t>* pending, int channels, uint32_t periodSamples)
{
	for (;;) {
		int err = avcodec_receive_frame(decoder->codec, decoder->frame);
		if (err == AVERROR(EAGAIN) || err == AVERROR_EOF)
			return B_OK;
		if (err < 0) {
			fprintf(stderr, "decode: %s\n", av_text(err));
			return B_ERROR;
		}
		if (convert_into(decoder->swr, decoder->frame, pending, channels) < 0) {
			fprintf(stderr, "resample convert failed\n");
			return B_ERROR;
		}
		av_frame_unref(decoder->frame);
		status_t error = publish_ready(ring, pending, periodSamples);
		if (error != B_OK)
			return error;
	}
}

}  // namespace

int
main(int argc, char** argv)
{
	if (argc != 7) {
		fprintf(stderr,
			"usage: media_codec MEMFD EVENTFD RATE CHANNELS FRAMES FILE\n");
		return 2;
	}
	int memfd = atoi(argv[1]);
	int eventfd = atoi(argv[2]);
	int rate = atoi(argv[3]);
	int channels = atoi(argv[4]);
	int frames = atoi(argv[5]);
	const char* path = argv[6];
	if (memfd < 0 || eventfd < 0 || rate <= 0 || channels <= 0 || frames <= 0)
		return 2;

	av_log_set_level(AV_LOG_ERROR);
	renku::media::ConnectionRing ring;
	status_t error = renku::media::ring_import(memfd, eventfd, &ring);
	if (error != B_OK) {
		fprintf(stderr, "ring_import failed: %d\n", static_cast<int>(error));
		return 1;
	}

	Decoder decoder;
	error = decoder_open(&decoder, path, rate, channels);
	if (error != B_OK) {
		decoder_close(&decoder);
		renku::media::ring_close(&ring);
		return 1;
	}

	const uint32_t periodSamples = static_cast<uint32_t>(frames * channels);
	std::vector<int16_t> pending;
	while ((error = av_read_frame(decoder.fmt, decoder.packet)) >= 0) {
		if (decoder.packet->stream_index != decoder.stream) {
			av_packet_unref(decoder.packet);
			continue;
		}
		int err = avcodec_send_packet(decoder.codec, decoder.packet);
		av_packet_unref(decoder.packet);
		if (err < 0) {
			fprintf(stderr, "send packet: %s\n", av_text(err));
			error = B_ERROR;
			break;
		}
		error = drain_frames(&decoder, &ring, &pending, channels,
			periodSamples);
		if (error != B_OK)
			break;
	}
	if (error == AVERROR_EOF)
		error = B_OK;

	if (error == B_OK) {
		int err = avcodec_send_packet(decoder.codec, nullptr);
		if (err < 0 && err != AVERROR_EOF) {
			fprintf(stderr, "flush: %s\n", av_text(err));
			error = B_ERROR;
		} else {
			error = drain_frames(&decoder, &ring, &pending, channels,
				periodSamples);
		}
	}
	if (error == B_OK) {
		while (error == B_OK
			&& convert_into(decoder.swr, nullptr, &pending, channels) > 0)
			error = publish_ready(&ring, &pending, periodSamples);
	}

	decoder_close(&decoder);
	renku::media::ring_close(&ring);
	return error == B_OK ? 0 : 1;
}
