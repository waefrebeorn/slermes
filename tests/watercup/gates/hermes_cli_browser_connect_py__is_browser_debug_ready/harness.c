/* gate: wired — bc_is_browser_debug_ready_json (+ optional loopback listener arm) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"

extern bool bc_is_browser_debug_ready_json(const json_t *fx);

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
static SOCKET bc_listen_sock = INVALID_SOCKET;
static void bc_open_listener(long port) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return;
    int one = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&one, sizeof(one));
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons((u_short)port);
    if (bind(s, (struct sockaddr *)&addr, sizeof addr) == 0 && listen(s, 4) == 0) {
        bc_listen_sock = s;
    } else {
        closesocket(s);
    }
}
static void bc_close_listener(void) {
    if (bc_listen_sock != INVALID_SOCKET) closesocket(bc_listen_sock);
    bc_listen_sock = INVALID_SOCKET;
}
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
static int bc_listen_sock = -1;
static void bc_open_listener(long port) {
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) return;
    int one = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons((unsigned short)port);
    if (bind(s, (struct sockaddr *)&addr, sizeof addr) == 0 && listen(s, 4) == 0) {
        bc_listen_sock = s;
    } else {
        close(s);
    }
}
static void bc_close_listener(void) {
    if (bc_listen_sock >= 0) close(bc_listen_sock);
    bc_listen_sock = -1;
}
#endif

static void run_one(const char *arg) {
    WCUP_BEGIN("bc_is_browser_debug_ready_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *lv = fx ? json_obj_get(fx, "listen_port") : NULL;
    bool listening = false;
    if (lv && lv->type == JSON_NUMBER) {
        bc_open_listener((long)lv->num_val);
#ifdef _WIN32
        listening = bc_listen_sock != INVALID_SOCKET;
#else
        listening = bc_listen_sock >= 0;
#endif
    }
    bool r = bc_is_browser_debug_ready_json(fx);
    if (listening) bc_close_listener();
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("bc_is_browser_debug_ready_json");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
