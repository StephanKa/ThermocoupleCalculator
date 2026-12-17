"""Serve the built site locally with the correct MIME type for Mermaid modules."""

import http.server
import mimetypes
from functools import partial
from pathlib import Path

site = Path(__file__).resolve().parent.parent / "build" / "docs" / "html"
if not (site / "index.html").is_file():
    raise SystemExit(f"Documentation not built: {site}")

mimetypes.add_type("text/javascript", ".mjs")
handler = partial(http.server.SimpleHTTPRequestHandler, directory=str(site))
http.server.test(HandlerClass=handler, bind="127.0.0.1", port=8000)
