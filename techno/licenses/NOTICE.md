# Third-party code in GENRA TECHNO

MAP-X's LINK section (tempo, start and stop with Ableton Live and other Link apps) uses Ableton Link, fetched at build
time by `tools/fetch_link.sh` (not kept in the repo):

| Library | Version | License | Source |
|---|---|---|---|
| Ableton Link | Link-3.1.5 | GPL-2.0-or-later (`AbletonLink-LICENSE.md`) | https://github.com/Ableton/link |
| asio (standalone) | as pinned by Link-3.1.5 | Boost Software License 1.0 (`asio-LICENSE_1_0.txt`) | https://github.com/chriskohlhoff/asio |

Link is GPL-2.0-or-later; the plugin as a whole is distributed under GPL-3.0-only, which "or later" permits.
