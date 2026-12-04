/* gate: port__agent_auxiliary_client_py___client_declares
 *
 * WIRED TO THE PORT. Python reads bool(getattr(client_obj, flag, False)) off the object; C
 * clients have no attribute bag, so the fixture says which declaration to register and the port
 * answers from the registry. The registry is process-wide, so it is reset before every row --
 * otherwise fixture 1 would answer for fixture 4.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "json.h"
#include "watercup.h"

extern int client_declare(const char *client_obj, const char *flag);
extern int client_declares(const char *client_obj, const char *flag);
extern void client_declare_reset(void);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _client_declares <json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        char *err = NULL;
        json_t *o = json_parse(argv[i], &err);
        free(err);
        const char *client = o ? json_get_str(o, "client", "") : "";
        const char *flag = o ? json_get_str(o, "flag", "") : "";
        int declares = o ? (json_get_bool(o, "declares", false) ? 1 : 0) : 0;
        client_declare_reset();
        if (declares && *client && *flag) client_declare(client, flag);
        int r = client_declares(client, flag);
        WCUP_BEGIN("_client_declares");
        WCUP_VALSTR(r ? "1" : "0");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_client_declares");
        json_free(o);
    }
    return 0;
}
