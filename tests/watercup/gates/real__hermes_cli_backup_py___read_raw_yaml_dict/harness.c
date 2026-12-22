/* gate: _read_raw_yaml_dict -> backup_gaps port. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "watercup.h"
#include "slermes_json.h"
extern char *read_raw_yaml_dict(const char *path);
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  json_node_t *cn=fx?json_object_get(fx,"content"):NULL;
  const char *content=(cn&&cn->type==JSON_STRING)?json_string_value(cn):"";
  char tmpl[]="wc_yaml_fix_XXXXXX";
  int fd=mkstemp(tmpl); char *r=NULL;
  if(fd>=0){ write(fd,content,strlen(content)); close(fd); r=read_raw_yaml_dict(tmpl); unlink(tmpl); }
  WCUP_BEGIN("_read_raw_yaml_dict");
  WCUP_VALSTR(r?r:"null"); free(r);
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_read_raw_yaml_dict"); if (fx) json_free(fx);} return 0;}
