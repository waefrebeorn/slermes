/* ws_probe: connect a real WebSocket over TLS and exchange one message.
 *
 * This exercises lib/libwebsocket's own path -- parse_url, TCP connect, SSL_CTX_new, SNI, SSL_connect,
 * the HTTP Upgrade, a masked client frame and a server frame -- against the in-tree TLS client. It is
 * the check that "SSL works" means "the tree's callers work", not just "the TLS layer passes its own
 * vectors".
 *
 * Usage: ws_probe <wss-url> [message]
 */
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <winsock2.h>
#endif

#include "websocket.h"

int main(int argc, char **argv) {
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
    if (argc < 2) {
        printf("usage: ws_probe <wss-url> [message]\n");
        return 2;
    }
    const char *url = argv[1];
    const char *msg = argc > 2 ? argv[2] : "hello from slermes";

    ws_t *ws = ws_connect(url, 20);
    if (!ws) {
        printf("FAIL %s: connect returned NULL\n", url);
        return 1;
    }
    printf("PASS %s: connected\n", url);

    int n = ws_send(ws, WS_OP_TEXT, msg, strlen(msg));
    printf("%s send: %d\n", n >= 0 ? "PASS" : "FAIL", n);

    ws_frame_t frame;
    memset(&frame, 0, sizeof frame);
    int got = ws_recv(ws, &frame, 15000);
    if (got == 1) {
        char text[256];
        size_t take = frame.len < sizeof text - 1 ? frame.len : sizeof text - 1;
        if (frame.payload && take) memcpy(text, frame.payload, take);
        text[take] = 0;
        printf("PASS recv: opcode %u, %zu bytes: %s\n", frame.opcode, frame.len, text);
        ws_frame_free(&frame);
    } else {
        printf("WARN recv returned %d (server may not echo)\n", got);
    }

    ws_close(ws);
    return 0;
}
