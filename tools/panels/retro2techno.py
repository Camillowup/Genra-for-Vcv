#!/usr/bin/env python3
"""GENRA TECHNO's look for GRID and FX (Umbau 2026): their panels are drawn in GENRA CHOP's look (chop/tools/grid_panel.py,
fx_panel.py); with --techno these scripts call techno_colors() on the finished SVG: the cream case dark, the LCD black,
the red, yellow and inks of GENRA TECHNO. Every part stays where it is (one layout header for both packages).
The table is the one of the approved sketches (Project-2501/entwuerfe/genra-techno-umbau/techno_farben.py, 27.11.).
"""
import re

M_FILL = {"#d8d1bf": "#17181d", "#cbc4b1": "#17181d", "#cdc6b3": "#212329", "#a9a290": "#34363f", "#2a2928": "#141519",
          "#ece7da": "#e6e7ec", "#c8312b": "#ff4a4a", "#b9b4a6": "#2c2e36", "#a9b98c": "#07080a", "#24301a": "#e6e7ec",
          "#3a4a2a": "#8a8d99", "#d6a640": "#ff8c2e", "#77736a": "#8a8d99", "#55534f": "#2c2e36", "#8f8a7c": "#8a8d99",
          "#323130": "#1d1f24", "#2e2d2b": "#0e0f12", "#2a2416": "#ffffff", "#7a2e22": "#5a2226", "#141413": "#07080a",
          "#2f2e2c": "#0e0f12", "#454341": "#2a2c33", "#403e3b": "#24262c", "#2c2c2a": "#2c2e36", "#c9c4b6": "#c9ccd3",
          "#1e1d1c": "#9a9da5"}


def techno_colors(s):
    def el(m):
        e = m.group(0)
        tag = e[1:e.index(" ")] if " " in e else ""
        f = re.search(r'fill="(#[0-9a-fA-F]{6})"', e)
        if f:
            c = f.group(1).lower()
            if c == "#3b3a38":
                if tag == "path":
                    n = "#d9dbe2"
                elif tag == "rect":
                    ww = float(re.search(r'width="([0-9.]+)', e).group(1))
                    n = "#07080a" if ww > 60 else "#2c2e36"
                else:
                    n = "#26282e"
            else:
                n = M_FILL.get(c, c)
            e = e.replace(f.group(0), f'fill="{n}"')
        st = re.search(r'stroke="(#[0-9a-fA-F]{6})"', e)
        if st:
            c = st.group(1).lower()
            e = e.replace(st.group(0), f'stroke="{M_FILL.get(c, "#34363f" if c == "#3b3a38" else c)}"')
        return e
    return re.sub(r"<[a-z]+\b[^>]*>", el, s)
