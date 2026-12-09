#include "../common/ChunkFlag.h"
#include "../common/CodecCompat.h"
#include "../common/CodecMap.h"

#include <EncoderPlugin.h>

#include <libavutil/samplefmt.h>
#include <new>
#include <stdio.h>
#include <string.h>

#include <vector>

namespace {

RenkuCodec* find_vorbis()
{
	RenkuCodec* named = avcodec_find_encoder_by_name("libvorbis");
	if (named != NULL)
		return named;
	return avcodec_find_encoder(AV_CODEC_ID_VORBIS);
}

class VorbisEncoder : public Encoder {
public:
	VorbisEncoder()
		:
		ctx(NULL),
		frame(NULL),
		packet(NULL),
		rate(0),
		channels(0),
		in_haiku(media_raw_audio_format::B_AUDIO_SHORT),
		frame_size(0),
		variable(true),
		samples_in(0),
		quality(0.5f),
		quality_set(false)
	{
	}

	virtual ~VorbisEncoder()
	{
		if (packet != NULL)
			av_packet_free(&packet);
		if (frame != NULL)
			av_frame_free(&frame);
		if (ctx != NULL)
			avcodec_free_context(&ctx);
	}

	virtual status_t AcceptedFormat(const media_format* proposed,
		media_format* accepted)
	{
		if (proposed == NULL)
			return B_BAD_VALUE;
		if (proposed->type != 0 && proposed->type != B_MEDIA_RAW_AUDIO)
			return B_MEDIA_BAD_FORMAT;
		if (accepted == NULL)
			return B_OK;
		float rate = 0;
		uint32 channels = 0;
		uint32 sample = 0;
		if (proposed->type == B_MEDIA_RAW_AUDIO) {
			rate = proposed->u.raw_audio.frame_rate;
			channels = proposed->u.raw_audio.channel_count;
			sample = proposed->u.raw_audio.format;
		}
		accepted->type = B_MEDIA_RAW_AUDIO;
		accepted->u.raw_audio.frame_rate = rate > 0 ? rate : 48000;
		accepted->u.raw_audio.channel_count = channels > 0 ? channels : 2;
		accepted->u.raw_audio.format = sample != 0
			? sample : media_raw_audio_format::B_AUDIO_SHORT;
		accepted->u.raw_audio.byte_order = B_MEDIA_LITTLE_ENDIAN;
		return B_OK;
	}

	virtual status_t SetUp(const media_format* input)
	{
		if (input == NULL || input->type != B_MEDIA_RAW_AUDIO)
			return B_BAD_VALUE;
		rate = static_cast<int>(input->u.raw_audio.frame_rate + 0.5f);
		channels = static_cast<int>(input->u.raw_audio.channel_count);
		in_haiku = input->u.raw_audio.format;
		if (in_haiku == 0)
			in_haiku = media_raw_audio_format::B_AUDIO_SHORT;
		if (rate < 1 || channels < 1)
			return B_BAD_VALUE;
		RenkuCodec* codec = find_vorbis();
		if (codec == NULL)
			return B_MEDIA_NO_HANDLER;
		ctx = avcodec_alloc_context3(codec);
		frame = av_frame_alloc();
		packet = av_packet_alloc();
		if (ctx == NULL || frame == NULL || packet == NULL)
			return B_NO_MEMORY;
		ctx->sample_rate = rate;
		renku_set_ctx_channels(ctx, channels);
		ctx->sample_fmt = 
		/* TODO: figure out why this is written this way.
			(codec->sample_fmts != NULL) ?
			codec->sample_fmts[0] :*/ AV_SAMPLE_FMT_FLTP;
		ctx->bit_rate = quality_set
			? static_cast<int>(64000 + quality * 192000) : 128000;
		ctx->time_base.num = 1;
		ctx->time_base.den = rate;
		ctx->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
		ctx->strict_std_compliance = FF_COMPLIANCE_EXPERIMENTAL;
		int err = avcodec_open2(ctx, codec, NULL);
		if (err < 0) {
			char text[128];
			av_strerror(err, text, sizeof(text));
			fprintf(stderr, "renku vorbis: open: %s\n", text);
			return B_ERROR;
		}
		variable = (codec->capabilities & AV_CODEC_CAP_VARIABLE_FRAME_SIZE) != 0;
		frame_size = ctx->frame_size > 0 ? ctx->frame_size : 1024;
		if (ctx->extradata_size > 0) {
			alignas(media_encode_info) unsigned char raw[sizeof(media_encode_info)];
			memset(raw, 0, sizeof(raw));
			media_encode_info* info = reinterpret_cast<media_encode_info*>(raw);
			info->flags = kRenkuExtradataChunk;
			info->used_data_size = ctx->initial_padding;
			status_t wrote = WriteChunk(ctx->extradata, ctx->extradata_size, info);
			if (wrote != B_OK)
				return wrote;
		}
		return B_OK;
	}

	virtual status_t GetEncodeParameters(encode_parameters* parameters) const
	{
		if (parameters == NULL)
			return B_BAD_VALUE;
		parameters->quality = quality;
		return B_OK;
	}

	virtual status_t SetEncodeParameters(encode_parameters* parameters)
	{
		if (parameters == NULL)
			return B_BAD_VALUE;
		quality = parameters->quality;
		quality_set = true;
		return B_OK;
	}

	virtual status_t Encode(const void* buffer, int64 frameCount,
		media_encode_info* info)
	{
		(void)info;
		if (ctx == NULL)
			return B_NO_INIT;
		if (frameCount <= 0 || buffer == NULL)
			return drain();
		const uint8_t* bytes = static_cast<const uint8_t*>(buffer);
		int64_t left = frameCount;
		while (left > 0) {
			int take = variable ? static_cast<int>(left)
				: frame_size - static_cast<int>(pending.size() / channels);
			if (!variable && take > left)
				take = static_cast<int>(left);
			if (variable)
				take = static_cast<int>(left);
			append_input(bytes, take);
			bytes += static_cast<size_t>(take) * channels * bytes_per_input();
			left -= take;
			if (variable || static_cast<int>(pending.size() / channels) >= frame_size) {
				int send = variable ? take : frame_size;
				status_t sent = send_frames(send);
				if (sent != B_OK)
					return sent;
			}
		}
		return B_OK;
	}

private:
	int bytes_per_input() const
	{
		switch (in_haiku) {
			case media_raw_audio_format::B_AUDIO_SHORT:
				return 2;
			case media_raw_audio_format::B_AUDIO_INT:
			case media_raw_audio_format::B_AUDIO_FLOAT:
				return 4;
			case media_raw_audio_format::B_AUDIO_UCHAR:
			case media_raw_audio_format::B_AUDIO_CHAR:
				return 1;
			default:
				return 2;
		}
	}

	void append_input(const uint8_t* bytes, int frames)
	{
		size_t at = pending.size();
		pending.resize(at + static_cast<size_t>(frames) * channels);
		float* dst = pending.data() + at;
		for (int i = 0; i < frames * channels; i++) {
			float sample = 0;
			switch (in_haiku) {
				case media_raw_audio_format::B_AUDIO_FLOAT:
					memcpy(&sample, bytes + static_cast<size_t>(i) * 4, 4);
					break;
				case media_raw_audio_format::B_AUDIO_INT: {
					int32 value = 0;
					memcpy(&value, bytes + static_cast<size_t>(i) * 4, 4);
					sample = value / 2147483648.0f;
					break;
				}
				case media_raw_audio_format::B_AUDIO_UCHAR:
					sample = (bytes[i] - 128) / 128.0f;
					break;
				case media_raw_audio_format::B_AUDIO_CHAR:
					sample = static_cast<int8_t>(bytes[i]) / 128.0f;
					break;
				default: {
					int16 value = 0;
					memcpy(&value, bytes + static_cast<size_t>(i) * 2, 2);
					sample = value / 32768.0f;
					break;
				}
			}
			dst[i] = sample;
		}
	}

	status_t send_frames(int frames)
	{
		if (frames < 1)
			return B_OK;
		av_frame_unref(frame);
		frame->nb_samples = frames;
		frame->format = ctx->sample_fmt;
		frame->sample_rate = rate;
#if LIBAVCODEC_VERSION_MAJOR >= 59
		av_channel_layout_copy(&frame->ch_layout, &ctx->ch_layout);
#else
		frame->channels = channels;
		frame->channel_layout = ctx->channel_layout;
#endif
		if (av_frame_get_buffer(frame, 0) < 0)
			return B_NO_MEMORY;
		if (ctx->sample_fmt == AV_SAMPLE_FMT_FLTP) {
			for (int i = 0; i < frames; i++) {
				for (int c = 0; c < channels; c++) {
					float sample = pending[static_cast<size_t>(i) * channels + c];
					reinterpret_cast<float*>(frame->data[c])[i] = sample;
				}
			}
		} else if (ctx->sample_fmt == AV_SAMPLE_FMT_FLT) {
			memcpy(frame->data[0], pending.data(),
				static_cast<size_t>(frames) * channels * sizeof(float));
		} else {
			return B_MEDIA_BAD_FORMAT;
		}
		pending.erase(pending.begin(),
			pending.begin() + static_cast<size_t>(frames) * channels);
		frame->pts = samples_in;
		samples_in += frames;
		int err = avcodec_send_frame(ctx, frame);
		if (err < 0)
			return B_ERROR;
		return receive_packets();
	}

	status_t drain()
	{
		if (!pending.empty()) {
			int frames = static_cast<int>(pending.size() / channels);
			status_t sent = send_frames(frames);
			if (sent != B_OK)
				return sent;
		}
		int err = avcodec_send_frame(ctx, NULL);
		if (err < 0 && err != AVERROR_EOF)
			return B_ERROR;
		return receive_packets();
	}

	status_t receive_packets()
	{
		for (;;) {
			int err = avcodec_receive_packet(ctx, packet);
			if (err == AVERROR(EAGAIN) || err == AVERROR_EOF)
				return B_OK;
			if (err < 0)
				return B_ERROR;
			alignas(media_encode_info) unsigned char raw[sizeof(media_encode_info)];
			memset(raw, 0, sizeof(raw));
			media_encode_info* info = reinterpret_cast<media_encode_info*>(raw);
			info->start_time = packet->pts == AV_NOPTS_VALUE
				? 0 : packet->pts * 1000000LL / rate;
			if ((packet->flags & AV_PKT_FLAG_KEY) != 0)
				info->flags = B_MEDIA_KEY_FRAME;
			status_t wrote = WriteChunk(packet->data, packet->size, info);
			av_packet_unref(packet);
			if (wrote != B_OK)
				return wrote;
		}
	}

	AVCodecContext* ctx;
	AVFrame* frame;
	AVPacket* packet;
	int rate;
	int channels;
	uint32 in_haiku;
	int frame_size;
	bool variable;
	int64_t samples_in;
	float quality;
	bool quality_set;
	std::vector<float> pending;
};

class VorbisPlugin : public EncoderPlugin {
public:
	virtual Encoder* NewEncoder(const media_codec_info& codecInfo)
	{
		if (codecInfo.sub_id != 0 && codecInfo.sub_id != AV_CODEC_ID_VORBIS)
			return NULL;
		return new(std::nothrow) VorbisEncoder();
	}

	virtual Encoder* NewEncoder(const media_format& format)
	{
		if (format.type != B_MEDIA_ENCODED_AUDIO)
			return NULL;
		if (format.u.encoded_audio.encoding != 0
			&& format.u.encoded_audio.encoding !=
				static_cast<media_encoded_audio_format::audio_encoding>(
					AV_CODEC_ID_VORBIS)) {
			return NULL;
		}
		return new(std::nothrow) VorbisEncoder();
	}

	virtual status_t RegisterNextEncoder(int32* cookie,
		media_codec_info* codecInfo, media_format_family* formatFamily,
		media_format* inputFormat, media_format* outputFormat)
	{
		if (*cookie != 0)
			return B_BAD_INDEX;
		*cookie = 1;
		memset(codecInfo, 0, sizeof(*codecInfo));
		snprintf(codecInfo->pretty_name, sizeof(codecInfo->pretty_name),
			"Vorbis (libvorbis)");
		snprintf(codecInfo->short_name, sizeof(codecInfo->short_name), "vorbis");
		codecInfo->sub_id = AV_CODEC_ID_VORBIS;
		*formatFamily = B_ANY_FORMAT_FAMILY;
		format_bytes_clear(inputFormat);
		inputFormat->type = B_MEDIA_RAW_AUDIO;
		format_set_codec(outputFormat, AV_CODEC_ID_VORBIS);
		return B_OK;
	}
};

}

extern "C" __attribute__((visibility("default")))
MediaPlugin* instantiate_plugin()
{
	return new(std::nothrow) VorbisPlugin();
}
