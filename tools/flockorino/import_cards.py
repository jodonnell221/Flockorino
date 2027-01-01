#!/usr/bin/env python3
"""Adds Adapt Card Game cards to resources/adaptcards/catalog.json.

Reads collector pages and records every card whose page entry pairs a name with
an artwork link that serves a real image. Nothing is guessed from a card name.
Existing entries and hand-written aliases are kept.

    import_cards.py --user NAME [--user NAME ...] [--file saved.html ...]
"""

import argparse
import concurrent.futures
import html.parser
import json
import pathlib
import re
import urllib.parse
import urllib.request

SITE = "https://adapt-card-game.besthits.workers.dev"
CATALOG = pathlib.Path(__file__).parents[2] / "resources/adaptcards/catalog.json"
ID = re.compile(r"[a-z0-9_]+")


def fetch(url):
    request = urllib.request.Request(url, headers={"User-Agent": "card-catalog"})
    with urllib.request.urlopen(request, timeout=30) as response:
        return response.headers.get_content_type(), response.read()


class CardLinks(html.parser.HTMLParser):
    def __init__(self):
        super().__init__()
        self.cards = []

    def handle_starttag(self, tag, attrs):
        values = dict(attrs)
        name = (values.get("data-detail-name") or "").strip()
        art = urllib.parse.urlparse(values.get("data-detail-art") or "").path
        link = urllib.parse.urlparse(values.get("data-detail-href") or "").path
        art_id = art.removeprefix("/card-art/")
        card_id = link.removeprefix("/cards/")
        if name and art != art_id and ID.fullmatch(art_id):
            self.cards.append({
                "name": name,
                "id": card_id if ID.fullmatch(card_id) else art_id,
                "art": art_id,
                "set": (values.get("data-detail-category") or "").strip(),
                "aliases": [],
            })


def is_real_art(art_id):
    # Unknown art is a 404; a card without art is an SVG placeholder.
    try:
        content_type, _ = fetch(f"{SITE}/card-art/{art_id}")
    except OSError:
        return False
    return content_type in ("image/png", "image/jpeg", "image/webp")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--user", action="append", default=[])
    parser.add_argument("--file", action="append", default=[])
    args = parser.parse_args()

    pages = [pathlib.Path(f).read_text(encoding="utf-8") for f in args.file]
    for user in args.user:
        query = urllib.parse.urlencode({"user": user.lower()})
        pages.append(fetch(f"{SITE}/collector?{query}")[1].decode("utf-8"))

    old = json.loads(CATALOG.read_text(encoding="utf-8"))["cards"] if CATALOG.exists() else []
    cards = {(c["name"].casefold(), c["art"]): c for c in old}
    found = {}
    for page in pages:
        links = CardLinks()
        links.feed(page)
        for card in links.cards:
            key = (card["name"].casefold(), card["art"])
            if key not in cards:
                found.setdefault(key, card)

    arts = sorted({c["art"] for c in found.values()})
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        real = {a for a, ok in zip(arts, pool.map(is_real_art, arts)) if ok}
    cards.update({k: c for k, c in found.items() if c["art"] in real})

    ordered = sorted(cards.values(), key=lambda c: (c["name"].casefold(), c["art"]))
    lines = ",\n".join("    " + json.dumps(c, ensure_ascii=False) for c in ordered)
    CATALOG.write_text(f'{{\n  "version": 1,\n  "cards": [\n{lines}\n  ]\n}}\n', encoding="utf-8")
    print(f"{len(ordered)} cards ({len(ordered) - len(old)} new, {len(arts) - len(real)} without art)")


if __name__ == "__main__":
    main()
