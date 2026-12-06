"""Serve this project locally and open the default browser."""
from argparse import ArgumentParser
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from threading import Timer
import webbrowser

parser = ArgumentParser()
parser.add_argument("--port", type=int, default=8033)
parser.add_argument("--no-browser", action="store_true")
options = parser.parse_args()
address = f"http://localhost:{options.port}/"
handler = partial(SimpleHTTPRequestHandler, directory=Path(__file__).resolve().parent)

try:
    server = ThreadingHTTPServer(("127.0.0.1", options.port), handler)
except OSError as error:
    raise SystemExit(f"Could not start on port {options.port}: {error}. Try --port {options.port + 10}.") from error

with server:
    print(f"Open {address}  (Ctrl+C to stop)", flush=True)
    if not options.no_browser:
        opener = Timer(0.25, webbrowser.open, args=(address,))
        opener.daemon = True
        opener.start()
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass