"""Keeps the Release folder of a second PC the same as the one on this PC.

    python sync_release.py host      on the PC that builds the editor
    python sync_release.py client    on the PC that receives the files

Works over a cable and over Wi-Fi: the client looks for the host in the local
network by itself. Both PCs need the same sync_address.txt next to this script
(not in git). It holds a secret key, which the host adds at its first start, and
optionally addresses of the host, one per line, that are preferred (the cable).

Changes only go from host to client. The client accepts files only from a host
with the same key. Nothing is encrypted. Needs only Python 3.8 or newer.
"""
import argparse
import hashlib
import hmac
import http.client
import ipaddress
import json
import os
import secrets
import shutil
import socket
import sys
import threading
import time
import urllib.error
import urllib.parse
import urllib.request
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

PORT = 8765
CHECK_EVERY = 2  # seconds
SEARCH_TIME = 1.5

# Settings that belong to one PC (window positions, project paths): never copied.
NOT_SYNCED = {"arthuritis-windows.ini", "projectpaths.txt"}

STATE_FILE = ".sync-state.json"  # client: which files came from the host
TEMP_SUFFIX = ".sync-part"
ANY = "0.0.0.0"  # host: listen on every network of this PC

HERE = Path(__file__).resolve().parent
ADDRESS_FILE = HERE / "sync_address.txt"


def log(text):
    print(time.strftime("%H:%M:%S"), text, flush=True)


def read_settings():
    """(addresses, key) from sync_address.txt. The key is None if there is none."""
    addresses, key = [], None
    if ADDRESS_FILE.exists():
        for line in ADDRESS_FILE.read_text("utf-8-sig").splitlines():
            words = line.split()
            if len(words) == 2 and words[0] == "key":
                key = words[1].encode()
            elif len(words) == 1:
                addresses.append(words[0])
    return addresses, key


def create_key():
    old = ADDRESS_FILE.read_text("utf-8-sig").rstrip() if ADDRESS_FILE.exists() else ""
    key = secrets.token_hex(16)
    ADDRESS_FILE.write_text((old + "\n" if old else "") + "key " + key + "\n", "utf-8")
    log("Made a new key. Copy %s to the other PC, next to the script." % ADDRESS_FILE)
    return key.encode()


def sign(key, purpose, data):
    return hmac.new(key, purpose + b":" + data, hashlib.sha256).hexdigest()


def signed_by(key, purpose, data, signature):
    return hmac.compare_digest(sign(key, purpose, data).encode(), signature.encode())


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


def answer_searches(address, port, key):
    """Tells clients that look for the host in the network where it is."""
    wrong = set()
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind((address, port))
        while True:
            try:
                data, sender = sock.recvfrom(1024)
                words = data.decode("ascii").split(" ")
                if len(words) != 3 or words[0] != "arthuritis-sync":
                    continue
                if signed_by(key, b"search", words[1].encode(), words[2]):
                    sock.sendto(sign(key, b"found", words[1].encode()).encode(), sender)
                elif sender[0] not in wrong:
                    wrong.add(sender[0])
                    log("%s has another key. Copy sync_address.txt to it again." % sender[0])
            except (OSError, ValueError):
                pass  # Windows reports clients that went away here


def run_host(folder, address, port, key):
    cache = {}
    seen = set()

    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            if not signed_by(key, b"ask", self.path.encode(), self.headers.get("X-Sync", "")):
                self.send_error(403)
                return
            if self.client_address[0] not in seen:
                seen.add(self.client_address[0])
                log("Connected: " + self.client_address[0])
            try:
                files = list_files(folder, cache)
            except OSError as error:
                self.send_error(503, "Release folder not readable")
                log("Cannot read the folder: %s" % error)
                return
            if self.path.startswith("/list/"):
                data = json.dumps(files).encode()
                self.send_response(200)
                # Signed with the client's random number, so an old list is no use.
                self.send_header("X-Sync", sign(key, b"list", self.path.encode() + data))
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

        def verify_request(self, request, client_address):
            return ipaddress.ip_address(client_address[0]).is_private  # never the internet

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
                log("Is the host already running? Trying again...")
                warned = True
            time.sleep(5)
    threading.Thread(target=answer_searches, args=(address, port, key), daemon=True).start()
    log("Host ready, over cable and Wi-Fi." if address == ANY else "Host ready on %s" % address)
    log("Sharing %s" % folder)
    server.serve_forever()


# -------------------------------------------------------------- client

def safe_path(folder, name):
    path = (folder / name).resolve()
    if folder not in path.parents:
        raise ValueError("Unexpected file name from host: %s" % name)
    return path


def find_host(addresses, port, key):
    """Asks the known addresses and every network of this PC. None if no answer."""
    number = secrets.token_hex(16)
    question = ("arthuritis-sync %s %s" % (number, sign(key, b"search", number.encode()))).encode()
    try:
        own = socket.gethostbyname_ex(socket.gethostname())[2]
    except OSError:
        own = []
    # One socket per network: Windows sends a broadcast into only one of them.
    socks, found = [], []
    try:
        for source, targets in [("", addresses)] + [(ip, ["255.255.255.255"]) for ip in own]:
            sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
            socks.append(sock)
            sock.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
            sock.setblocking(False)
            try:
                sock.bind((source, 0))
            except OSError:
                continue  # that network is off
            for target in targets:
                try:
                    sock.sendto(question, (target, port))
                except OSError:
                    pass
        end = time.monotonic() + SEARCH_TIME
        while time.monotonic() < end and not (addresses and addresses[0] in found):
            for sock in socks:
                try:
                    data, sender = sock.recvfrom(1024)
                    if signed_by(key, b"found", number.encode(), data.decode("ascii")):
                        found.append(sender[0])
                except (OSError, ValueError):
                    pass  # nothing there yet
            time.sleep(0.05)
    finally:
        for sock in socks:
            sock.close()
    return next((a for a in addresses if a in found), found[0] if found else None)


def ask(opener, base, path, key):
    request = urllib.request.Request(base + path, headers={"X-Sync": sign(key, b"ask", path.encode())})
    return opener.open(request, timeout=15)


def download(opener, base, key, name, wanted, path):
    path.parent.mkdir(parents=True, exist_ok=True)
    part = path.with_name(path.name + TEMP_SUFFIX)
    try:
        with ask(opener, base, "/file/" + urllib.parse.quote(name), key) as reply:
            with open(part, "wb") as f:
                shutil.copyfileobj(reply, f, 1 << 20)
        if hash_file(part, {}) != wanted:
            return False  # changed while it was being sent; next round gets it
        os.replace(part, path)
        return True
    finally:
        if part.exists():
            part.unlink()


def sync_once(opener, base, key, folder, cache, blocked):
    """Brings the folder up to date once. Returns the number of changes."""
    question = "/list/" + secrets.token_hex(16)
    with ask(opener, base, question, key) as reply:
        data = reply.read()
        if not signed_by(key, b"list", question.encode() + data, reply.headers.get("X-Sync", "")):
            raise ValueError("the answer does not have our key")
    files = json.loads(data)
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
                if not download(opener, base, key, name, wanted, path):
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


def run_client(folder, addresses, port, key):
    folder.mkdir(parents=True, exist_ok=True)
    opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))
    cache, blocked = {}, set()
    host = None
    connected = False
    problem = None  # the last one shown, so it is not repeated
    log("Receiving into %s" % folder)
    while True:
        try:
            if not host:
                host = find_host(addresses, port, key)
                if not host:
                    # Maybe only the search is blocked: try the known addresses in turn.
                    for address in addresses:
                        try:
                            socket.create_connection((address, port), timeout=2).close()
                            host = address
                            break
                        except OSError:
                            pass
                if not host:
                    raise OSError("host not found. Is it running, and in the same network?")
            changes = sync_once(opener, "http://%s:%s" % (host, port), key, folder, cache, blocked)
            if not connected:
                log("Connected to host %s." % host)
            if (changes or not connected) and not blocked:
                log("Up to date. Waiting for changes...")
            problem, connected = None, True
        except (OSError, ValueError, http.client.HTTPException) as error:
            if isinstance(error, urllib.error.HTTPError) and error.code != 403:
                pass  # the host is busy with that file or folder; try again
            else:
                text = str(error)
                if isinstance(error, urllib.error.HTTPError):
                    text = "the host has another key. Copy its sync_address.txt to this PC"
                if text != problem:
                    log("No sync (%s). Trying again..." % text)
                problem = text
                host, connected = None, False  # search again: it may be on the other network now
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
    parser.add_argument("--address", help="host: use only this address of this PC; client: try this address first")
    parser.add_argument("--port", type=int, default=PORT)
    args = parser.parse_args()
    folder = args.folder.resolve()
    addresses, key = read_settings()
    os.system("title Release sync - " + args.mode)
    if args.mode == "host":
        run_host(folder, args.address or ANY, args.port, key or create_key())
    else:
        if not key:
            raise ValueError("No key. Start the host once, then copy its sync_address.txt to %s" % HERE)
        run_client(folder, ([args.address] if args.address else []) + addresses, args.port, key)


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
