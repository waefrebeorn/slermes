/* gate: _set_config_path_value -> w12_backuprest_0cd8e1_set_config_path_value */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
struct json_t *w12_backuprest_0cd8e1_set_config_path_value(const struct json_t *data, const struct json_t *dotted, const struct json_t *value);
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  json_node_t *data=fx?json_object_get(fx,"data"):NULL;
  json_node_t *dotted=fx?json_object_get(fx,"dotted"):NULL;
  json_node_t *value=fx?json_object_get(fx,"value"):NULL;
  WCUP_BEGIN("_set_config_path_value");
  json_node_t *out=w12_backuprest_0cd8e1_set_config_path_value(data,dotted,value);
  char *r=out?json_serialize(out):strdup("null"); WCUP_VALSTR(r?r:"null");
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_set_config_path_value"); free(r); if(out) json_free(out); if (fx) json_free(fx);} return 0;}
