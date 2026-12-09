#!/bin/sh
# renku-audio-route --decide on captured jack states. Fixture lines are
# card<TAB>index<TAB>on<TAB>control name, as --dump prints them.
set -eu
BIN=${1:?renku-audio-route binary}
fail() { echo "FAIL: $*" >&2; exit 1; }
T=$(printf '\t')

check() {  # name, expected prefix, fixture on stdin
	got=$("$BIN" --decide) || true
	case $got in
		"$2"*) ;;
		*) fail "$1: want '$2', got '$got'" ;;
	esac
}

# The test PC: ALC889 with every jack empty, R9 290X HDMI with a TV on the
# sixth output (pcm 11). The TV wins, and its IEC958 switch is slot 5.
pc() {
	cat <<FIX
0${T}0${T}0${T}IEC958 Playback Switch
0${T}0${T}0${T}Front Mic Jack
0${T}0${T}0${T}Line Jack
0${T}0${T}0${T}Line Out Front Jack
0${T}0${T}0${T}Line Out Surround Jack
0${T}0${T}0${T}Front Headphone Jack
0${T}0${T}1${T}SPDIF Phantom Jack
0${T}0${T}0${T}Headphone Playback Switch
1${T}0${T}0${T}HDMI/DP,pcm=3 Jack
1${T}0${T}0${T}IEC958 Playback Switch
1${T}0${T}0${T}HDMI/DP,pcm=7 Jack
1${T}1${T}0${T}IEC958 Playback Switch
1${T}0${T}0${T}HDMI/DP,pcm=8 Jack
1${T}2${T}0${T}IEC958 Playback Switch
1${T}0${T}0${T}HDMI/DP,pcm=9 Jack
1${T}3${T}0${T}IEC958 Playback Switch
1${T}0${T}0${T}HDMI/DP,pcm=10 Jack
1${T}4${T}0${T}IEC958 Playback Switch
1${T}0${T}1${T}HDMI/DP,pcm=11 Jack
1${T}5${T}0${T}IEC958 Playback Switch
FIX
}
pc | check "TV on HDMI, jacks empty" "hw:1,11 slot 5"

# Headphones plugged in: they win over the TV.
pc | sed "s/^0${T}0${T}0${T}Front Headphone Jack/0${T}0${T}1${T}Front Headphone Jack/" |
	check "headphones in" "hw:0,0 slot -1"

# Line-in plugged ("Line Jack") is an input, not an output: still the TV.
pc | sed "s/^0${T}0${T}0${T}Line Jack/0${T}0${T}1${T}Line Jack/" |
	check "line-in only" "hw:1,11"

# TV off: nothing connected anywhere, so the analog card.
pc | sed "s/^1${T}0${T}1${T}HDMI/1${T}0${T}0${T}HDMI/" |
	check "nothing connected" "hw:0,0"

# Laptop: internal speakers report a Phantom jack, HDMI empty: speakers.
printf '0\t0\t1\tSpeaker Phantom Jack\n0\t0\t0\tHeadphone Jack\n0\t0\t0\tSpeaker Playback Switch\n0\t0\t0\tHDMI/DP,pcm=3 Jack\n' |
	check "laptop speakers" "hw:0,0"

# HDMI-only machine (a GPU's audio is the only card), display on pcm 3.
printf '0\t0\t1\tHDMI/DP,pcm=3 Jack\n0\t0\t0\tIEC958 Playback Switch\n' |
	check "HDMI only" "hw:0,3 slot 0"

# No sound hardware.
got=$("$BIN" --decide </dev/null) && fail "empty: want failure, got '$got'"
echo "audio_route: ok"
