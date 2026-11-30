/* t_port_media_labels.c — oracle harness for the pure helpers in
 * gateway/relay/media.py, hermes_cli/platforms.py, browser_credential.py. */
#include "port_media_labels.h"

#include <stdio.h>
#include <stdlib.h>

static void jstr(const char *s)
{
    if (!s) { fputs("null", stdout); return; }
    fputc('"', stdout);
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        switch (*p) {
        case '"': fputs("\\\"", stdout); break;
        case '\\': fputs("\\\\", stdout); break;
        /* Control characters MUST be escaped. Written raw they produced {"in":"a<TAB>b"} -- invalid JSON that
         * every consumer silently skips (json.loads rejects a bare 0x09 inside a string), so a fixture containing a
         * tab made its line unmeasurable and the failure looked like a weak oracle instead of a broken harness. */
        case '\n': fputs("\\n", stdout); break;
        case '\r': fputs("\\r", stdout); break;
        case '\t': fputs("\\t", stdout); break;
        case '\b': fputs("\\b", stdout); break;
        case '\f': fputs("\\f", stdout); break;
        default:
            if (*p < 0x20) fprintf(stdout, "\\u%04x", *p);
            else fputc((char)*p, stdout);
        }
    }
    fputc('"', stdout);
}

int main(void)
{
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);

    /* media_base_url: ws(s) dial -> http(s) connector base. */
    static const char *const dials[] = {
        "ws://relay.host/relay", "wss://relay.host/relay", "wss://relay.host/relay/",
        "wss://relay.host/base/relay", "ws://x/cb", "http://plain.example/relay",
        "", "  wss://h/relay  ", "wss://h/relayfoo", NULL,
    };
    for (int i = 0; i < 10; i++) {
        char *out = ml_media_base_url(dials[i]);
        printf("{\"family\":\"burl\",\"case\":%d,\"in\":", i);
        jstr(dials[i]);
        printf(",\"out\":");
        jstr(out);
        printf("}\n");
        free(out);
    }

    /* is_relay_media_url — base is fixed at http://x on both sides. */
    static const char *const us[] = {
        "http://x/relay/media/1", "http://x/relay/", "pre/relay/media/post", NULL,
        "http://evil/relay/media/1", "http://x@evil/relay/media/1",
        "http://x/relay/media/../secret", "http://x/relay/media/%2e%2e/secret",
        "http://x:80/relay/media/1", "https://x/relay/media/1",
        "http://x/relay/media/", "http://x/relay/mediaX",
    };
    for (int i = 0; i < 12; i++) {
        int out = ml_is_relay_media_url(us[i], "http://x");
        printf("{\"family\":\"url\",\"case\":%d,\"in\":", i);
        jstr(us[i]);
        printf(",\"out\":%d}\n", out);
    }

    /* _plugin_label: (emoji, label). */
    static const char *const pl[][2] = {
        {"⚡", "Bolt"}, {"", "Plain"}, {NULL, "Noname"}, {"x", ""},
    };
    for (int i = 0; i < 4; i++) {
        char *out = ml_plugin_label(pl[i][0], pl[i][1]);
        printf("{\"family\":\"label\",\"case\":%d,\"emoji\":", i);
        jstr(pl[i][0]);
        printf(",\"label\":");
        jstr(pl[i][1]);
        printf(",\"out\":");
        jstr(out);
        printf("}\n");
        free(out);
    }

    /* generation_of: sha256 hexdigest. */
    static const char *const creds[] = {"secret-token-123", "", "x", "The quick brown fox"};
    for (int i = 0; i < 4; i++) {
        char *out = ml_generation_of(creds[i]);
        printf("{\"family\":\"gen\",\"case\":%d,\"in\":", i);
        jstr(creds[i]);
        printf(",\"out\":");
        jstr(out);
        printf("}\n");
        free(out);
    }
    return 0;
}
