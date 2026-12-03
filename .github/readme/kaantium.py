"""
KAANTIUM README KIT — asset generator
--------------------------------------
Reads project.json and renders every README visual as a light + dark SVG pair
into ./assets. No dependencies (Python 3.8+).

    python .github/readme/kaantium.py

Design language: "every project is an element" — a periodic-table tile per
project, datasheet typography, crop marks, rulers, one accent color per group.
"""

import json
import os
from xml.sax.saxutils import escape as _esc

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "assets")
W = 880

THEMES = {
    "dark": dict(bg="#0B0C0E", panel="#111317", ink="#EDE9E0", muted="#8A8F98",
                 faint="#4B5058", line="#262A31", grid="#1C1F25", cell="#16191E"),
    "light": dict(bg="#F4F1EA", panel="#FBF9F4", ink="#131417", muted="#666A71",
                  faint="#ABA79D", line="#D6D0C2", grid="#E4DED1", cell="#EFEBE2"),
}

# One accent per project group. (dark-mode value, light-mode value)
GROUPS = {
    "HW":   ("DONANIM · IoT",   "#FFB000", "#A86400"),
    "AI":   ("YAPAY ZEKÂ",      "#C6F135", "#557000"),
    "XR":   ("UZAMSAL · XR",    "#2DE3D3", "#00796F"),
    "APP":  ("MOBİL",           "#FF6A5A", "#BE3226"),
    "WEB":  ("WEB · PLATFORM",  "#7A93FF", "#2B48CF"),
    "AUTO": ("OTOMASYON",       "#FF62AA", "#AE2366"),
}

SANS = "'Inter Tight','Inter','Segoe UI Variable Display','Segoe UI','Helvetica Neue',Arial,sans-serif"
MONO = "'JetBrains Mono','SF Mono','Cascadia Mono',ui-monospace,Menlo,Consolas,monospace"

BASE_CSS = """
.s{font-family:%s}
.m{font-family:%s}
@keyframes blink{0%%,100%%{opacity:1}50%%{opacity:.15}}
@keyframes dash{to{stroke-dashoffset:-20}}
@keyframes scan{0%%{transform:translateY(0);opacity:0}12%%{opacity:.9}88%%{opacity:.9}100%%{transform:translateY(var(--d));opacity:0}}
@keyframes spin{to{transform:rotate(360deg)}}
.blink{animation:blink 1.6s ease-in-out infinite}
.flow{stroke-dasharray:4 6;animation:dash 1.1s linear infinite}
@media (prefers-reduced-motion:reduce){*{animation:none!important}}
""" % (SANS, MONO)


def esc(s):
    return _esc(str(s), {'"': "&quot;"})


def mono_w(text, size):
    """Approximate rendered width of monospace text."""
    return len(str(text)) * size * 0.61


def svg(w, h, body, css=""):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" '
            f'viewBox="0 0 {w} {h}" fill="none">'
            f'<style>{BASE_CSS}{css}</style>{body}</svg>')


def text(x, y, s, cls="m", size=12.0, fill="#000", weight=None, anchor=None,
         ls=None, extra=""):
    a = [f'x="{x}"', f'y="{y}"', f'class="{cls}"', f'font-size="{size}"', f'fill="{fill}"']
    if weight:
        a.append(f'font-weight="{weight}"')
    if anchor:
        a.append(f'text-anchor="{anchor}"')
    if ls is not None:
        a.append(f'letter-spacing="{ls}"')
    if extra:
        a.append(extra)
    return f'<text {" ".join(a)}>{esc(s)}</text>'


def panel(x, y, w, h, t, grid_id=None):
    """Datasheet panel: flat fill, hairline frame, dot grid, crop marks."""
    out = []
    if grid_id:
        out.append(f'<defs><pattern id="{grid_id}" width="16" height="16" patternUnits="userSpaceOnUse">'
                   f'<circle cx="1" cy="1" r=".9" fill="{t["grid"]}"/></pattern></defs>')
    out.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{t["panel"]}" stroke="{t["line"]}"/>')
    if grid_id:
        out.append(f'<rect x="{x+1}" y="{y+1}" width="{w-2}" height="{h-2}" fill="url(#{grid_id})"/>')
    # crop marks just outside the corners
    c, g = 8, 4
    for cx, cy, sx, sy in ((x, y, -1, -1), (x + w, y, 1, -1), (x, y + h, -1, 1), (x + w, y + h, 1, 1)):
        out.append(f'<path d="M{cx + sx*g} {cy} h{sx*c} M{cx} {cy + sy*g} v{sy*c}" stroke="{t["faint"]}"/>')
    return "".join(out)


def element_tile(x, y, size, number, symbol, name, mass, group, t, acc, animate=False, uid="t"):
    s = size / 176.0
    out = [f'<g transform="translate({x} {y})">']
    out.append(f'<rect width="{size}" height="{size}" fill="{t["bg"]}" stroke="{acc}" stroke-width="{1.5 if size > 80 else 1.2}"/>')
    out.append(f'<rect x="{size - 12*s}" y="0" width="{12*s}" height="{12*s}" fill="{acc}"/>')
    if animate:
        out.append(f'<clipPath id="{uid}c"><rect width="{size}" height="{size}"/></clipPath>')
        out.append(f'<g clip-path="url(#{uid}c)"><g style="--d:{size}px;animation:scan 3.4s cubic-bezier(.6,0,.4,1) infinite">'
                   f'<rect x="0" y="-18" width="{size}" height="18" fill="{acc}" opacity=".10"/>'
                   f'<rect x="0" y="0" width="{size}" height="1.2" fill="{acc}"/></g></g>')
    out.append(text(12*s, 24*s, number, size=15*s, fill=t["ink"], weight=600))
    if group:
        out.append(text(size - 18*s, 30*s, group, size=11*s, fill=acc, anchor="end", ls=1, weight=600))
    out.append(text(size/2, 116*s, symbol, cls="s", size=86*s, fill=t["ink"], weight=800, anchor="middle", ls=-2*s))
    if name:
        out.append(text(size/2, 146*s, name, size=12*s, fill=t["ink"], anchor="middle", ls=.5))
    if mass:
        out.append(text(size/2, 164*s, mass, size=10.5*s, fill=t["muted"], anchor="middle"))
    out.append('</g>')
    return "".join(out)


def pill(x, y, label, t, acc=None, dot=False):
    pad = 12
    w = mono_w(label, 10.5) + pad*2 + (14 if dot else 0)
    out = [f'<rect x="{x}" y="{y}" width="{w:.1f}" height="24" rx="12" fill="{t["bg"]}" stroke="{t["line"]}"/>']
    tx = x + pad
    if dot:
        out.append(f'<circle class="blink" cx="{x + pad + 3}" cy="{y + 12}" r="3.5" fill="{acc}"/>')
        tx += 14
    out.append(text(tx, y + 16, label, size=10.5, fill=t["ink"], ls=.6))
    return "".join(out), w


# ---------------------------------------------------------------- HERO ----
def hero(cfg, theme):
    t = THEMES[theme]
    p = cfg["project"]
    gname, ad, al = GROUPS[p["group"]]
    acc = ad if theme == "dark" else al
    H = 320
    b = [panel(12, 12, W - 24, H - 24, t, "hg")]
    code = f'KT-{p["group"]}-{p["number"]}'

    # meta bar
    b.append(text(40, 44, "KAANTIUM — TEKNİK VERİ SAYFASI", size=10.5, fill=t["muted"], ls=2.2))
    b.append(text(W - 40, 44, f'{code}  /  REV {p["rev"]}  /  {p["year"]}', size=10.5, fill=t["muted"], ls=1.6, anchor="end"))
    b.append(f'<path d="M40 58 H{W-40}" stroke="{t["line"]}"/>')
    b.append(f'<path d="M40 58 H120" stroke="{acc}" stroke-width="2"/>')

    # element tile
    b.append(element_tile(40, 80, 176, p["number"], p["symbol"], p["name"], p["rev"],
                          p["group"], t, acc, animate=True, uid="hero"))

    # title block
    b.append(text(246, 150, p["name"], cls="s", size=74, fill=t["ink"], weight=800, ls=-3))
    b.append(text(250, 190, p["tagline"], cls="s", size=21, fill=t["ink"], weight=500, ls=-.3))
    b.append(text(250, 220, p["stack"], size=12, fill=t["muted"], ls=.4))

    # status pills
    x = 248
    seg, w = pill(x, 236, p["status"], t, acc, dot=True)
    b.append(seg); x += w + 8
    for lab in p.get("pills", []):
        seg, w = pill(x, 236, lab, t)
        b.append(seg); x += w + 8

    # atom motif (brand signature, identical on every project)
    cx, cy, rx, ry = 772, 168, 70, 22
    b.append(f'<defs><radialGradient id="glow"><stop offset="0" stop-color="{acc}" stop-opacity=".55"/>'
             f'<stop offset="1" stop-color="{acc}" stop-opacity="0"/></radialGradient></defs>')
    b.append(f'<circle cx="{cx}" cy="{cy}" r="38" fill="url(#glow)"/>')
    b.append(f'<g style="transform-origin:{cx}px {cy}px;animation:spin 40s linear infinite">'
             f'<circle cx="{cx}" cy="{cy}" r="92" stroke="{t["faint"]}" stroke-dasharray="1 7" stroke-linecap="round"/></g>')
    orbit = f"M{-rx} 0 a{rx} {ry} 0 1 0 {2*rx} 0 a{rx} {ry} 0 1 0 {-2*rx} 0"
    for i, (ang, dur) in enumerate(((0, "3.2s"), (60, "4.4s"), (120, "5.6s"))):
        b.append(f'<g transform="translate({cx} {cy}) rotate({ang})">'
                 f'<ellipse rx="{rx}" ry="{ry}" stroke="{t["line"] if theme=="light" else t["faint"]}"/>'
                 f'<circle r="3.4" fill="{t["ink"]}"><animateMotion dur="{dur}" repeatCount="indefinite" '
                 f'path="{orbit}" begin="-{i*1.1}s"/></circle></g>')
    b.append(f'<circle cx="{cx}" cy="{cy}" r="7" fill="{acc}"/>')

    # foot bar
    b.append(f'<path d="M40 {H-46} H{W-40}" stroke="{t["line"]}"/>')
    b.append(text(40, H - 28, f'GRUP / {gname}', size=9.5, fill=t["muted"], ls=1.6))
    b.append(text(W/2, H - 28, "HER PROJE BİR ELEMENT", size=9.5, fill=t["faint"], ls=3, anchor="middle"))
    b.append(text(W - 40, H - 28, f'DOK. {p["symbol"].upper()}-{p["number"]}', size=9.5, fill=t["muted"], ls=1.6, anchor="end"))
    return svg(W, H, "".join(b))


# ----------------------------------------------------------------- NAV ----
def nav_chip(i, sec, cfg, theme):
    t = THEMES[theme]
    _, ad, al = GROUPS[cfg["project"]["group"]]
    acc = ad if theme == "dark" else al
    num, lab = f"{i+1:02d}", sec["title"].upper()
    w = int(18 + mono_w(num, 11) + 10 + mono_w(lab, 11) + 16)
    h = 34
    b = [f'<rect x=".5" y=".5" width="{w-1}" height="{h-1}" fill="{t["panel"]}" stroke="{t["line"]}"/>',
         f'<rect x=".5" y=".5" width="3" height="{h-1}" fill="{acc}"/>',
         text(16, 21.5, num, size=11, fill=acc, weight=600),
         text(16 + mono_w(num, 11) + 10, 21.5, lab, size=11, fill=t["ink"], ls=.8)]
    return svg(w, h, "".join(b))


# ------------------------------------------------------------- SECTION ----
def section(i, sec, cfg, theme):
    t = THEMES[theme]
    _, ad, al = GROUPS[cfg["project"]["group"]]
    acc = ad if theme == "dark" else al
    H = 64
    b = [text(0, 34, f"/{i+1:02d}", size=15, fill=acc, weight=600),
         text(54, 36, sec["title"], cls="s", size=27, fill=t["ink"], weight=750, ls=-.6),
         text(W, 34, f'{sec["en"]}  ·  {cfg["project"]["symbol"].upper()}-{cfg["project"]["number"]}', size=10, fill=t["muted"], ls=2, anchor="end")]
    y = 52
    b.append(f'<path d="M0 {y} H{W}" stroke="{t["line"]}"/>')
    ticks = []
    for x in range(0, W + 1, 8):
        hgt = 7 if x % 80 == 0 else (4 if x % 40 == 0 else 2)
        ticks.append(f"M{x + .5} {y} v{hgt}")
    b.append(f'<path d="{" ".join(ticks)}" stroke="{t["faint"]}" opacity=".7"/>')
    b.append(f'<path d="M0 {y} H48" stroke="{acc}" stroke-width="2"/>')
    return svg(W, H, "".join(b))


# --------------------------------------------------------------- STATS ----
def stats(cfg, theme):
    t = THEMES[theme]
    _, ad, al = GROUPS[cfg["project"]["group"]]
    acc = ad if theme == "dark" else al
    items = cfg["stats"]
    n, gap, H = len(items), 12, 118
    tw = (W - gap * (n - 1)) / n
    b = []
    for i, s in enumerate(items):
        x = i * (tw + gap)
        b.append(f'<rect x="{x+.5}" y=".5" width="{tw-1}" height="{H-1}" fill="{t["panel"]}" stroke="{t["line"]}"/>')
        b.append(f'<path d="M{x+.5} 14 V.5 H{x+14}" stroke="{acc}" stroke-width="2"/>')
        b.append(text(x + tw - 14, 22, f"{chr(65+i)}{i+1}", size=9, fill=t["faint"], anchor="end", ls=1))
        size = 40 if len(s["value"]) <= 4 else 30
        b.append(text(x + 18, 70, s["value"], cls="s", size=size, fill=t["ink"], weight=800, ls=-1.2))
        vw = len(s["value"]) * size * 0.56
        b.append(text(x + 18 + vw + 8, 70, s["unit"], size=11, fill=acc, weight=600, ls=1))
        b.append(text(x + 18, 98, s["label"], size=10.5, fill=t["muted"]))
    return svg(W, H, "".join(b))


# ---------------------------------------------------------------- FLOW ----
def flow(cfg, theme):
    t = THEMES[theme]
    _, ad, al = GROUPS[cfg["project"]["group"]]
    acc = ad if theme == "dark" else al
    f = cfg["flow"]
    nodes, below = f["nodes"], f.get("below", [])
    n = len(nodes)
    pad, nw, nh, top = 36, 132, 82, 52
    gap = (W - 2*pad - n*nw) / (n - 1)
    H = 322 if below else 200
    b = [panel(12, 8, W - 24, H - 16, t, "fg")]
    b.append(f'<defs><marker id="ah" viewBox="0 0 8 8" refX="7" refY="4" markerWidth="7" markerHeight="7" orient="auto-start-reverse">'
             f'<path d="M0 0 L8 4 L0 8 z" fill="{acc}"/></marker></defs>')
    b.append(text(36, 36, "SİNYAL AKIŞI", size=9.5, fill=t["muted"], ls=2))

    def node(x, y, nd, idx, hot=False):
        o = [f'<rect x="{x}" y="{y}" width="{nw}" height="{nh}" fill="{t["bg"]}" stroke="{acc if hot else t["line"]}"/>']
        o.append(text(x + 12, y + 20, f'{idx} · {nd["tag"]}', size=9, fill=acc if hot else t["muted"], ls=1.2))
        o.append(text(x + 12, y + 48, nd["title"], cls="s", size=19, fill=t["ink"], weight=700, ls=-.4))
        o.append(text(x + 12, y + 68, nd["sub"], size=9.5, fill=t["muted"]))
        return "".join(o)

    xs = [pad + i*(nw + gap) for i in range(n)]
    cy = top + nh/2
    for i in range(n - 1):
        x1, x2 = xs[i] + nw, xs[i+1]
        b.append(f'<path class="flow" d="M{x1+4} {cy} H{x2-6}" stroke="{acc}" stroke-width="1.5" marker-end="url(#ah)"/>')
    # travelling pulse across the main bus
    b.append(f'<circle r="4" fill="{acc}"><animateMotion dur="3.2s" repeatCount="indefinite" '
             f'path="M{xs[0]+nw} {cy} H{xs[-1]}" keyPoints="0;1" keyTimes="0;1" calcMode="linear"/>'
             f'<animate attributeName="opacity" values="0;1;1;0" keyTimes="0;.08;.9;1" dur="3.2s" repeatCount="indefinite"/></circle>')
    for i, nd in enumerate(nodes):
        b.append(node(xs[i], top, nd, f"{i+1:02d}", hot=(i == 0)))

    by = top + nh + 56
    for j, bl in enumerate(below):
        x = xs[bl["at"]]
        mx = x + nw/2
        y1, y2 = top + nh + 4, by - 6
        if bl["dir"] == "both":
            b.append(f'<path class="flow" d="M{mx} {y1} V{y2}" stroke="{acc}" stroke-width="1.5" marker-start="url(#ah)" marker-end="url(#ah)"/>')
        elif bl["dir"] == "up":
            b.append(f'<path class="flow" d="M{mx} {by-4} V{top+nh+6}" stroke="{acc}" stroke-width="1.5" marker-end="url(#ah)"/>')
        else:
            b.append(f'<path class="flow" d="M{mx} {y1} V{y2}" stroke="{acc}" stroke-width="1.5" marker-end="url(#ah)"/>')
        b.append(node(x, by, bl, f"{n+j+1:02d}"))

    if f.get("note"):
        b.append(text(36, H - 26, f["note"], size=10, fill=t["muted"]))
    return svg(W, H, "".join(b))


# ------------------------------------------------------------- PIN MAP ----
def pinmap(cfg, theme):
    t = THEMES[theme]
    _, ad, al = GROUPS[cfg["project"]["group"]]
    acc = ad if theme == "dark" else al
    pm = cfg["pinmap"]
    mods, rows = pm["modules"], pm["rows"]
    rh, hh, pad = 28, 52, 28
    H = hh + len(rows)*rh + 64
    c0 = 150
    cw = (W - 2*pad - c0) / len(mods)
    b = [panel(12, 8, W - 24, H - 16, t, "pg")]
    y0 = 24 + hh
    b.append(text(pad + 8, 52, "ESP32 PIN", size=9.5, fill=t["muted"], ls=2))
    for j, m in enumerate(mods):
        x = pad + c0 + j*cw
        b.append(text(x + cw/2, 52, m, size=10, fill=t["ink"], anchor="middle", ls=1.2, weight=600))
    b.append(f'<path d="M{pad} {y0-8} H{W-pad}" stroke="{t["line"]}"/>')
    for i, r in enumerate(rows):
        y = y0 + i*rh
        if r.get("power") and not rows[i-1].get("power"):
            b.append(f'<path d="M{pad} {y-3} H{W-pad}" stroke="{t["line"]}" stroke-dasharray="2 4"/>')
        if i % 2 == 0:
            b.append(f'<rect x="{pad}" y="{y-2}" width="{W-2*pad}" height="{rh-4}" fill="{t["cell"]}" opacity=".7"/>')
        b.append(text(pad + 8, y + 15, r["pin"], size=11.5, fill=t["ink"], weight=600))
        b.append(text(pad + 82, y + 15, r["role"], size=9, fill=t["muted"]))
        filled = [j for j, c in enumerate(r["cells"]) if c]
        if len(filled) > 1 and not r.get("power"):  # shared bus line
            xa = pad + c0 + filled[0]*cw + cw/2
            xb = pad + c0 + filled[-1]*cw + cw/2
            b.append(f'<path class="flow" d="M{xa} {y+11} H{xb}" stroke="{acc}" opacity=".55"/>')
        for j, c in enumerate(r["cells"]):
            cx = pad + c0 + j*cw + cw/2
            if c:
                tw = mono_w(c, 10) + 18
                col = t["muted"] if r.get("power") else acc
                b.append(f'<rect x="{cx - tw/2:.1f}" y="{y+1}" width="{tw:.1f}" height="20" fill="{t["bg"]}" stroke="{col}"/>')
                b.append(text(cx, y + 15, c, size=10, fill=t["ink"], anchor="middle", weight=500))
            else:
                b.append(f'<circle cx="{cx}" cy="{y+11}" r="1.4" fill="{t["faint"]}"/>')
    if pm.get("note"):
        b.append(text(pad + 8, H - 30, pm["note"], size=9.5, fill=t["muted"]))
    return svg(W, H, "".join(b))


# -------------------------------------------------------------- FOOTER ----
def footer(cfg, theme):
    t = THEMES[theme]
    p = cfg["project"]
    _, ad, al = GROUPS[p["group"]]
    acc = ad if theme == "dark" else al
    H = 150
    b = [panel(12, 12, W - 24, H - 24, t, "ftg")]
    b.append(element_tile(40, 38, 74, "00", "Kt", None, None, None, t, t["ink"]))
    b.append(text(132, 70, "KAANTIUM", cls="s", size=28, fill=t["ink"], weight=800, ls=7))
    b.append(text(134, 94, "Her proje bir element.", size=11, fill=t["muted"]))
    b.append(text(134, 110, f'{p["symbol"]}-{p["number"]} · {p["name"]} · © {p["year"]}', size=9.5, fill=t["faint"], ls=.6))

    roster = cfg.get("roster", [])
    ts, g = 46, 6
    x = W - 40 - len(roster)*ts - (len(roster)-1)*g
    b.append(text(x, 36, "PERİYODİK TABLO", size=9, fill=t["muted"], ls=2))
    for r in roster:
        y = 46
        if r.get("symbol"):
            ra = GROUPS[r["group"]][1 if theme == "dark" else 2]
            current = r["symbol"] == p["symbol"]
            b.append(f'<rect x="{x}" y="{y}" width="{ts}" height="{ts}" fill="{ra if current else t["bg"]}" stroke="{ra}"/>')
            ink = t["bg"] if current else t["ink"]
            b.append(text(x + 5, y + 12, r["number"], size=8, fill=ink))
            b.append(text(x + ts/2, y + 34, r["symbol"], cls="s", size=19, fill=ink, weight=800, anchor="middle"))
        else:
            b.append(f'<rect x="{x}" y="{y}" width="{ts}" height="{ts}" stroke="{t["faint"]}" stroke-dasharray="2 3"/>')
            b.append(text(x + 5, y + 12, r["number"], size=8, fill=t["faint"]))
            b.append(text(x + ts/2, y + 32, "?", cls="s", size=16, fill=t["faint"], anchor="middle"))
        x += ts + g
    b.append(text(W - 40, 112, "yeni elementler sentezleniyor…", size=9, fill=t["faint"], anchor="end", cls="m blink"))
    return svg(W, H, "".join(b))


# ------------------------------------------------------------ FEATURES ----
ICONS = {
    "rfid":    '<circle cx="20" cy="20" r="3" fill="{a}"/><path d="M12 12a11 11 0 0 0 0 16M28 12a11 11 0 0 1 0 16M7 7a18 18 0 0 0 0 26M33 7a18 18 0 0 1 0 26" stroke="{a}" stroke-width="1.8" stroke-linecap="round"/>',
    "audio":   '<path d="M6 15h6l8-7v24l-8-7H6z" stroke="{a}" stroke-width="1.8" stroke-linejoin="round"/><path d="M26 14a8 8 0 0 1 0 12M30 9a14 14 0 0 1 0 22" stroke="{a}" stroke-width="1.8" stroke-linecap="round"/>',
    "touch":   '<rect x="4" y="7" width="32" height="22" rx="2" stroke="{a}" stroke-width="1.8"/><circle cx="20" cy="18" r="3" fill="{a}"/><circle cx="20" cy="18" r="7" stroke="{a}" stroke-opacity=".45"/><path d="M14 34h12" stroke="{a}" stroke-width="1.8" stroke-linecap="round"/>',
    "battery": '<rect x="4" y="12" width="28" height="16" rx="2" stroke="{a}" stroke-width="1.8"/><path d="M35 17v6" stroke="{a}" stroke-width="2.4" stroke-linecap="round"/><path d="M19 14l-4 7h6l-4 7" stroke="{a}" stroke-width="1.8" stroke-linejoin="round" stroke-linecap="round"/>',
    "shield":  '<path d="M20 5l13 5v9c0 8-6 13-13 16C13 32 7 27 7 19v-9z" stroke="{a}" stroke-width="1.8" stroke-linejoin="round"/><path d="M14 20l4 4 8-8" stroke="{a}" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"/>',
    "plus":    '<rect x="5" y="5" width="13" height="13" stroke="{a}" stroke-width="1.8"/><rect x="22" y="5" width="13" height="13" stroke="{a}" stroke-width="1.8"/><rect x="5" y="22" width="13" height="13" stroke="{a}" stroke-width="1.8"/><path d="M28.5 23v11M23 28.5h11" stroke="{a}" stroke-width="1.8" stroke-linecap="round"/>',
}


def features(cfg, theme):
    t = THEMES[theme]
    _, ad, al = GROUPS[cfg["project"]["group"]]
    acc = ad if theme == "dark" else al
    items = cfg["features"]
    cols = 3
    rows = (len(items) + cols - 1) // cols
    ch, gap = 96, 0
    H = 40 + rows * ch + 20
    cw = (W - 24 - 48) / cols
    b = [panel(12, 8, W - 24, H - 16, t, "feg")]
    b.append(text(36, 36, "ÖNE ÇIKANLAR", size=9.5, fill=t["muted"], ls=2))
    for i, f in enumerate(items):
        r, c = divmod(i, cols)
        x, y = 36 + c * cw, 52 + r * ch
        if c > 0:
            b.append(f'<path d="M{x - 8} {y + 6} V{y + ch - 18}" stroke="{t["line"]}"/>')
        if r > 0:
            b.append(f'<path d="M{x} {y - 8} H{x + cw - 24}" stroke="{t["line"]}"/>')
        b.append(f'<g transform="translate({x + 4} {y + 8})">{ICONS[f["icon"]].format(a=acc)}</g>')
        b.append(text(x + 60, y + 24, f["title"], cls="s", size=16, fill=t["ink"], weight=700, ls=-.2))
        b.append(text(x + 60, y + 44, f["desc"], size=10, fill=t["muted"]))
        if f.get("desc2"):
            b.append(text(x + 60, y + 59, f["desc2"], size=10, fill=t["muted"]))
    return svg(W, H, "".join(b))


# ---------------------------------------------------------- CHARACTERS ----
def characters(cfg, theme):
    import base64
    t = THEMES[theme]
    _, ad, al = GROUPS[cfg["project"]["group"]]
    acc = ad if theme == "dark" else al
    items = cfg["characters"]
    n, gap = len(items), 12
    cw = (W - gap * (n - 1)) / n
    H = cw + 92
    b = []
    for i, c in enumerate(items):
        x = i * (cw + gap)
        with open(os.path.join(HERE, c["image"]), "rb") as fh:
            data = base64.b64encode(fh.read()).decode()
        b.append(f'<rect x="{x + .5}" y=".5" width="{cw - 1}" height="{H - 1}" fill="{t["panel"]}" stroke="{t["line"]}"/>')
        b.append(f'<image x="{x + 8}" y="8" width="{cw - 16}" height="{cw - 16}" href="data:image/png;base64,{data}" preserveAspectRatio="xMidYMid slice"/>')
        b.append(f'<rect x="{x + 8.5}" y="8.5" width="{cw - 17}" height="{cw - 17}" stroke="{t["line"]}"/>')
        # mini element badge
        bx, by = x + 16, 16
        b.append(f'<rect x="{bx}" y="{by}" width="40" height="40" fill="{t["bg"]}" stroke="{acc}"/>')
        b.append(text(bx + 4, by + 10, c["number"], size=7.5, fill=t["muted"]))
        b.append(text(bx + 20, by + 31, c["symbol"], cls="s", size=17, fill=t["ink"], weight=800, anchor="middle"))
        y = cw + 8
        b.append(text(x + 14, y + 28, c["name"], cls="s", size=16, fill=t["ink"], weight=700, ls=-.3))
        b.append(f'<path d="M{x + 14} {y + 42} H{x + cw - 14}" stroke="{t["line"]}"/>')
        b.append(text(x + 14, y + 62, f'{c["tracks"]} BÖLÜM', size=9.5, fill=acc, weight=600, ls=1))
        b.append(text(x + cw - 14, y + 62, c["folder"], size=9.5, fill=t["muted"], anchor="end"))
    return svg(W, H, "".join(b))


# --------------------------------------------------------------- SPECS ----
def specs(cfg, theme):
    t = THEMES[theme]
    p = cfg["project"]
    _, ad, al = GROUPS[p["group"]]
    acc = ad if theme == "dark" else al
    sp = cfg["specs"]
    rows = sp["rows"]
    half = (len(rows) + 1) // 2
    rh = 34
    H = 70 + half * rh + (64 if sp.get("box") else 20) + (18 if sp.get("note") else 0)
    b = [panel(12, 8, W - 24, H - 16, t, "spg")]
    b.append(text(36, 36, "TEKNİK ÖZELLİKLER", size=9.5, fill=t["muted"], ls=2))
    b.append(text(W - 36, 36, f'{p["symbol"].upper()}-{p["number"]} / REV {p["rev"]}', size=9.5, fill=t["muted"], ls=1.6, anchor="end"))
    colw = (W - 72 - 32) / 2
    for i, (k, v) in enumerate(rows):
        c, r = divmod(i, half)
        x, y = 36 + c * (colw + 32), 56 + r * rh
        b.append(f'<path d="M{x} {y + rh} H{x + colw}" stroke="{t["line"]}"/>')
        b.append(text(x, y + 22, k.upper(), size=9.5, fill=t["muted"], ls=1.2))
        b.append(text(x + colw, y + 22, v, cls="s", size=14, fill=t["ink"], weight=600, anchor="end"))
    y = 56 + half * rh
    if sp.get("box"):
        y += 22
        b.append(text(36, y + 14, "KUTU İÇERİĞİ", size=9.5, fill=acc, ls=1.6, weight=600))
        x = 150
        for item in sp["box"]:
            w = mono_w(item, 10.5) + 24
            b.append(f'<rect x="{x}" y="{y}" width="{w:.1f}" height="22" fill="{t["bg"]}" stroke="{t["line"]}"/>')
            b.append(text(x + 12, y + 15, item, size=10.5, fill=t["ink"]))
            x += w + 8
        y += 22
    if sp.get("note"):
        b.append(text(36, y + 26, sp["note"], size=9, fill=t["faint"]))
    return svg(W, H, "".join(b))


# ---------------------------------------------------------------- MAIN ----
def main():
    with open(os.path.join(HERE, "project.json"), encoding="utf-8") as fh:
        cfg = json.load(fh)
    os.makedirs(OUT, exist_ok=True)
    jobs = {"hero": lambda th: hero(cfg, th), "footer": lambda th: footer(cfg, th)}
    if cfg.get("stats"):
        jobs["stats"] = lambda th: stats(cfg, th)
    if cfg.get("flow"):
        jobs["flow"] = lambda th: flow(cfg, th)
    for key, fn in (("features", features), ("characters", characters), ("specs", specs)):
        if cfg.get(key):
            jobs[key] = (lambda f: lambda th: f(cfg, th))(fn)
    if cfg.get("pinmap"):
        jobs["pinmap"] = lambda th: pinmap(cfg, th)
    for i, sec in enumerate(cfg["sections"]):
        jobs[f"nav-{sec['id']}"] = (lambda i, s: lambda th: nav_chip(i, s, cfg, th))(i, sec)
        jobs[f"sec-{sec['id']}"] = (lambda i, s: lambda th: section(i, s, cfg, th))(i, sec)
    for name, fn in jobs.items():
        for th in THEMES:
            with open(os.path.join(OUT, f"{name}-{th}.svg"), "w", encoding="utf-8", newline="\n") as fh:
                fh.write(fn(th))
    print(f"{len(jobs)*2} SVG -> {os.path.relpath(OUT)}")


if __name__ == "__main__":
    main()
