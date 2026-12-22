/* gate: _detect_prefix -> w12_backuprest_0cd8e1_detect_prefix */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
struct json_t *w12_backuprest_0cd8e1_detect_prefix(const struct json_t *names);
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  WCUP_BEGIN("_detect_prefix");
  json_node_t *out=w12_backuprest_0cd8e1_detect_prefix(fx);
  char *r=out?json_serialize(out):strdup("null"); WCUP_VALSTR(r?r:"null");
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_detect_prefix"); free(r); if(out) json_free(out); if (fx) json_free(fx);} return 0;}
