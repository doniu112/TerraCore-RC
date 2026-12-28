#include "../main/ConfigJson.h"
#include <cassert>
#include <cstring>
#include <iostream>
using namespace rc20;
int main(){
    Config c=defaults(),other{};
    c.profiles[2].ch[4]=make("Test",INCREMENT,LX,LY);
    c.profiles[2].ch[4].rampMs=300;
    c.profiles[2].mix[0]={true,0,1,-80,LB};
    auto root=encode(c);char* body=cJSON_PrintUnformatted(root);
    assert(body&&parseConfig(body,other));assert(valid(other));
    assert(other.profiles[2].ch[4].mode==INCREMENT);
    assert(other.profiles[2].ch[4].rampMs==300);
    assert(other.profiles[2].mix[0].weight==-80);
    cJSON_free(body);cJSON_Delete(root);
    assert(!parseConfig("{}",other));
    assert(!parseConfig("{\"schema\":1,\"active\":5,\"profiles\":[]}",other));
    c.profiles[0].ch[0].min=2000;
    root=encode(c);body=cJSON_PrintUnformatted(root);
    assert(!parseConfig(body,other));
    cJSON_free(body);cJSON_Delete(root);
    std::cout<<"JSON round-trip and validation passed\n";
}
