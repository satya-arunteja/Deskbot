"""
Deskbot - one-time Spotify sign-in (run on your laptop, not on the bot).

What it does:
  1. Opens Spotify's sign-in page in your browser.
  2. You approve one permission: "read what I'm playing" (nothing else).
  3. Prints two lines to paste into secrets.h.

Uses Spotify's recommended Authorization Code with PKCE: no client secret is needed or stored.

Before running: create an app at https://developer.spotify.com/dashboard
  - Redirect URI:  http://127.0.0.1:8888/callback   (exactly this)
  - API: Web API
Then:  python spotify_token.py
Only Python's standard library is used. The token is shown only in this window.
"""
import base64, hashlib, http.server, json, secrets, sys, threading, urllib.error, urllib.parse, urllib.request, webbrowser

REDIRECT = "http://127.0.0.1:8888/callback"
SCOPE = "user-read-currently-playing"          # the only permission the bot needs


def main():
    cid = input("Client ID (Spotify dashboard > your app > Settings): ").strip()
    if not cid:
        sys.exit("A Client ID is needed.")

    verifier = secrets.token_urlsafe(64)[:96]
    challenge = base64.urlsafe_b64encode(hashlib.sha256(verifier.encode()).digest()).decode().rstrip("=")
    state = secrets.token_urlsafe(16)
    url = "https://accounts.spotify.com/authorize?" + urllib.parse.urlencode({
        "client_id": cid, "response_type": "code", "redirect_uri": REDIRECT, "scope": SCOPE,
        "state": state, "code_challenge_method": "S256", "code_challenge": challenge})
    got = {}

    class Handler(http.server.BaseHTTPRequestHandler):
        def log_message(self, *a):
            pass

        def do_GET(self):
            q = urllib.parse.parse_qs(urllib.parse.urlparse(self.path).query)
            ok = q.get("state", [""])[0] == state and "code" in q
            got["code"] = q.get("code", [None])[0] if ok else None
            got["error"] = q.get("error", [None])[0]
            self.send_response(200)
            self.send_header("Content-Type", "text/html")
            self.end_headers()
            msg = "Done - you can close this tab and go back to the terminal." if ok else "Sign-in failed - see the terminal."
            self.wfile.write(f"<h2 style='font-family:sans-serif'>{msg}</h2>".encode())
            threading.Thread(target=self.server.shutdown, daemon=True).start()

    try:
        srv = http.server.HTTPServer(("127.0.0.1", 8888), Handler)
    except OSError:
        sys.exit("Port 8888 is busy. Close the other program using it and try again.")
    print("\nOpening the browser. If it doesn't open, paste this link:\n" + url + "\n")
    webbrowser.open(url)
    srv.serve_forever()
    if not got.get("code"):
        sys.exit("No approval received (" + str(got.get("error")) + "). Check the Redirect URI in the dashboard.")

    data = urllib.parse.urlencode({"grant_type": "authorization_code", "code": got["code"], "redirect_uri": REDIRECT,
                                   "client_id": cid, "code_verifier": verifier}).encode()
    req = urllib.request.Request("https://accounts.spotify.com/api/token", data=data,
                                 headers={"Content-Type": "application/x-www-form-urlencoded"})
    try:
        with urllib.request.urlopen(req, timeout=15) as r:
            tok = json.load(r)
    except urllib.error.HTTPError as e:
        body = e.read().decode(errors="replace")
        err = json.loads(body).get("error", "") if body.startswith("{") else ""
        sys.exit(f"Spotify refused the sign-in ({e.code} {err}). If it says 403, the app owner needs Premium.")
    rt = tok.get("refresh_token")
    if not rt:
        sys.exit("Spotify did not return a refresh token.")
    print("Paste these two lines into secrets.h (never commit that file):\n")
    print(f'#define SPOTIFY_CLIENT_ID      "{cid}"')
    print(f'#define SPOTIFY_REFRESH_TOKEN  "{rt}"')


if __name__ == "__main__":
    main()
