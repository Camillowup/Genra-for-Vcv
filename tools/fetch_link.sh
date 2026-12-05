#!/bin/sh
# Fetches Ableton Link (GPL-2.0-or-later, https://github.com/Ableton/link) with its asio into shared/dep/link, for MAP-X's
# LINK section (shared/src/mapx/LinkGlue.cpp). The builds of GENRA CHOP and GENRA TECHNO run it before make; by hand:
#   sh tools/fetch_link.sh
# A fixed release, so every build has the same Link. Not kept in the repo (shared/dep/ is in .gitignore).
set -e
TAG=Link-3.1.5
DIR="$(cd "$(dirname "$0")/.." && pwd)/shared/dep/link"
if [ -f "$DIR/include/ableton/Link.hpp" ] && [ -f "$DIR/modules/asio-standalone/asio/include/asio.hpp" ]; then
	echo "Ableton Link is there: $DIR"
	exit 0
fi
rm -rf "$DIR"
mkdir -p "$(dirname "$DIR")"
git -c advice.detachedHead=false clone -q --depth 1 --branch "$TAG" https://github.com/Ableton/link.git "$DIR"
git -C "$DIR" submodule -q update --init --depth 1 modules/asio-standalone
# Windows: Link names its threads with SetThreadDescription (Windows 10 1607 and later only); MAP-X does without it,
# so the plugin also loads on older Windows and with older MinGW headers.
sed -i.bak '/SetThreadDescription/d' "$DIR/include/ableton/platforms/windows/ThreadFactory.hpp"
rm -f "$DIR/include/ableton/platforms/windows/ThreadFactory.hpp.bak"
echo "Ableton Link $TAG in $DIR"
