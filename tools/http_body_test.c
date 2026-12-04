/* http_body_test: the truncation rules, on synthetic buffers.
 *
 * Each case is a response that a hostile or merely broken peer could send. The distinction that
 * matters: a body that is short is not a body that is finished.
 *
 * Usage: http_body_test
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "http.h"

static int failures;

static void check(const char *name, int ok) {
    if (ok) {
        printf("PASS %s\n", name);
    } else {
        printf("FAIL %s\n", name);
        failures++;
    }
}

/* Build a response whose headers and body are given; the body is copied so the function may free it. */
static http_resp_t make(const char *headers, const char *body, size_t body_len) {
    http_resp_t r;
    memset(&r, 0, sizeof r);
    r.status = 200;
    r.headers = strdup(headers);
    r.body = malloc(body_len + 1);
    memcpy(r.body, body, body_len);
    r.body[body_len] = 0;
    r.body_len = body_len;
    return r;
}

int main(void) {
    const char *chunked = "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n";

    {
        http_resp_t r = make(chunked, "5\r\nhello\r\n0\r\n\r\n", 15);
        int rc = http_body_finalize(&r);
        check("a complete chunked body is accepted and dechunked",
              rc == 0 && r.status == 200 && r.body && r.body_len == 5 && memcmp(r.body, "hello", 5) == 0);
        free(r.headers);
        free(r.body);
    }
    {
        /* Declares 10 bytes, carries 5, then stops: exactly a connection cut mid-chunk. */
        http_resp_t r = make(chunked, "a\r\nhello", 8);
        int rc = http_body_finalize(&r);
        check("a chunk cut short is refused", rc == -1 && r.status == -1 && r.body == NULL);
        free(r.headers);
        free(r.body);
    }
    {
        /* A last chunk, but no terminating 0 chunk. */
        http_resp_t r = make(chunked, "5\r\nhello\r\n", 11);
        int rc = http_body_finalize(&r);
        check("a chunked body without its terminating chunk is refused", rc == -1);
        free(r.headers);
        free(r.body);
    }
    {
        /* A chunk size that would need 4 GB: must be refused, not allocated. */
        http_resp_t r = make(chunked, "ffffffff\r\nhello\r\n", 16);
        int rc = http_body_finalize(&r);
        check("an impossible chunk size is refused", rc == -1);
        free(r.headers);
        free(r.body);
    }
    {
        const char *cl10 = "HTTP/1.1 200 OK\r\nContent-Length: 10\r\n\r\n";
        http_resp_t r = make(cl10, "hello", 5);
        int rc = http_body_finalize(&r);
        check("a body shorter than Content-Length is refused", rc == -1 && r.status == -1);
        free(r.headers);
        free(r.body);
    }
    {
        const char *cl5 = "HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\n";
        http_resp_t r = make(cl5, "hello", 5);
        int rc = http_body_finalize(&r);
        check("a body matching Content-Length is accepted", rc == 0 && r.body_len == 5);
        free(r.headers);
        free(r.body);
    }
    {
        const char *plain = "HTTP/1.1 200 OK\r\nServer: x\r\n\r\n";
        http_resp_t r = make(plain, "anything", 8);
        int rc = http_body_finalize(&r);
        check("a body with neither framing header is left alone", rc == 0 && r.body_len == 8);
        free(r.headers);
        free(r.body);
    }

    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    return failures ? 1 : 0;
}
