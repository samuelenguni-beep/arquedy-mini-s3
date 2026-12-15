// Feed a real /v1/resumo response through stdin. Requires libcjson-dev.
#include <cassert>
#include <iostream>
#include <iterator>
#include <string>
#include "../ArquedyMini/Summary.h"

int main(){
  std::string body(std::istreambuf_iterator<char>(std::cin),{});
  assert(body.size()<=summary::limit);
  auto *root=cJSON_ParseWithOpts(body.c_str(),nullptr,true);
  assert(summary::valid(root) && !summary::valid(nullptr));
  feeds::Batch out;
  unsigned age=0;
  bool failed=false;
  for(int i=0;i<feeds::TOTAL;i++){
    assert(summary::read(root,i,out,age,failed));
    if(i==feeds::WEATHER)assert(strstr(out.list[0].title," C  "));
    std::cout<<out.count<<" ";
  }
  std::string previous=out.list[0].title;
  cJSON_DeleteItemFromObject(root,"news");
  assert(!summary::read(root,feeds::NEWS,out,age,failed));
  assert(previous==out.list[0].title);
  auto *weather=cJSON_GetObjectItem(root,"weather");
  cJSON_ReplaceItemInObject(weather,"stale",cJSON_CreateTrue());
  assert(summary::read(root,feeds::WEATHER,out,age,failed) && failed && !out.rain);
  auto *cards=cJSON_GetObjectItem(weather,"cards");
  cJSON_AddItemToArray(cards,cJSON_CreateArray());
  assert(!summary::read(root,feeds::WEATHER,out,age,failed));
  cJSON_Delete(root);
  std::cout<<"OK"<<std::endl;
}
