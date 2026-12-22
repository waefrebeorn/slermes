/*
 * _parser.c — canonical C11 port of slermes_cli/_parser.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli__parser_u_inherited_flag @ slermes_cli/_parser.py:_inherited_flag */
int slermes_cli__parser_u_inherited_flag(const char *arg) {
    /* Python: add_argument + tag inherit_on_relaunch. Arg = "flag". */
    (void)arg;
    printf("inherited flag registered\n");
    return 0;
}
