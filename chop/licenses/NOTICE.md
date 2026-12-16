# Third-party code in GENRA CHOP

GENRA CHOP's WARP (time stretching of the loaded sample) uses two libraries, copied unchanged into `dep/`:

| Library | Version / commit | License | Source |
|---|---|---|---|
| Rubber Band Library 4.0.0 | e4296ac8 (2025-02-27) | GPL-2.0-or-later (`RubberBand-COPYING.txt`) | https://github.com/breakfastquay/rubberband |
| Signalsmith Stretch | 88061fd4 | MIT (`SignalsmithStretch-LICENSE.txt`) | https://github.com/Signalsmith-Audio/signalsmith-stretch |
| Signalsmith Linear | 7bb1c8f3 | MIT (`SignalsmithLinear-LICENSE.txt`) | https://github.com/Signalsmith-Audio/linear |

Rubber Band is GPL; the plugin as a whole is distributed under GPL-3.0-only, which "or later" permits.

MAP-X's LINK section (tempo, start and stop with Ableton Live and other Link apps) uses Ableton Link, fetched at build
time by `tools/fetch_link.sh` (not kept in the repo):

| Library | Version | License | Source |
|---|---|---|---|
| Ableton Link | Link-3.1.5 | GPL-2.0-or-later (`AbletonLink-LICENSE.md`) | https://github.com/Ableton/link |
| asio (standalone) | as pinned by Link-3.1.5 | Boost Software License 1.0 (`asio-LICENSE_1_0.txt`) | https://github.com/chriskohlhoff/asio |

Link is GPL-2.0-or-later; the plugin as a whole is distributed under GPL-3.0-only, which "or later" permits.

KISTE (the crate digger, `src/kiste`) uses:

| Library | Where | License | Source |
|---|---|---|---|
| dr_libs (dr_mp3, dr_flac, dr_wav; David Reid) | `dep/dr_*.h` | public domain or MIT-0 (`dr_libs-LICENSE.txt`) | https://github.com/mackron/dr_libs |
| demucs.cpp (Sevag H) – the stems | `dep/demucs` (changes: `dep/demucs/KISTE-CHANGES.md`) | MIT (`demucs.cpp-LICENSE.txt`) | https://github.com/sevagh/demucs.cpp |
| Eigen (header-only, used by demucs.cpp; at build time, not in this repo) | – | MPL-2.0 | https://eigen.tuxfamily.org |

and Signalsmith Stretch / Linear as above. **The stem model is not part of the plugin.** On request (right-click ›
Download the stem model), KISTE downloads the Demucs v4 fine-tuned weights (htdemucs_ft, Meta AI: Rouard, Massa,
Défossez) as converted for demucs.cpp from https://huggingface.co/datasets/Retrobear/demucs.cpp (tagged MIT there).
Meta has described these weights as provided for research (they were trained with MUSDB18); check their terms for
your use.
