/* gate: restore_config_model_settings_if_rewritten -> backup_gaps port. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include "watercup.h"
#include "slermes_json.h"
extern char *restore_config_model_settings_if_rewritten(const char *snapshot_id, const char *home);
extern char *read_raw_yaml_dict(const char *path);
static void mkparents(const char *path){ char buf[1400]; snprintf(buf,sizeof(buf),"%s",path); for(char *p=buf+1;*p;p++){ if(*p=='/'){ *p='\0'; mkdir(buf,0777); *p='/'; } } }
static void write_text_file(const char *path, const char *content){ mkparents(path); FILE *f=fopen(path,"wb"); if(f){ fwrite(content,1,strlen(content),f); fclose(f); } }
static const char *jstr(json_node_t *o, const char *k){ json_node_t *n=o?json_object_get(o,k):NULL; return (n&&n->type==JSON_STRING)?json_string_value(n):NULL; }
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  const char *snapc=jstr(fx,"snap");
  const char *livec=jstr(fx,"live");
  const char *sid=jstr(fx,"snapshot_id"); if(!sid) sid="snap1";
  char tmpl[]="wc_cfg_XXXXXX"; char *td=mkdtemp(tmpl);
  if(td && snapc){ char p[1400]; snprintf(p,sizeof(p),"%s/state-snapshots/%s/config.yaml",td,sid); write_text_file(p,snapc); }
  if(td && livec){ char p[1400]; snprintf(p,sizeof(p),"%s/config.yaml",td); write_text_file(p,livec); }
  WCUP_BEGIN("restore_config_model_settings_if_rewritten");
  char *r=td?restore_config_model_settings_if_rewritten(sid,td):strdup("null");
  char livep[1400]; snprintf(livep,sizeof(livep),"%s/config.yaml",td?td:"");
  char *livej=td?read_raw_yaml_dict(livep):NULL;
  char *out=NULL;
  if(r){ json_node_t *arr=json_new_array(); json_t *res=json_parse(r,NULL); json_array_append(arr,res?res:json_new_null()); json_t *lv=livej?json_parse(livej,NULL):NULL; json_array_append(arr,lv?lv:json_new_null()); out=json_serialize(arr); json_free(arr); }
  WCUP_VALSTR(out?out:"[]"); free(out); free(r); free(livej);
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("restore_config_model_settings_if_rewritten"); if (fx) json_free(fx);} return 0;}
