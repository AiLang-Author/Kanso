#!/usr/bin/env bash
# Script to download Kanso ISO/Image release and Kanso source repository
# License: Public Domain / CC0 1.0 Universal

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BASE_DIR="$(dirname "$SCRIPT_DIR")"
DOWNLOAD_DIR="${BASE_DIR}/downloads"

KANSO_ISO_URL="https://ftp.osuosl.org/pub/kanso/r1beta5/kanso-r1beta5-x86_64-anyboot.iso"
KANSO_NIGHTLY_URL="https://files.haiku-os.org/build-master/x86_64/current/kanso-nightly-anyboot.zip"
KANSO_GIT_REPO="https://git.haiku-os.org/kanso"

mkdir -p "${DOWNLOAD_DIR}"

echo "=================================================================="
echo " Kanso OS & Sources Downloader Script"
echo " Target Directory: ${DOWNLOAD_DIR}"
echo "=================================================================="

# Check available tools
FETCH_CMD=""
if command -v curl &>/dev/null; then
    FETCH_CMD="curl -L -o"
elif command -v wget &>/dev/null; then
    FETCH_CMD="wget -O"
else
    echo "Error: Neither curl nor wget is installed." >&2
    exit 1
fi

echo "[1/3] Downloading Kanso R1/Beta5 anyboot ISO..."
if [ ! -f "${DOWNLOAD_DIR}/kanso-r1beta5-x86_64-anyboot.iso" ]; then
    echo "Fetching ${KANSO_ISO_URL}..."
    $FETCH_CMD "${DOWNLOAD_DIR}/kanso-r1beta5-x86_64-anyboot.iso" "${KANSO_ISO_URL}" || {
        echo "Primary release download failed, attempting release mirror..."
        $FETCH_CMD "${DOWNLOAD_DIR}/kanso-r1beta5-x86_64-anyboot.iso" "https://fs.haiku-os.org/files/r1beta5/kanso-r1beta5-x86_64-anyboot.iso" || echo "Release ISO download skipped/failed."
    }
else
    echo "Kanso ISO already present at ${DOWNLOAD_DIR}/kanso-r1beta5-x86_64-anyboot.iso"
fi

echo "[2/3] Cloning Kanso source repository..."
if [ ! -d "${DOWNLOAD_DIR}/kanso_sources" ]; then
    if command -v git &>/dev/null; then
        echo "Cloning lightweight depth=1 from ${KANSO_GIT_REPO}..."
        git clone --depth 1 "${KANSO_GIT_REPO}" "${DOWNLOAD_DIR}/kanso_sources" || {
            echo "Git clone failed, cloning GitHub mirror..."
            git clone --depth 1 "https://github.com/kanso/kanso.git" "${DOWNLOAD_DIR}/kanso_sources" || echo "Git clone skipped/failed."
        }
    else
        echo "git not found, skipping source repo clone."
    fi
else
    echo "Kanso source repository already present at ${DOWNLOAD_DIR}/kanso_sources"
fi

echo "[3/3] Downloads setup complete."
echo "Files located in: ${DOWNLOAD_DIR}"
