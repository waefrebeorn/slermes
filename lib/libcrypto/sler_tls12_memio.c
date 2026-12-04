/* Memory io for the TLS 1.2 driver: replay recorded server bytes and capture what the client wrote.
 *
 * The point is to be able to prove the handshake against a recording without a network, and to diff the
 * client's flight byte for byte.
 */

#include "sler_tls12.h"

#include <string.h>

static int mem_read(void *ctx, uint8_t *buf, size_t cap, size_t *got) {
    sler_tls12_mem_io *m = ctx;
    if (m->in_pos + 5 > m->in_len) return -1;
    size_t body = ((size_t)m->in[m->in_pos + 3] << 8) | m->in[m->in_pos + 4];
    size_t total = 5 + body;
    if (m->in_pos + total > m->in_len) return -1;
    if (total > cap) return -1;
    memcpy(buf, m->in + m->in_pos, total);
    m->in_pos += total;
    *got = total;
    return 0;
}

static int mem_write(void *ctx, const uint8_t *buf, size_t len) {
    sler_tls12_mem_io *m = ctx;
    if (m->out_len + len > m->out_cap) return -1;
    memcpy(m->out + m->out_len, buf, len);
    m->out_len += len;
    return 0;
}

void sler_tls12_mem_io_init(sler_tls12_io *io, sler_tls12_mem_io *mem) {
    io->read_record = mem_read;
    io->write_all = mem_write;
    io->ctx = mem;
}
