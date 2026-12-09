#include "AlsaPeriod.h"

#include <stdio.h>
#include <string.h>

#include <alsa/asoundlib.h>

namespace renku {
namespace media {

namespace {

status_t
from_alsa(int err)
{
	if (err >= 0)
		return B_OK;
	return B_FROM_POSIX_ERROR(-err);
}

bool
playback_control(const char* name)
{
	if (name == nullptr || strstr(name, "Capture") != nullptr)
		return false;
	return strstr(name, "Playback") != nullptr;
}

// The HDA codec comes up muted. Turn playback switches on and volumes up
// so a period written to the PCM is what the codec sends.
status_t
alsa_unmute(void)
{
	snd_ctl_t* ctl = nullptr;
	int err = snd_ctl_open(&ctl, "default", 0);
	if (err < 0)
		err = snd_ctl_open(&ctl, "hw:0", 0);
	if (err < 0)
		return from_alsa(err);

	snd_ctl_elem_list_t* list = nullptr;
	snd_ctl_elem_list_alloca(&list);
	err = snd_ctl_elem_list(ctl, list);
	int count = err >= 0 ? snd_ctl_elem_list_get_count(list) : 0;
	if (err >= 0 && count > 0)
		err = snd_ctl_elem_list_alloc_space(list, count);
	if (err >= 0 && count > 0)
		err = snd_ctl_elem_list(ctl, list);
	if (err < 0) {
		snd_ctl_close(ctl);
		return from_alsa(err);
	}

	for (int i = 0; i < count; i++) {
		snd_ctl_elem_id_t* id = nullptr;
		snd_ctl_elem_id_alloca(&id);
		snd_ctl_elem_list_get_id(list, i, id);
		const char* name = snd_ctl_elem_id_get_name(id);
		if (!playback_control(name))
			continue;

		snd_ctl_elem_info_t* info = nullptr;
		snd_ctl_elem_info_alloca(&info);
		snd_ctl_elem_info_set_id(info, id);
		if (snd_ctl_elem_info(ctl, info) < 0
			|| !snd_ctl_elem_info_is_writable(info))
			continue;

		unsigned int values = snd_ctl_elem_info_get_count(info);
		snd_ctl_elem_value_t* value = nullptr;
		snd_ctl_elem_value_alloca(&value);
		snd_ctl_elem_value_set_id(value, id);
		snd_ctl_elem_type_t type = snd_ctl_elem_info_get_type(info);
		if (type == SND_CTL_ELEM_TYPE_BOOLEAN) {
			for (unsigned int v = 0; v < values; v++)
				snd_ctl_elem_value_set_boolean(value, v, 1);
		} else if (type == SND_CTL_ELEM_TYPE_INTEGER) {
			long max = snd_ctl_elem_info_get_max(info);
			for (unsigned int v = 0; v < values; v++)
				snd_ctl_elem_value_set_integer(value, v, max);
		} else {
			continue;
		}
		if (snd_ctl_elem_write(ctl, value) >= 0)
			fprintf(stderr, "alsa %s\n", name);
	}

	snd_ctl_elem_list_free_space(list);
	snd_ctl_close(ctl);
	return B_OK;
}

}  // namespace

status_t
alsa_open(AlsaPeriod* out, const char* device, uint32_t rate,
	uint32_t channels, uint32_t frames)
{
	if (out == nullptr || device == nullptr || device[0] == '\0' || rate == 0
		|| channels == 0 || frames == 0)
		return B_BAD_VALUE;

	memset(out, 0, sizeof(*out));
	status_t unmuted = alsa_unmute();
	if (unmuted != B_OK)
		return unmuted;

	snd_pcm_t* pcm = nullptr;
	int err = snd_pcm_open(&pcm, device, SND_PCM_STREAM_PLAYBACK, 0);
	if (err < 0)
		return from_alsa(err);

	snd_pcm_hw_params_t* hw = nullptr;
	snd_pcm_hw_params_alloca(&hw);
	err = snd_pcm_hw_params_any(pcm, hw);
	if (err >= 0)
		err = snd_pcm_hw_params_set_access(pcm, hw,
			SND_PCM_ACCESS_RW_INTERLEAVED);
	if (err >= 0)
		err = snd_pcm_hw_params_set_format(pcm, hw, SND_PCM_FORMAT_S16_LE);
	if (err >= 0)
		err = snd_pcm_hw_params_set_channels(pcm, hw, channels);
	if (err >= 0)
		err = snd_pcm_hw_params_set_rate(pcm, hw, rate, 0);

	snd_pcm_uframes_t period = frames;
	int dir = 0;
	if (err >= 0)
		err = snd_pcm_hw_params_set_period_size_near(pcm, hw, &period, &dir);
	unsigned int periods = 4;
	dir = 0;
	if (err >= 0)
		err = snd_pcm_hw_params_set_periods_near(pcm, hw, &periods, &dir);
	if (err >= 0)
		err = snd_pcm_hw_params(pcm, hw);
	if (err < 0) {
		snd_pcm_close(pcm);
		return from_alsa(err);
	}

	snd_pcm_hw_params_get_period_size(hw, &period, nullptr);
	unsigned int gotRate = 0;
	unsigned int gotChannels = 0;
	snd_pcm_hw_params_get_rate(hw, &gotRate, nullptr);
	snd_pcm_hw_params_get_channels(hw, &gotChannels);
	if (gotRate != rate || gotChannels != channels || period == 0
		|| period > UINT32_MAX) {
		snd_pcm_close(pcm);
		return B_BAD_VALUE;
	}

	snd_pcm_sw_params_t* sw = nullptr;
	snd_pcm_sw_params_alloca(&sw);
	err = snd_pcm_sw_params_current(pcm, sw);
	if (err >= 0)
		err = snd_pcm_sw_params_set_start_threshold(pcm, sw, period);
	if (err >= 0)
		err = snd_pcm_sw_params_set_avail_min(pcm, sw, period);
	if (err >= 0)
		err = snd_pcm_sw_params(pcm, sw);
	if (err >= 0)
		err = snd_pcm_prepare(pcm);
	if (err < 0) {
		snd_pcm_close(pcm);
		return from_alsa(err);
	}

	out->pcm = pcm;
	out->rate = gotRate;
	out->channels = gotChannels;
	out->frames = static_cast<uint32_t>(period);
	out->written = 0;
	return B_OK;
}

status_t
alsa_write(AlsaPeriod* out, const int16_t* frames, uint32_t frameCount)
{
	if (out == nullptr || out->pcm == nullptr || frames == nullptr
		|| frameCount == 0)
		return B_BAD_VALUE;

	snd_pcm_t* pcm = static_cast<snd_pcm_t*>(out->pcm);
	snd_pcm_uframes_t left = frameCount;
	const int16_t* cursor = frames;
	int xruns = 0;
	while (left > 0) {
		snd_pcm_sframes_t wrote = snd_pcm_writei(pcm, cursor, left);
		if (wrote == -EPIPE) {
			if (++xruns > 8)
				return B_TIMED_OUT;
			int err = snd_pcm_prepare(pcm);
			if (err < 0)
				return from_alsa(err);
			continue;
		}
		if (wrote < 0)
			return from_alsa(static_cast<int>(wrote));
		cursor += static_cast<snd_pcm_uframes_t>(wrote) * out->channels;
		left -= static_cast<snd_pcm_uframes_t>(wrote);
		out->written += static_cast<uint32_t>(wrote);
	}
	return B_OK;
}

status_t
alsa_position(AlsaPeriod* out, uint32_t* frames)
{
	if (out == nullptr || out->pcm == nullptr || frames == nullptr)
		return B_BAD_VALUE;

	snd_pcm_sframes_t delay = 0;
	int err = snd_pcm_delay(static_cast<snd_pcm_t*>(out->pcm), &delay);
	if (err < 0)
		return from_alsa(err);
	int64_t consumed = static_cast<int64_t>(out->written) - delay;
	if (consumed < 0)
		consumed = 0;
	*frames = static_cast<uint32_t>(consumed);
	return B_OK;
}

void
alsa_close(AlsaPeriod* out)
{
	if (out == nullptr || out->pcm == nullptr)
		return;
	snd_pcm_t* pcm = static_cast<snd_pcm_t*>(out->pcm);
	snd_pcm_drain(pcm);
	snd_pcm_close(pcm);
	out->pcm = nullptr;
}

}  // namespace media
}  // namespace renku
