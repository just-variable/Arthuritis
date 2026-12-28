"""Keeps the Release folder of a second PC the same as the one on this PC.

    python sync_release.py host      on the PC that builds the editor
    python sync_release.py client    on the PC that receives the files

The host's network address comes from --address, or from a file named
sync_address.txt next to this script (not in git, as it differs per setup).

Changes only go from host to client. Needs nothing but Python 3.8 or newer.
"""
import argparse
import hashlib
import json
import os
import shutil
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

PORT = 8765
CHECK_EVERY = 2  # seconds

# Settings that belong to one PC (window positions, project paths): never copied.
NOT_SYNCED = {"arthuritis-windows.ini", "projectpaths.txt"}

STATE_FILE = ".sync-state.json"  # client: which files came from the host
TEMP_SUFFIX = ".sync-part"

HERE = Path(__file__).resolve().parent
ADDRESS_FILE = HERE / "sync_address.txt"


def log(text):
    print(time.strftime("%H:%M:%S"), text, flush=True)


def hash_file(path, cache):
    """SHA-256 of a file, only read again when its size or date changed."""
    info = path.stat()
    key = (info.st_size, info.st_mtime_ns)
    if path not in cache or cache[path][0] != key:
        digest = hashlib.sha256()
        with open(path, "rb") as f:
            for block in iter(lambda: f.read(1 << 20), b""):
                digest.update(block)
        cache[path] = (key, digest.hexdigest())
    return cache[path][1]


# ---------------------------------------------------------------- host

def list_files(folder, cache):
    """{relative path: hash}. The hash is None while a file is being written."""
    files = {}

    def stop(error):  # an unreadable folder must not look like deleted files
        raise error

    for parent, _, names in os.walk(folder, onerror=stop):
        for name in names:
            if name.lower() in NOT_SYNCED or name == STATE_FILE or name.endswith(TEMP_SUFFIX):
                continue
            path = Path(parent, name)
            relative = path.relative_to(folder).as_posix()
            try:
                fresh = abs(time.time() - path.stat().st_mtime) < CHECK_EVERY
                files[relative] = None if fresh else hash_file(path, cache)
            except FileNotFoundError:
                pass
            except OSError:
                files[relative] = None
    return files


def run_host(folder, address, port):
    cache = {}
    seen = set()

    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            if self.client_address[0] not in seen:
                seen.add(self.client_address[0])
                log("Connected: " + self.client_address[0])
            try:
                files = list_files(folder, cache)
            except OSError as error:
                self.send_error(503, "Release folder not readable")
                log("Cannot read the folder: %s" % error)
                return
            if self.path == "/list":
                data = json.dumps(files).encode()
                self.send_response(200)
                self.send_header("Content-Length", str(len(data)))
                self.end_headers()
                self.wfile.write(data)
                return
            # Only files on the list are ever sent, so nothing outside the folder.
            name = urllib.parse.unquote(self.path[len("/file/"):])
            if not self.path.startswith("/file/") or not files.get(name):
                self.send_error(404)
                return
            try:
                source = open(folder / name, "rb")
            except OSError:
                self.send_error(503)
                return
            with source:
                self.send_response(200)
                self.send_header("Content-Length", str(os.fstat(source.fileno()).st_size))
                self.end_headers()
                shutil.copyfileobj(source, self.wfile, 1 << 20)
            log("Sent " + name)

        def log_message(self, *args):
            pass

    class Server(ThreadingHTTPServer):
        allow_reuse_address = False  # otherwise Windows lets two hosts share the port
        daemon_threads = True

        def handle_error(self, request, client_address):
            log("Connection to %s was interrupted." % client_address[0])

    if not folder.is_dir():
        raise FileNotFoundError("Folder not found: %s" % folder)
    warned = False
    while True:
        try:
            server = Server((address, port), Handler)
            break
        except OSError as error:
            if not warned:
                log("Cannot use %s:%s yet (%s)." % (address, port, error))
                log("Is the cable plugged in, or is the host already running? Trying again...")
                warned = True
            time.sleep(5)
    log("Host ready on %s:%s" % (address, port))
    log("Sharing %s" % folder)
    server.serve_forever()


# -------------------------------------------------------------- client

def safe_path(folder, name):
    path = (folder / name).resolve()
    if folder not in path.parents:
        raise ValueError("Unexpected file name from host: %s" % name)
    return path


def download(opener, base, name, wanted, path):
    path.parent.mkdir(parents=True, exist_ok=True)
    part = path.with_name(path.name + TEMP_SUFFIX)
    try:
        with opener.open(base + "/file/" + urllib.parse.quote(name), timeout=15) as reply:
            with open(part, "wb") as f:
                shutil.copyfileobj(reply, f, 1 << 20)
        if hash_file(part, {}) != wanted:
            return False  # changed while it was being sent; next round gets it
        os.replace(part, path)
        return True
    finally:
        if part.exists():
            part.unlink()


def sync_once(opener, base, folder, cache, blocked):
    """Brings the folder up to date once. Returns the number of changes."""
    with opener.open(base + "/list", timeout=15) as reply:
        files = json.load(reply)
    state_path = folder / STATE_FILE
    try:
        synced = set(json.loads(state_path.read_text("utf-8")))
    except (OSError, ValueError):
        synced = set()
    before = set(synced)
    changes = 0

    def in_use(name):
        if name not in blocked:
            blocked.add(name)
            log("%s is in use. Close the editor and it will be updated." % name)

    for name, wanted in files.items():
        if wanted is None:
            continue
        path = safe_path(folder, name)
        try:
            if not path.exists() or hash_file(path, cache) != wanted:
                if path.exists():
                    open(path, "r+b").close()  # fails here if the file is in use
                if not download(opener, base, name, wanted, path):
                    continue
                changes += 1
                log("Updated " + name)
            blocked.discard(name)
            synced.add(name)
        except PermissionError:
            in_use(name)

    # Only files that came from the host are removed, never the client's own.
    for name in sorted(synced - set(files)):
        try:
            path = safe_path(folder, name)
            if path.exists():
                path.unlink()
                changes += 1
                log("Removed " + name)
            blocked.discard(name)
            synced.discard(name)
        except PermissionError:
            in_use(name)

    if synced != before:
        state_path.write_text(json.dumps(sorted(synced)), "utf-8")
    return changes


def run_client(folder, address, port):
    folder.mkdir(parents=True, exist_ok=True)
    base = "http://%s:%s" % (address, port)
    opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))
    cache, blocked = {}, set()
    connected = None
    log("Receiving into %s" % folder)
    while True:
        try:
            changes = sync_once(opener, base, folder, cache, blocked)
            if not connected:
                log("Connected to host.")
            if (changes or not connected) and not blocked:
                log("Up to date. Waiting for changes...")
            connected = True
        except urllib.error.HTTPError:
            pass  # the host is busy with that file or folder; try again
        except (OSError, ValueError) as error:
            if connected is not False:
                log("No sync with host %s (%s). Trying again..." % (base, error))
            connected = False
        time.sleep(CHECK_EVERY)


def main():
    # In the project the script is in arthuritis/tools; elsewhere it stands alone.
    project = HERE.parent.parent
    in_project = (project / "Arthuritis.vcxproj").exists()
    default_folder = (project if in_project else HERE) / "Release"

    parser = argparse.ArgumentParser(description="Sync the Release folder to a second PC.")
    parser.add_argument("mode", choices=["host", "client"])
    parser.add_argument("--folder", type=Path, default=default_folder,
                        help="folder to share or to receive into (default: %(default)s)")
    parser.add_argument("--address", help="address of the host, in both modes (default: read from sync_address.txt)")
    parser.add_argument("--port", type=int, default=PORT)
    args = parser.parse_args()
    address = args.address
    if not address:
        if not ADDRESS_FILE.exists():
            raise FileNotFoundError("Give --address, or put the host's address in %s" % ADDRESS_FILE)
        address = ADDRESS_FILE.read_text("utf-8-sig").strip()
    os.system("title Release sync - " + args.mode)
    run = run_host if args.mode == "host" else run_client
    run(args.folder.resolve(), address, args.port)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
    except Exception as problem:
        # Keep the window of a shortcut open so the message can be read.
        log("Stopped: %r" % problem)
        input("Press Enter to close.")
        sys.exit(1)
