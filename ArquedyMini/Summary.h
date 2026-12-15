#pragma once
#include "Bulletin.h"
#include <cJSON.h>

namespace summary {
constexpr int limit=3072;
inline const cJSON *field(const cJSON *obj,const char *name){
  return cJSON_GetObjectItemCaseSensitive(obj,name);
}
inline bool fits(const cJSON *s,size_t cap){
  return cJSON_IsString(s) && strlen(s->valuestring)<cap;
}
inline bool valid(const cJSON *root){
  auto version=field(root,"v");
  return cJSON_IsNumber(version) && version->valuedouble==1 && fits(field(root,"city"),17);
}
// Validate a whole source before overwriting the last good batch.
inline bool read(const cJSON *root,int id,feeds::Batch &out,unsigned &seconds,bool &failed){
  const char *names[]={"weather","next","results","news"};
  auto src=field(root,names[id]);
  auto cards=field(src,"cards"),age=field(src,"age"),stale=field(src,"stale");
  auto rain=field(src,"rain");
  if(!cJSON_IsArray(cards) || !cJSON_IsNumber(age) || age->valuedouble<0 ||
     age->valuedouble>43200 || !cJSON_IsBool(stale) ||
     (id==feeds::WEATHER && !cJSON_IsBool(rain)))return false;
  int count=cJSON_GetArraySize(cards);
  bool games=id==feeds::NEXT || id==feeds::RESULTS;
  if(count>(games?3:4) || (!games && !count))return false;
  for(int i=0;i<count;i++){
    auto row=cJSON_GetArrayItem(cards,i);
    if(!cJSON_IsArray(row) || cJSON_GetArraySize(row)!=2 ||
       !fits(cJSON_GetArrayItem(row,0),sizeof out.list[i].title) ||
       !fits(cJSON_GetArrayItem(row,1),sizeof out.list[i].detail))return false;
  }
  for(int i=0;i<count;i++){
    auto row=cJSON_GetArrayItem(cards,i);
    strcpy(out.list[i].title,cJSON_GetArrayItem(row,0)->valuestring);
    strcpy(out.list[i].detail,cJSON_GetArrayItem(row,1)->valuestring);
  }
  seconds=age->valueint;
  failed=cJSON_IsTrue(stale);
  out.rain=!failed && cJSON_IsTrue(rain);
  out.count=count;
  return true;
}
}
