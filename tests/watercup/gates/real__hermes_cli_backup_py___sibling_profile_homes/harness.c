/* gate: _sibling_profile_homes -> backup_gaps port. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include "watercup.h"
#include "slermes_json.h"
extern char *sibling_profile_homes(const char *invoking_home, const char *default_home, const char *profiles_root);
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  json_node_t *kn=fx?json_object_get(fx,"kind"):NULL;
  const char *kind=(kn&&kn->type==JSON_STRING)?json_string_value(kn):"std";
  char tmpl[]="wc_sib_XXXXXX"; char *td=mkdtemp(tmpl);
  char defhome[1400], proot[1400], invok[1400];
  snprintf(defhome,sizeof(defhome),"%s/default",td?td:"");
  snprintf(proot,sizeof(proot),"%s/default/profiles",td?td:"");
  snprintf(invok,sizeof(invok),"%s/invoking",td?td:"");
  if(td){ mkdir(defhome,0777); mkdir(proot,0777); mkdir(invok,0777);
   const char *names[]={"alice","Bad_Name","bob-2","default","carol_9",NULL};
   for(int ni=0;names[ni];ni++){ char p[1400]; snprintf(p,sizeof(p),"%s/%s",proot,names[ni]); mkdir(p,0777); }
   char fpath[1400]; snprintf(fpath,sizeof(fpath),"%s/notadir.txt",proot); FILE *f=fopen(fpath,"wb"); if(f){ fputs("x",f); fclose(f);} }
  const char *inv_arg = strcmp(kind,"invoking_is_default")==0 ? defhome : invok;
  WCUP_BEGIN("_sibling_profile_homes");
  char *r=td?sibling_profile_homes(inv_arg,defhome,proot):strdup("[]");
  char *rel=NULL;
  if(r){ json_t *arr=json_parse(r,NULL); if(arr){ json_node_t *narr=json_new_array(); for(size_t pi=0;pi<json_len(arr);pi++){ json_node_t *pair=json_get(arr,pi); json_node_t *pn=json_get(pair,0); json_node_t *pv=json_get(pair,1); const char *vs=(pv&&pv->type==JSON_STRING)?pv->str_val:""; char *nv=NULL; size_t tl=strlen(td); if(strncmp(vs,td,tl)==0&&vs[tl]=='/'){ nv=strdup(vs+tl+1); vs=nv; } json_node_t *np=json_new_array(); json_array_append(np,json_new_string((pn&&pn->type==JSON_STRING)?pn->str_val:"")); json_array_append(np,json_new_string(vs)); json_array_append(narr,np); free(nv); } free(rel); rel=json_serialize(narr); json_free(narr); json_free(arr); } }
  WCUP_VALSTR(rel?rel:"[]"); free(rel); free(r);
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_sibling_profile_homes"); if (fx) json_free(fx);} return 0;}
