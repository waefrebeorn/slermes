#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
struct json_t *w16_modelsetup_5e0304_select_zai_endpoint(const char *current_base, const struct json_t *selected, const char *override);
static const char *jstr(json_node_t *o,const char *k){ json_node_t *n=o?json_object_get(o,k):NULL; return (n&&n->type==JSON_STRING)?json_string_value(n):NULL; }
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  const char *cur=jstr(fx,"current_base");
  json_node_t *sel=fx?json_object_get(fx,"choice"):NULL;
  const char *ov=jstr(fx,"override");
  WCUP_BEGIN("_select_zai_endpoint");
  json_node_t *out=w16_modelsetup_5e0304_select_zai_endpoint(cur?cur:"",sel,ov);
  char *r=out?json_serialize(out):strdup("ERROR:IndexError"); WCUP_VALSTR(r?r:"ERROR:IndexError"); free(r); if(out) json_free(out);
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_select_zai_endpoint"); if (fx) json_free(fx);} return 0;}
