#include "room.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <iostream>
using namespace pr;
int main(){
 Editor e;assert(e.room().items.size()==3);for(auto&i:e.room().items)assert(validate(e.room(),i,i.id).empty());auto original=dump(toJson(e.project));assert(dump(toJson(fromJson(Parser(original).parse())))==original);
 assert(e.newRoom("空室",0));assert(e.room().items.empty());auto i=demo("青い椅子");assert(e.commit(i).empty());int id=e.room().items.back().id;auto old=e.room().items.back();auto replacement=demo("赤いランプ");replacement.x=old.x;replacement.z=old.z;assert(e.commit(replacement,id).empty());assert(e.room().items.back().id==id);assert(e.undo());assert(e.room().items.back().prompt==old.prompt);assert(e.redo());assert(e.room().items.back().prompt=="赤いランプ");
 assert(e.cloneRoom());assert(e.room().items[0].id!=id);assert(e.deleteRoom());assert(e.undo());
 while(e.project.rooms.size()<12){assert(e.newRoom("room",1));}assert(!e.newRoom("overflow",1));
 Room m;m.type=1;m.free=true;Item chair=demo("椅子");for(int k=1;k<=40;++k){chair.id=k;assert(validate(m,chair).empty());m.items.push_back(chair);}assert(validate(m,chair)=="object limit");assert(validate(m,chair,1).empty());chair.x=100;assert(validate(m,chair,1)=="outside room");
 Room b;b.type=1;b.free=true;Item many;many.name="many";many.parts.assign(32,part("box",{.1f,.1f,.1f},{0,.05f,0},0xffffff));for(int k=1;k<=25;k++){many.id=k;assert(validate(b,many).empty());b.items.push_back(many);}assert(partCount(b)==800);assert(validate(b,many)=="part limit");
 auto q=modelItem(R"({"name":"chair","parts":[{"shape":"box","size":[1,1,1],"position":[0,0,0],"color":"#5188aa"}]})","chair");assert(q.source=="qwen-local");assert(bounds(q).lo.y==0);
 for(auto malformed:{"{\"x\":NaN}","{\"x\":1,\"x\":2}","[1,]","{\"a\":1}x"}){bool fail=false;try{Parser(malformed).parse();}catch(...){fail=true;}assert(fail);}
 bool fail=false;try{modelItem(R"({"name":"x","parts":[{"shape":"script","size":[1,1,1],"position":[0,0,0],"color":"#ffffff"}]})","x");}catch(...){fail=true;}assert(fail);
 std::cout<<"core tests passed\n";
}
