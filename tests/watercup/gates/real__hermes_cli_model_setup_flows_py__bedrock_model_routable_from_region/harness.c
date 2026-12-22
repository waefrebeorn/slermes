#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include "noc_w19_modelsetup_405db7.h"
static const char *jstr(json_t *o,const char*k){ json_t*v=json_obj_get(o,k); return (v&&v->type==JSON_STRING&&v->str_val)?v->str_val:""; }
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  WCUP_BEGIN("bedrock_model_routable_from_region");
  int r=fx?w19_modelsetup_405db7_model_routable(jstr(fx,"m"),jstr(fx,"r")):0;
  char buf[8]; snprintf(buf,sizeof(buf),"%d",r?1:0); WCUP_VALSTR(buf);
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s%c",cup,10);
  WCUP_END("bedrock_model_routable_from_region"); if(fx)json_free(fx);} return 0;}
