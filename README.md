# mailBox

mailBox is a C prototype for connecting to Gmail’s SMTP submission server, upgrading the connection with STARTTLS, and receiving a Google OAuth callback through a local HTTP listener. The OAuth and SMTP authentication flow is incomplete, and the program does not send email yet.

## Build and run

The VS Code dev container installs GCC, Make, the OpenSSL and libcurl development headers, and `xdg-open`. On Ubuntu, install those dependencies with:

```sh
sudo apt-get update
sudo apt-get install build-essential libssl-dev libcurl4-openssl-dev xdg-utils
```

The build also requires `smtp.h`, `tcp.h`, and `tls.h` alongside the C sources. Only `smtp.h` is tracked in Git at present, so a fresh checkout needs the other two project headers from the working copy.

```sh
make
./client
```

For your own OAuth setup, use the client ID for a Google **Desktop app** in `tls.c` and set the Gmail account in `client.c`. [Google’s desktop OAuth guide](https://developers.google.com/identity/protocols/oauth2/native-app)

## How it works

1. The client connects to `smtp.gmail.com:587`, sends `EHLO` and `STARTTLS`, and sends a second `EHLO` over TLS.
2. A background thread opens a local listener on an OS-assigned port. The client prints the Google consent URL and attempts to open it with `xdg-open`.
3. After consent, the browser requests `http://localhost:<port>/` with the authorization code in the query string. The listener reads the request and closes the connection.

## Troubleshooting the callback

- If the browser does not open, copy the printed consent URL into a browser. If the browser and client run in different environments, make sure the browser can reach the listener on the exact port printed by the client. The dev container forwards port 8080, while the listener chooses its port dynamically.
- If the browser shows an empty-response error after consent, check whether the client printed `Received content:`. The listener currently closes the socket without returning an HTTP response. The output contains OAuth data, so redact it before sharing logs.
- If the program stops before printing the consent URL, check the SMTP connection first. The current TCP connection code releases the resolved address before passing it to `connect()`.

## Current status

The client currently uses the authorization code as a bearer token. Completing the flow requires exchanging the code for an access token over HTTPS and authenticating with Gmail using SMTP `AUTH XOAUTH2`. [Google’s token exchange documentation](https://developers.google.com/identity/protocols/oauth2/native-app#exchange-authorization-code)

## Source files

| File | Role |
| --- | --- |
| `client.c` | Entry point and SMTP session setup |
| `tcp.c` | Outbound TCP connection and local callback listener |
| `tls.c` | OpenSSL handshake and Google OAuth callback handling |
| `smtp.c` | Plaintext SMTP command writes |
