#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
char *msf_prune_replaced_custom(const struct json_t *fx);
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  WCUP_BEGIN("_prune_replaced_custom_model_config_credentials");
  char *r=fx?msf_prune_replaced_custom(fx):NULL; WCUP_VALSTR(r?r:"ERROR:IndexError"); free(r);
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s%c",cup,10);
  WCUP_END("_prune_replaced_custom_model_config_credentials"); if (fx) json_free(fx);} return 0;}
