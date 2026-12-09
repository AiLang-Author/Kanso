/*
 * renku-audio-route: pick the sound output so the user doesn't have to.
 *
 * Until media_server and the Media preferences exist, programs that play
 * through ALSA (Iceweasel, mpv) use ALSA's default device. Left alone that is
 * card 0, device 0: on most desktops the motherboard's analog output, even
 * when the only speakers are in an HDMI TV. This daemon chooses instead, from
 * what the hardware reports:
 *
 *   1. An analog output with something plugged in (the codec senses
 *      headphone, line-out and speaker jacks): that card, device 0.
 *   2. Otherwise an HDMI or DisplayPort output whose display is connected
 *      (the "HDMI/DP,pcm=N Jack" control is on once the display sends its
 *      ELD): that card, device N.
 *   3. Otherwise the first card with an analog output, device 0 (a laptop's
 *      built-in speakers report no jack).
 *
 * It writes /etc/asound.conf (only a file it wrote itself, marked on its first
 * line; a hand-written file is left alone), unmutes the chosen output, and
 * decides again whenever a jack control changes or a card comes or goes.
 * Programs pick up a new default when they open their next stream.
 *
 *   renku-audio-route            run (Init service)
 *   renku-audio-route --once     decide and apply once, then exit
 *   renku-audio-route --dump     print every jack and IEC958 switch
 *   renku-audio-route --decide   read --dump lines on stdin, print the choice
 * --conf PATH writes PATH instead of /etc/asound.conf.
 */
#include <alsa/asoundlib.h>
#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <unistd.h>

#define MARKER "# Written by renku-audio-route."
#define MAX_CTLS 512
#define MAX_CARDS 32

struct ctl {
	int card;
	unsigned index;
	int on;
	char name[64];
};

struct choice {
	int card;
	int device;
	int hdmi_slot;  /* IEC958 switch index for an HDMI output, else -1 */
	const char* why;
};

static int contains(const char* s, const char* part)
{
	return strstr(s, part) != NULL;
}

static int is_jack(const struct ctl* c)
{
	return contains(c->name, " Jack") && !contains(c->name, "Phantom");
}

static int is_hdmi_jack(const struct ctl* c)
{
	return is_jack(c) && strncmp(c->name, "HDMI/DP,pcm=", 12) == 0;
}

/* Output jacks only: "Line Jack" and the mic jacks are inputs. */
static int is_analog_out_name(const char* name)
{
	return contains(name, "Headphone") || contains(name, "Line Out")
		|| contains(name, "Speaker");
}

static int decide(const struct ctl* c, int n, struct choice* out)
{
	int i;

	for (i = 0; i < n; i++) {
		if (is_jack(&c[i]) && !is_hdmi_jack(&c[i])
			&& is_analog_out_name(c[i].name) && c[i].on) {
			*out = (struct choice){c[i].card, 0, -1, "analog jack in use"};
			return 0;
		}
	}
	for (i = 0; i < n; i++) {
		if (is_hdmi_jack(&c[i]) && c[i].on) {
			/* The k-th HDMI jack on a card pairs with IEC958 switch k. */
			int k = 0, j;
			for (j = 0; j < i; j++)
				if (c[j].card == c[i].card && is_hdmi_jack(&c[j]))
					k++;
			*out = (struct choice){c[i].card, atoi(c[i].name + 12), k,
				"HDMI/DP display connected"};
			return 0;
		}
	}
	for (i = 0; i < n; i++) {
		if (!is_hdmi_jack(&c[i]) && is_analog_out_name(c[i].name)) {
			*out = (struct choice){c[i].card, 0, -1, "no jack in use"};
			return 0;
		}
	}
	if (n > 0) {
		*out = (struct choice){c[0].card, 0, -1, "only card"};
		return 0;
	}
	return -1;
}

static int read_ctls(struct ctl* out, int max)
{
	int card = -1, n = 0;

	while (snd_card_next(&card) == 0 && card >= 0) {
		char hw[16];
		snd_ctl_t* ctl;
		snd_ctl_elem_list_t* list;
		int count, i;

		snprintf(hw, sizeof hw, "hw:%d", card);
		if (snd_ctl_open(&ctl, hw, 0) < 0)
			continue;
		snd_ctl_elem_list_alloca(&list);
		if (snd_ctl_elem_list(ctl, list) < 0) {
			snd_ctl_close(ctl);
			continue;
		}
		count = snd_ctl_elem_list_get_count(list);
		if (snd_ctl_elem_list_alloc_space(list, count) < 0
			|| snd_ctl_elem_list(ctl, list) < 0) {
			snd_ctl_close(ctl);
			continue;
		}
		for (i = 0; i < count && n < max; i++) {
			const char* name = snd_ctl_elem_list_get_name(list, i);
			snd_ctl_elem_id_t* id;
			snd_ctl_elem_value_t* v;

			if (!contains(name, " Jack") && !is_analog_out_name(name)
				&& strcmp(name, "IEC958 Playback Switch") != 0)
				continue;
			snd_ctl_elem_id_alloca(&id);
			snd_ctl_elem_value_alloca(&v);
			snd_ctl_elem_list_get_id(list, i, id);
			snd_ctl_elem_value_set_id(v, id);
			out[n].card = card;
			out[n].index = snd_ctl_elem_id_get_index(id);
			out[n].on = snd_ctl_elem_read(ctl, v) == 0
				&& snd_ctl_elem_value_get_boolean(v, 0);
			snprintf(out[n].name, sizeof out[n].name, "%s", name);
			n++;
		}
		snd_ctl_elem_list_free_space(list);
		snd_ctl_close(ctl);
	}
	return n;
}

/* Lines "card<TAB>index<TAB>on<TAB>name", as --dump prints them. */
static int parse_ctls(FILE* f, struct ctl* out, int max)
{
	char line[256];
	int n = 0;

	while (n < max && fgets(line, sizeof line, f) != NULL) {
		char name[64];
		line[strcspn(line, "\n")] = '\0';
		if (sscanf(line, "%d\t%u\t%d\t%63[^\n]", &out[n].card, &out[n].index,
				&out[n].on, name) == 4) {
			snprintf(out[n].name, sizeof out[n].name, "%s", name);
			n++;
		}
	}
	return n;
}

static void set_switch(snd_ctl_t* ctl, snd_ctl_elem_id_t* id)
{
	snd_ctl_elem_info_t* info;
	snd_ctl_elem_value_t* v;
	unsigned i, count;

	snd_ctl_elem_info_alloca(&info);
	snd_ctl_elem_value_alloca(&v);
	snd_ctl_elem_info_set_id(info, id);
	if (snd_ctl_elem_info(ctl, info) < 0)
		return;
	count = snd_ctl_elem_info_get_count(info);
	snd_ctl_elem_value_set_id(v, id);
	for (i = 0; i < count; i++)
		snd_ctl_elem_value_set_boolean(v, i, 1);
	snd_ctl_elem_write(ctl, v);
}

/* ALSA starts analog outputs muted at volume 0. Bring the playback path of
 * the chosen card to 80 percent, once per change of route. */
static void set_volume(snd_ctl_t* ctl, snd_ctl_elem_id_t* id)
{
	snd_ctl_elem_info_t* info;
	snd_ctl_elem_value_t* v;
	unsigned i, count;
	long lo, hi;

	snd_ctl_elem_info_alloca(&info);
	snd_ctl_elem_value_alloca(&v);
	snd_ctl_elem_info_set_id(info, id);
	if (snd_ctl_elem_info(ctl, info) < 0
		|| snd_ctl_elem_info_get_type(info) != SND_CTL_ELEM_TYPE_INTEGER)
		return;
	count = snd_ctl_elem_info_get_count(info);
	lo = snd_ctl_elem_info_get_min(info);
	hi = snd_ctl_elem_info_get_max(info);
	snd_ctl_elem_value_set_id(v, id);
	for (i = 0; i < count; i++)
		snd_ctl_elem_value_set_integer(v, i, lo + (hi - lo) * 4 / 5);
	snd_ctl_elem_write(ctl, v);
}

static void unmute(const struct choice* ch)
{
	static const char* const paths[] = {
		"Master", "PCM", "Front", "Headphone", "Speaker", "Line Out", NULL
	};
	char hw[16];
	snd_ctl_t* ctl;
	snd_ctl_elem_list_t* list;
	int count, i;

	snprintf(hw, sizeof hw, "hw:%d", ch->card);
	if (snd_ctl_open(&ctl, hw, 0) < 0)
		return;
	snd_ctl_elem_list_alloca(&list);
	if (snd_ctl_elem_list(ctl, list) < 0)
		goto out;
	count = snd_ctl_elem_list_get_count(list);
	if (snd_ctl_elem_list_alloc_space(list, count) < 0
		|| snd_ctl_elem_list(ctl, list) < 0)
		goto out;
	for (i = 0; i < count; i++) {
		const char* name = snd_ctl_elem_list_get_name(list, i);
		snd_ctl_elem_id_t* id;
		int p;

		snd_ctl_elem_id_alloca(&id);
		snd_ctl_elem_list_get_id(list, i, id);
		if (ch->hdmi_slot >= 0) {
			if (strcmp(name, "IEC958 Playback Switch") == 0
				&& snd_ctl_elem_id_get_index(id) == (unsigned)ch->hdmi_slot)
				set_switch(ctl, id);
			continue;
		}
		for (p = 0; paths[p] != NULL; p++) {
			size_t len = strlen(paths[p]);
			if (strncmp(name, paths[p], len) != 0 || name[len] != ' ')
				continue;
			if (strcmp(name + len, " Playback Switch") == 0)
				set_switch(ctl, id);
			else if (strcmp(name + len, " Playback Volume") == 0)
				set_volume(ctl, id);
		}
	}
	snd_ctl_elem_list_free_space(list);
out:
	snd_ctl_close(ctl);
}

static int ours_or_missing(const char* conf)
{
	char first[64] = "";
	FILE* f = fopen(conf, "r");

	if (f == NULL)
		return errno == ENOENT;
	if (fgets(first, sizeof first, f) == NULL)
		first[0] = '\0';
	fclose(f);
	return strncmp(first, MARKER, strlen(MARKER)) == 0;
}

static int write_conf(const char* conf, const struct choice* ch)
{
	char tmp[512];
	FILE* f;

	snprintf(tmp, sizeof tmp, "%s.renku-new", conf);
	f = fopen(tmp, "w");
	if (f == NULL)
		return -1;
	fprintf(f, "%s Delete this file, or edit it and remove this\n"
		"# line, to choose the output by hand.\n"
		"# Chosen: card %d, device %d (%s).\n"
		"pcm.!default {\n\ttype plug\n\tslave.pcm \"hw:%d,%d\"\n}\n"
		"ctl.!default {\n\ttype hw\n\tcard %d\n}\n",
		MARKER, ch->card, ch->device, ch->why, ch->card, ch->device, ch->card);
	if (fclose(f) != 0 || rename(tmp, conf) != 0) {
		unlink(tmp);
		return -1;
	}
	return 0;
}

static struct choice last = {-1, -1, -1, NULL};

static void apply(const char* conf)
{
	static struct ctl ctls[MAX_CTLS];
	struct choice ch;
	int n = read_ctls(ctls, MAX_CTLS);

	if (decide(ctls, n, &ch) < 0)
		return;
	if (ch.card == last.card && ch.device == last.device)
		return;
	last = ch;
	if (!ours_or_missing(conf)) {
		fprintf(stderr, "renku-audio-route: %s was written by hand; "
			"leaving it\n", conf);
		return;
	}
	unmute(&ch);
	if (write_conf(conf, &ch) < 0)
		fprintf(stderr, "renku-audio-route: cannot write %s: %s\n", conf,
			strerror(errno));
	else
		fprintf(stderr, "renku-audio-route: hw:%d,%d (%s)\n", ch.card,
			ch.device, ch.why);
}

/* Sleep until a control changes on any card, or a card is added or
 * removed, then return so the caller decides again. */
static void wait_for_change(void)
{
	struct pollfd fds[MAX_CARDS * 4 + 1];
	snd_ctl_t* open_ctls[MAX_CARDS];
	int nfds = 0, nctl = 0, card = -1, i;
	int ino = inotify_init1(IN_CLOEXEC);

	if (ino >= 0 && inotify_add_watch(ino, "/dev/snd",
			IN_CREATE | IN_DELETE) >= 0) {
		fds[nfds].fd = ino;
		fds[nfds].events = POLLIN;
		nfds++;
	}
	while (snd_card_next(&card) == 0 && card >= 0 && nctl < MAX_CARDS) {
		char hw[16];
		snd_ctl_t* ctl;
		int got;

		snprintf(hw, sizeof hw, "hw:%d", card);
		if (snd_ctl_open(&ctl, hw, SND_CTL_NONBLOCK) < 0)
			continue;
		snd_ctl_subscribe_events(ctl, 1);
		got = snd_ctl_poll_descriptors(ctl, &fds[nfds],
			(unsigned)(MAX_CARDS * 4 + 1 - nfds));
		if (got > 0)
			nfds += got;
		open_ctls[nctl++] = ctl;
	}
	if (nfds == 0)
		sleep(5);  /* no sound hardware yet: look again later */
	else
		poll(fds, (nfds_t)nfds, -1);
	usleep(200 * 1000);  /* a plug sends several events; take them at once */
	for (i = 0; i < nctl; i++)
		snd_ctl_close(open_ctls[i]);
	if (ino >= 0)
		close(ino);
}

int main(int argc, char** argv)
{
	const char* conf = "/etc/asound.conf";
	int once = 0, i;

	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--conf") == 0 && i + 1 < argc) {
			conf = argv[++i];
		} else if (strcmp(argv[i], "--once") == 0) {
			once = 1;
		} else if (strcmp(argv[i], "--dump") == 0) {
			static struct ctl ctls[MAX_CTLS];
			int n = read_ctls(ctls, MAX_CTLS), j;
			for (j = 0; j < n; j++)
				printf("%d\t%u\t%d\t%s\n", ctls[j].card, ctls[j].index,
					ctls[j].on, ctls[j].name);
			return 0;
		} else if (strcmp(argv[i], "--decide") == 0) {
			static struct ctl ctls[MAX_CTLS];
			struct choice ch;
			int n = parse_ctls(stdin, ctls, MAX_CTLS);
			if (decide(ctls, n, &ch) < 0) {
				printf("none\n");
				return 1;
			}
			printf("hw:%d,%d slot %d (%s)\n", ch.card, ch.device,
				ch.hdmi_slot, ch.why);
			return 0;
		} else {
			fprintf(stderr, "usage: renku-audio-route [--once|--dump|"
				"--decide] [--conf PATH]\n");
			return 2;
		}
	}
	for (;;) {
		apply(conf);
		if (once)
			return 0;
		wait_for_change();
	}
}
