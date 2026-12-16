#include "room.hpp"
#include "visual.hpp"
#include "tutorial.hpp"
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

 // A non-central grab, free drag and fine grid must not mutate the source.
 Item saved = demo("赤い椅子");
 saved.x = 1; saved.z = -2; saved.id=5;
 auto grip = Grab::start(saved, {1.2f,0,-1.8f});
 auto ghost = saved;
 grip.update(ghost,{2.34f,0,0},0.5f);
 assert(ghost.x == 2 && ghost.z == 0);
 grip.update(ghost,{2.34f,0,0},0.1f);
 assert(std::abs(ghost.x-2.1f)<0.001f && std::abs(ghost.z+0.2f)<0.001f);
 grip.update(ghost,{2.34f,0,0},0);
 assert(std::abs(ghost.x-2.14f)<0.001f && saved.x==1 && saved.z==-2);
 // Copy across non-adjacent rooms, undo/redo, bad destination, full budget.
 Editor copies;
 assert(copies.newRoom("second",1));
 assert(copies.newRoom("third",0));
 copies.project.active=0;
 auto fingerprint=dump(toJson(copies.project));
 auto candidate=copies.room().items.at(2);
 auto sourceID=candidate.id;
 candidate.x=0;candidate.z=0;
 assert(hasCapacity(copies.project.rooms[2],candidate));
 assert(copies.commitTo(8,candidate)=="stale selection");
 assert(copies.commitTo(2,candidate,sourceID)=="stale selection");
 assert(dump(toJson(copies.project))==fingerprint);
 assert(copies.commitTo(2,candidate).empty());
 assert(copies.project.active==2 && copies.room().items[0].id!=sourceID);
 assert(copies.project.rooms[0].items.at(2).id==sourceID);
 assert(copies.undo() && dump(toJson(copies.project))==fingerprint);
 assert(copies.redo() && copies.project.active==2 && copies.room().items.size()==1);
 assert(!hasCapacity(m,candidate) && !hasCapacity(b,candidate));
 assert(copies.commitTo(2,candidate)=="overlap");
 assert(copies.undo() && dump(toJson(copies.project))==fingerprint);
 Visual look;
 std::set<std::string> names;
 assert(look.active()==0);
 for(int k=0;k<styleCount;++k) {
     look.select(k);
     assert(look.active()==k&&names.insert(styles[k].key).second);
     for(int level:{25,50,75,100}) {
         look.strength=level;
         look.compare=true;
         auto restored=Visual::decode(look.encode());
         assert(look.active()==0&&restored.active()==k&&restored.strength==level);
         look.compare=false;
     }
 }
 look.select(styleCount);assert(look.active()==0);
 look.select(-1);assert(look.active()==styleCount-1);
 look.held=true;assert(look.active()==0);
 for(auto bad:{"", "[]", "broken", R"({"style":"wire","strength":35})", R"({"style":"unknown","strength":25})"}) {
     auto v=Visual::decode(bad);
     assert(v.active()==0&&v.strength==100);
 }
 // The tutorial is a complete playable room even without a model/renderer.
 auto practice=tutorialProject();
 auto bytes=dump(toJson(practice));
 assert(dump(toJson(fromJson(Parser(bytes).parse())))==bytes);
 Editor lesson;
 lesson.replace(practice);
 assert(!lesson.canUndo()&&lesson.room().items.size()==5&&!lesson.room().free);
 for(const auto& part:lesson.room().items)assert(validate(lesson.room(),part,part.id).empty());
 Tutorial t(true);
 assert(t.current==Tutorial::Rewrite&&t.completed()==0&&t.total==4);
 t.choose(Tutorial::Style);
 t.credit(Tutorial::Style);
 t.credit(Tutorial::Style);
 assert(t.completed()==1&&t.current==Tutorial::Rewrite);
 auto desk=lesson.room().items.front();
 auto next=demo("赤い結晶の机");
 next.id=desk.id;next.x=desk.x;next.z=desk.z;
 assert(lesson.commit(next,desk.id).empty());
 t.confirmed(desk,next);
 assert(t.current==Tutorial::Move&&!t.finished());
 desk=next;
 next.yaw+=pi/4;
 t.confirmed(desk,next);
 assert(!t.learned[Tutorial::Move]);
 next.yaw=0;
 next.x+=.5f;
 assert(lesson.commit(next,desk.id).empty());
 t.confirmed(desk,next);
 assert(t.current==Tutorial::AddLamp);
 t.confirmed({},demo("赤い椅子"));
 assert(!t.finished());
 auto lamp=demo("黄色く光るランプ");
 assert(findSpace(lesson.room(),lamp)&&lesson.commit(lamp).empty());
 t.confirmed({},lamp);
 assert(t.finished()&&t.completed()==4&&t.current==Tutorial::Count);
 Tutorial fallback(false);
 fallback.choose(Tutorial::Style);
 fallback.credit(Tutorial::Style);
 assert(fallback.current==0&&fallback.completed()==0&&fallback.total==3);
 fallback.confirmed(desk,demo("別の机"));
 fallback.confirmed(desk,next);
 fallback.confirmed({},demo("lamp"));
 assert(fallback.finished());
 Tutorial resize(true);
 resize.choose(Tutorial::Style);
 resize.effectsUnavailable();
 assert(resize.current==Tutorial::Rewrite&&resize.total==3);
 t.effectsUnavailable();
 assert(t.finished()&&t.completed()==4);
 Tutorial lastStep(true);
 for(auto goal:{Tutorial::Rewrite,Tutorial::AddLamp,Tutorial::Move})lastStep.credit(goal);
 lastStep.effectsUnavailable();
 assert(lastStep.finished()&&lastStep.current==Tutorial::Count);
 std::cout<<"core tests passed\n";
}
