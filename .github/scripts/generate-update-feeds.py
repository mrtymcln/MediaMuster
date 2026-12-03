"""Generate both manual-publication feeds from a tagged build's final Mac DMG."""

import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET


def render_release_notes(version):
    source = Path(__file__).resolve().parents[2] / "docs" / "releases" / f"{version}.md"
    if not source.is_file():
        sys.exit(f"Missing release notes. Add docs/releases/{version}.md before tagging this version.")
    markdown = source.read_text(encoding="utf-8")

    # macOS ships RDoc. Render HTML at build time for both updaters, including on Big Sur.
    result = subprocess.run(
        ["/usr/bin/rdoc", "--pipe", "--markup=markdown"],
        input=markdown, stdout=subprocess.PIPE, encoding="utf-8", check=True,
    )
    return result.stdout.strip()


def main(generator, version, base_url, feed_prefix):
    private_key = os.environ.pop("SPARKLE_PRIVATE", "").strip()
    if not private_key:
        sys.exit("Set SPARKLE_PRIVATE as a GitHub Actions repository secret or a local environment variable to sign update archives.")

    dmg = Path(f"MediaMuster-{version}-Mac.dmg").resolve(strict=True)
    download_prefix = f"{base_url.rstrip('/')}/"
    downloads_page = "https://martymclean.com/mediamuster/"
    namespace = "http://www.andymatuschak.org/xml-namespaces/sparkle"
    ns = {"sparkle": namespace}
    notes_html = render_release_notes(version)

    # Supply exactly the stapled DMG to Sparkle, even when rerunning a local build.
    with tempfile.TemporaryDirectory(dir=".") as staging:
        archives = Path(staging).resolve()
        os.link(dmg, archives / dmg.name)
        if notes_html:
            (archives / dmg.with_suffix(".html").name).write_text(notes_html, encoding="utf-8")
        subprocess.run(
            [generator, "--ed-key-file", "-", "--download-url-prefix", download_prefix,
             "--link", downloads_page, "--embed-release-notes", "--maximum-deltas", "0", str(archives)],
            input=private_key, text=True, check=True,
        )
        # generate_appcast names the XML after the SUFeedURL in the packaged app.
        mac_feed = archives / f"{feed_prefix}-Mac.xml"
        if not mac_feed.is_file():
            sys.exit(f"The packaged Mac app did not generate the expected feed: {mac_feed.name}")
        item = ET.parse(mac_feed).find("./channel/item")
        if item is None or item.findtext("sparkle:version", namespaces=ns) != version:
            sys.exit("Sparkle generated a different version from the release tag")
        if item.findtext("description", default="").strip() != notes_html:
            sys.exit("Sparkle's appcast notes do not match the release")
        enclosure = item.find("enclosure")
        if (enclosure is None or not enclosure.get(f"{{{namespace}}}edSignature")
                or enclosure.get("length") != str(dmg.stat().st_size)
                or enclosure.get("url") != download_prefix + dmg.name):
            sys.exit("Expected a signed enclosure for the final MediaMuster DMG")

        # WinSparkle opens the item link in the browser when there is no enclosure.
        ET.register_namespace("sparkle", namespace)
        rss = ET.Element("rss", version="2.0")
        channel = ET.SubElement(rss, "channel")
        ET.SubElement(channel, "title").text = "MediaMuster for Windows"
        ET.SubElement(channel, "link").text = downloads_page
        ET.SubElement(channel, "description").text = "MediaMuster portable releases"
        win_item = ET.SubElement(channel, "item")
        ET.SubElement(win_item, "title").text = f"MediaMuster {version}"
        ET.SubElement(win_item, f"{{{namespace}}}version").text = version
        ET.SubElement(win_item, "link").text = downloads_page
        if notes_html:
            ET.SubElement(win_item, "description").text = notes_html

        output = Path("update-feeds") / version
        output.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(mac_feed, output / mac_feed.name)
        ET.indent(rss)
        ET.ElementTree(rss).write(output / f"{feed_prefix}-Win.xml", encoding="utf-8", xml_declaration=True)


if __name__ == "__main__":
    main(*sys.argv[1:])
