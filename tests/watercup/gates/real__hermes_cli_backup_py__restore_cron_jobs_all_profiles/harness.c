/* gate: restore_cron_jobs_all_profiles -> backup_gaps port. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include "watercup.h"
#include "slermes_json.h"
extern char *restore_cron_jobs_all_profiles(const json_node_t *profile_snapshots, const char *invoking_home, const char *default_home, const char *profiles_root);
static void mkparents(const char *path){ char buf[1400]; snprintf(buf,sizeof(buf),"%s",path); for(char *p=buf+1;*p;p++){ if(*p=='/'){ *p='\0'; mkdir(buf,0777); *p='/'; } } }
static void write_text_file(const char *path, const char *content){ mkparents(path); FILE *f=fopen(path,"wb"); if(f){ fwrite(content,1,strlen(content),f); fclose(f); } }
static const char *jstr(json_node_t *o, const char *k){ json_node_t *n=o?json_object_get(o,k):NULL; return (n&&n->type==JSON_STRING)?json_string_value(n):NULL; }
static void write_jobs(const char *path, json_node_t *obj){ if(!obj||obj->type==JSON_NULL) return; mkparents(path); char *s=json_serialize(obj); FILE *f=fopen(path,"wb"); if(f&&s){ fwrite(s,1,strlen(s),f); fclose(f);} free(s); }
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  json_node_t *profiles=fx?json_object_get(fx,"profiles"):NULL;
  json_node_t *snaps=fx?json_object_get(fx,"snapshots"):NULL;
  char tmpl[]="wc_cron_XXXXXX"; char *td=mkdtemp(tmpl);
  char defhome[1400], proot[1400], invok[1400];
  snprintf(defhome,sizeof(defhome),"%s/default",td?td:""); snprintf(proot,sizeof(proot),"%s/default/profiles",td?td:""); snprintf(invok,sizeof(invok),"%s/invoking",td?td:"");
  if(td && profiles && profiles->type==JSON_OBJECT){
   for(size_t pi=0;pi<profiles->c.count;pi++){
    const char *pname=profiles->c.keys[pi]; json_node_t *prof=profiles->c.items[pi];
    json_node_t *sidn=json_object_get(snaps,pname); const char *sid=(sidn&&sidn->type==JSON_STRING)?json_string_value(sidn):"snap1";
    char p[1400];
    snprintf(p,sizeof(p),"%s/profiles/%s/state-snapshots/%s/cron/jobs.json",defhome,pname,sid); write_jobs(p,json_object_get(prof,"snap"));
    snprintf(p,sizeof(p),"%s/profiles/%s/cron/jobs.json",defhome,pname); write_jobs(p,json_object_get(prof,"live"));
   }
  }
  if(td) mkdir(invok,0777);
  WCUP_BEGIN("restore_cron_jobs_all_profiles");
  char *r=td?restore_cron_jobs_all_profiles(snaps,invok,defhome,proot):strdup("[]");
  json_node_t *outobj=json_new_object();
  json_node_t *resarr=r?json_parse(r,NULL):NULL; json_object_set(outobj,"results",resarr?resarr:json_new_array());
  json_node_t *lives=json_new_object();
  if(td && profiles && profiles->type==JSON_OBJECT){ for(size_t pi=0;pi<profiles->c.count;pi++){ const char *pname=profiles->c.keys[pi]; char p[1400]; snprintf(p,sizeof(p),"%s/profiles/%s/cron/jobs.json",defhome,pname); char *txt=NULL; FILE *f=fopen(p,"rb"); if(f){ fseek(f,0,SEEK_END); long sz=ftell(f); fseek(f,0,SEEK_SET); txt=malloc(sz+1); size_t g=fread(txt,1,sz,f); txt[g]='\0'; fclose(f); if(g>=3&&(unsigned char)txt[0]==0xEF){ memmove(txt,txt+3,g-2); } } json_node_t *lv=txt?json_parse(txt,NULL):NULL; json_object_set(lives,pname,lv?lv:json_new_null()); free(txt); } }
  json_object_set(outobj,"lives",lives);
  char *out=json_serialize(outobj); json_free(outobj);
  WCUP_VALSTR(out?out:"[]"); free(out); free(r);
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("restore_cron_jobs_all_profiles"); if (fx) json_free(fx);} return 0;}
