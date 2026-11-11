#!/usr/bin/env python3
"""Authorize MadBit32 with Spotify using OAuth PKCE."""

from __future__ import annotations

import base64
import hashlib
import http.server
import json
import secrets
import urllib.parse
import urllib.request
import webbrowser
from pathlib import Path


REDIRECT_URI = "http://127.0.0.1:8888/callback"
SCOPES = "user-read-playback-state user-modify-playback-state"
OUTPUT = Path(__file__).resolve().parents[1] / "include" / "SpotifyCredentials.h"


def main() -> None:
    client_id = input("Spotify Client ID: ").strip()
    if not client_id:
        raise SystemExit("Client ID nao informado.")

    state = secrets.token_urlsafe(24)
    verifier = secrets.token_urlsafe(64)
    challenge = base64.urlsafe_b64encode(
        hashlib.sha256(verifier.encode("ascii")).digest()
    ).rstrip(b"=").decode("ascii")
    callback = {}

    class CallbackHandler(http.server.BaseHTTPRequestHandler):
        def do_GET(self) -> None:
            query = urllib.parse.parse_qs(
                urllib.parse.urlparse(self.path).query)
            callback["state"] = query.get("state", [""])[0]
            callback["code"] = query.get("code", [""])[0]
            callback["error"] = query.get("error", [""])[0]
            self.send_response(200)
            self.send_header("Content-Type", "text/plain; charset=utf-8")
            self.end_headers()
            self.wfile.write(b"Autorizacao recebida. Pode fechar esta janela.")

        def log_message(self, format: str, *args: object) -> None:
            return

    server = http.server.HTTPServer(("127.0.0.1", 8888), CallbackHandler)
    params = {
        "client_id": client_id,
        "response_type": "code",
        "redirect_uri": REDIRECT_URI,
        "scope": SCOPES,
        "state": state,
        "code_challenge_method": "S256",
        "code_challenge": challenge,
    }
    authorize_url = "https://accounts.spotify.com/authorize?" + urllib.parse.urlencode(params)
    print("Aguardando autorizacao Spotify no navegador...")
    webbrowser.open(authorize_url)
    try:
        server.handle_request()
    finally:
        server.server_close()

    if callback.get("state") != state:
        raise SystemExit("Estado OAuth invalido.")
    if callback.get("error") or not callback.get("code"):
        raise SystemExit("Autorizacao recusada ou sem codigo.")

    body = urllib.parse.urlencode({
        "client_id": client_id,
        "grant_type": "authorization_code",
        "code": callback["code"],
        "redirect_uri": REDIRECT_URI,
        "code_verifier": verifier,
    }).encode("ascii")
    request = urllib.request.Request(
        "https://accounts.spotify.com/api/token",
        data=body,
        headers={"Content-Type": "application/x-www-form-urlencoded"},
    )
    with urllib.request.urlopen(request, timeout=20) as response:
        tokens = json.load(response)
    refresh_token = tokens.get("refresh_token")
    if not refresh_token:
        raise SystemExit("Spotify nao retornou refresh token.")

    contents = (
        "#ifndef MADBIT_SPOTIFY_CREDENTIALS_H\n"
        "#define MADBIT_SPOTIFY_CREDENTIALS_H\n\n"
        "#define MADBIT_SPOTIFY_CREDENTIALS_INCLUDED\n\n"
        f'static const char MADBIT_SPOTIFY_CLIENT_ID[] = "{client_id}";\n'
        f'static const char MADBIT_SPOTIFY_REFRESH_TOKEN[] = "{refresh_token}";\n\n'
        "#endif\n"
    )
    OUTPUT.write_text(contents, encoding="ascii")
    print(f"Credenciais salvas em {OUTPUT}")


if __name__ == "__main__":
    main()