# Sunrise documentation (backup)

An offline copy of the documentation and guides on [projectsunrise.dev](https://projectsunrise.dev/),
converted to Markdown. Taken on 2026-12-10. The website is the source of truth; this copy can be
out of date.

- [Reference](reference/README.md): mission scripting, Sunrise, Sunrise Studio, Destiny 2 and Destiny 1
  ([projectsunrise.dev/docs](https://projectsunrise.dev/docs/))
- [Guides](guides/README.md): installing Sunrise and Sunrise Studio, Windows security
  ([projectsunrise.dev/guides](https://projectsunrise.dev/guides/))

Each page starts with a comment naming the page it was copied from. Links between pages point at
the local copies; links to other parts of the site, such as the FAQ, point at the website.

Content by stanuwu and the Sunrise contributors; see the site's
[imprint](https://projectsunrise.dev/imprint/) for credits.

## Updating

From the repository root:

```
pip install beautifulsoup4
python tools/mirror_docs.py website-docs
```

It needs pandoc on PATH. It replaces `reference/`, `guides/` and `_images/` and keeps this file.
