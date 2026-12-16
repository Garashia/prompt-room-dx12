#pragma once
#include "json.hpp"
#include <array>
#include <deque>
#include <limits>
#include <optional>
#include <set>
namespace pr {
constexpr float pi=3.14159265358979f;
struct Vec {float x=0,y=0,z=0;};
inline Vec operator+(Vec a,Vec b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec operator-(Vec a,Vec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec operator*(Vec a,float f){return {a.x*f,a.y*f,a.z*f};}
inline Vec mul(Vec a,Vec b){return {a.x*b.x,a.y*b.y,a.z*b.z};}
inline Vec rotate(Vec v,Vec r){float c=std::cos(r.x),s=std::sin(r.x);v={v.x,v.y*c-v.z*s,v.y*s+v.z*c};c=std::cos(r.y);s=std::sin(r.y);v={v.x*c+v.z*s,v.y,-v.x*s+v.z*c};c=std::cos(r.z);s=std::sin(r.z);return {v.x*c-v.y*s,v.x*s+v.y*c,v.z};}
struct Part{std::string shape;Vec size,pos,rot;uint32_t color=0xB7C8A6;bool glow=false;};
struct Item{int id=0;std::string name,prompt,source="demo";std::vector<Part> parts;float x=0,z=0,yaw=0,scale=1;};
struct RoomType{const char* name;float width,height;int objects,parts;};
inline constexpr RoomType types[]={{"S",6,3.2f,24,480},{"M",10,3.8f,40,800},{"L",14,4.5f,64,1280}};
struct Room{int id=0,type=1;std::string name;bool free=false;std::vector<Item> items;};
struct Project{int nextId=1,active=0;std::vector<Room> rooms;};
inline int partCount(const Room&r){int n=0;for(auto&i:r.items)n+=int(i.parts.size());return n;}
struct Bounds{Vec lo{1e9f,1e9f,1e9f},hi{-1e9f,-1e9f,-1e9f};void include(Vec p){lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};}};
inline Bounds bounds(const Item&i){Bounds b;for(const auto&p:i.parts)for(int x:{-1,1})for(int y:{-1,1})for(int z:{-1,1}){Vec v=rotate(mul(p.size,{x*.5f,y*.5f,z*.5f}),p.rot)+p.pos;v=rotate(v*i.scale,{0,i.yaw,0})+Vec{i.x,0,i.z};b.include(v);}return b;}
inline void ground(Item&i){auto b=bounds(i);float d=b.lo.y/i.scale;for(auto&p:i.parts)p.pos.y-=d;}
inline bool overlap(const Bounds&a,const Bounds&b){constexpr float ep=.002f;return a.lo.x<b.hi.x-ep&&a.hi.x>b.lo.x+ep&&a.lo.y<b.hi.y-ep&&a.hi.y>b.lo.y+ep&&a.lo.z<b.hi.z-ep&&a.hi.z>b.lo.z+ep;}
inline bool vecRange(Vec v,float a,float b){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&v.x>=a&&v.x<=b&&v.y>=a&&v.y<=b&&v.z>=a&&v.z<=b;}
inline bool validPart(const Part&p){static const std::set<std::string> shapes={"box","sphere","cylinder","cone","torus","icosahedron"};return shapes.count(p.shape)&&vecRange(p.size,.05f,4)&&vecRange(p.pos,-4,8)&&vecRange(p.rot,-6.3f,6.3f)&&p.color<=0xffffff;}
inline std::string validate(const Room&r,const Item&i,int excluded=0){if(r.type<0||r.type>2)return "invalid room";auto t=types[r.type];int existing=0,parts=0;bool matched=!excluded;for(auto&o:r.items){if(o.id==excluded){matched=true;continue;}++existing;parts+=int(o.parts.size());}if(!matched)return "stale selection";if(i.parts.empty()||i.parts.size()>32||!std::all_of(i.parts.begin(),i.parts.end(),validPart)||i.name.empty()||i.name.size()>320||i.prompt.size()>2000||!std::isfinite(i.x)||!std::isfinite(i.z)||!std::isfinite(i.yaw)||i.yaw<0||i.yaw>2*pi+.001f||!std::isfinite(i.scale)||i.scale<.4f||i.scale>1.8f)return "invalid furniture";if(existing+1>t.objects)return "object limit";if(parts+int(i.parts.size())>t.parts)return "part limit";auto b=bounds(i);float h=t.width*.5f;if(b.lo.x<-h-.001f||b.hi.x>h+.001f||b.lo.z<-h-.001f||b.hi.z>h+.001f||b.lo.y<-.002f||b.hi.y>t.height+.001f)return "outside room";if(!r.free)for(auto&o:r.items)if(o.id!=excluded&&overlap(b,bounds(o)))return "overlap";return "";}
inline bool findSpace(const Room&r,Item&i,int excluded=0){float h=types[r.type].width/2;float ox=i.x,oz=i.z;for(float d=0;d<=h*2;d+=.5f)for(float z=-d;z<=d;z+=.5f)for(float x=-d;x<=d;x+=.5f){if(std::abs(x)<d&&std::abs(z)<d)continue;i.x=ox+x;i.z=oz+z;if(validate(r,i,excluded).empty())return true;}i.x=ox;i.z=oz;return false;}
inline Part part(std::string shape,Vec size,Vec pos,uint32_t color,Vec rot={},bool glow=false){return {std::move(shape),size,pos,rot,color,glow};}
inline std::string clipUtf8(std::string_view s,size_t max){if(s.size()<=max)return std::string(s);size_t n=max;while(n>0&&(static_cast<unsigned char>(s[n])&0xc0)==0x80)--n;return std::string(s.substr(0,n));}
inline bool isLampPrompt(std::string_view s) {
    return s.find("ランプ")!=s.npos || s.find("lamp")!=s.npos || s.find("照明")!=s.npos;
}
inline Item demo(std::string prompt){Item i;i.prompt=std::move(prompt);i.name=i.prompt.empty()?"Object":clipUtf8(i.prompt,320);auto s=i.prompt;auto has=[&](std::string_view t){return s.find(t)!=std::string::npos;};uint32_t c=0xB7A1DD;if(has("青")||has("blue"))c=0x6DACE1;else if(has("赤")||has("red"))c=0xE07877;else if(has("緑")||has("green"))c=0x83BB93;else if(has("黄色")||has("yellow"))c=0xE7C66C;else if(has("白")||has("white"))c=0xE7E2D7;
 // The offline set uses the same primitives and save limits as generated items.
 constexpr uint32_t brass=0xF3B965,plum=0x533E62,ivory=0xFFE9CB;
 if(isLampPrompt(s)){
    i.parts={
        part("cylinder",{.56f,.12f,.56f},{0,.06f,0},plum),
        part("cylinder",{.46f,.06f,.46f},{0,.15f,0},brass),
        part("cone",{.32f,.32f,.32f},{0,.33f,0},plum),
        part("cylinder",{.08f,1.23f,.08f},{0,.90f,0},brass),
        part("sphere",{.21f,.21f,.21f},{0,1.25f,0},brass),
        part("sphere",{.74f,.74f,.74f},{0,1.68f,0},c,{},true),
        part("torus",{1.35f,1.35f,.095f},{0,1.68f,0},brass,{1.1f,0,.4f}),
        part("sphere",{.16f,.16f,.16f},{.49f,1.89f,0},ivory,{},true),
        part("cone",{.15f,.21f,.15f},{0,2.12f,0},brass)
    };
 }else if(has("机")||has("table")||has("デスク")){
    i.parts={
        part("box",{1.9f,.13f,1.05f},{0,1,0},c),
        part("box",{1.86f,.055f,1.01f},{0,.918f,0},brass),
        part("box",{1.75f,.13f,.96f},{0,.844f,0},plum),
        part("box",{.50f,.085f,.38f},{-.36f,1.108f,-.14f},0x355174,{0,.17f,0}),
        part("box",{.45f,.05f,.36f},{-.36f,1.112f,-.12f},ivory,{0,.17f,0}),
        part("box",{.18f,.055f,.18f},{-.36f,1.14f,-.14f},brass,{0,.78f,0}),
        part("cylinder",{.20f,.18f,.20f},{.41f,1.156f,.05f},ivory),
        part("cylinder",{.16f,.05f,.16f},{.41f,1.225f,.05f},0x87473a),
        part("torus",{.14f,.14f,.05f},{.52f,1.16f,.05f},ivory)
    };
    for(float side:{-1.f,1.f}){
        i.parts.push_back(part("icosahedron",{.55f,.8f,.55f},{side*.62f,.44f,0},side<0?0x82CDCA:0x958EDC));
        i.parts.push_back(part("cylinder",{.49f,.09f,.49f},{side*.62f,.045f,0},plum));
        i.parts.push_back(part("cylinder",{.39f,.07f,.39f},{side*.62f,.113f,0},brass));
    }
 }else if(has("ソファ")||has("sofa")||has("月")){
    i.parts={
        part("box",{2,.26f,.85f},{0,.35f,0},c),
        part("box",{1.97f,.06f,.82f},{0,.205f,0},brass),
        part("box",{1.91f,.61f,.23f},{0,.72f,-.34f},c),
        part("torus",{1.90f,1.22f,.19f},{0,.92f,-.35f},brass),
        part("sphere",{1.52f,1.05f,.22f},{0,.90f,-.33f},c),
        part("box",{.37f,.37f,.18f},{.5f,.81f,-.02f},0x367D87,{-.24f,0,.22f}),
        part("box",{.38f,.38f,.18f},{-.5f,.81f,-.02f},0xE9947A,{-.24f,0,-.21f})
    };
    for(float side:{-1.f,1.f}){
        i.parts.push_back(part("box",{.19f,.43f,.85f},{.90f*side,.6f,0},c));
        i.parts.push_back(part("box",{.78f,.14f,.65f},{.4f*side,.535f,.1f},c));
        i.parts.push_back(part("sphere",{.08f,.08f,.06f},{.50f*side,.82f,.08f},brass));
        for(float z:{-.31f,.31f})
            i.parts.push_back(part("cylinder",{.13f,.19f,.13f},{.8f*side,.095f,z},plum));
    }
 }
 else if(has("椅子")||has("chair"))i.parts={part("cylinder",{.8f,.18f,.8f},{0,.62f,0},c),part("sphere",{.8f,.95f,.3f},{0,1,-.3f},c),part("cone",{.65f,.6f,.65f},{0,.3f,0},0x7C818B)};
 else {uint32_t h=2166136261u;for(unsigned char ch:s)h=(h^ch)*16777619u;const char* shapes[]={"box","sphere","cylinder","cone","torus","icosahedron"};i.parts.push_back(part("cylinder",{.9f,.14f,.9f},{0,.07f,0},0x5C655F));for(int k=0;k<4;k++)i.parts.push_back(part(shapes[(h>>(k*4))%6],{.55f,.55f,.55f},{std::sin(float(k+h%6))*.25f,.42f+k*.32f,std::cos(float(k))*.2f},k%2?0x83B7AD:c,{.2f*k,0,.2f*k},k==3));}
 if(has("光る")||has("glow")){i.parts.front().glow=true;}if(has("巨大")||has("big"))i.scale=1.35f;else if(has("小さ")||has("tiny"))i.scale=.65f;ground(i);return i;}
inline Project initial(){Project p;Room r;r.id=p.nextId++;r.name="月の工房";for(auto s:{"三日月のソファ","青い結晶の机","紫の惑星ランプ"}){auto i=demo(s);i.id=p.nextId++;i.x=(float(r.items.size())-1)*2.7f;i.z=r.items.size()==1?1.5f:-1.4f;r.items.push_back(std::move(i));}p.rooms.push_back(std::move(r));return p;}
inline Json vec(Vec v){return Json::Array{double(v.x),double(v.y),double(v.z)};}
inline Vec readVec(const Json&j){auto&a=j.arr();if(a.size()!=3)throw std::runtime_error("vec3");return{float(a[0].num()),float(a[1].num()),float(a[2].num())};}
inline int integer(const Json&j,int lo,int hi){double n=j.num();if(!std::isfinite(n)||std::trunc(n)!=n||n<lo||n>hi)throw std::runtime_error("integer");return int(n);}
inline std::string bounded(const Json&j,size_t max){auto s=j.str();if(s.empty()||s.size()>max||s.find('\0')!=std::string::npos)throw std::runtime_error("text length");return s;}
inline uint32_t color(const std::string&s){if(s.size()!=7||s[0]!='#')throw std::runtime_error("color");uint32_t n;auto r=std::from_chars(s.data()+1,s.data()+7,n,16);if(r.ec!=std::errc()||r.ptr!=s.data()+7)throw std::runtime_error("color");return n;}
inline Part parsePart(const Json&j){Part p;p.shape=bounded(j.at("shape"),20);p.size=readVec(j.at("size"));p.pos=readVec(j.at("position"));p.rot=j.has("rotation")?readVec(j.at("rotation")):Vec{};p.glow=j.has("glow")&&j.at("glow").boolean();p.color=color(j.at("color").str());if(!validPart(p))throw std::runtime_error("invalid part");return p;}
inline Json partJson(const Part&p){std::ostringstream s;s<<'#'<<std::hex<<std::setw(6)<<std::setfill('0')<<p.color;return Json::Object{{"shape",p.shape},{"size",vec(p.size)},{"position",vec(p.pos)},{"rotation",vec(p.rot)},{"glow",p.glow},{"color",s.str()}};}
inline Item modelItem(std::string_view output,std::string prompt){if(output.size()>65536)throw std::runtime_error("model output too long");Json j=Parser(output).parse();for(auto&[k,v]:j.obj())if(k!="name"&&k!="parts"&&k!="description")throw std::runtime_error("unknown model field");Item i;i.name=bounded(j.at("name"),320);i.prompt=std::move(prompt);i.source="qwen-local";auto&a=j.at("parts").arr();if(a.empty()||a.size()>32)throw std::runtime_error("part count");for(auto&v:a){for(auto&[k,q]:v.obj())if(k!="shape"&&k!="size"&&k!="position"&&k!="rotation"&&k!="color"&&k!="glow")throw std::runtime_error("unknown part field");auto p=parsePart(v);if(!vecRange(p.pos,-4,4))throw std::runtime_error("position");i.parts.push_back(p);}ground(i);return i;}
inline Json toJson(const Project&p){Json::Array rooms;for(auto&r:p.rooms){Json::Array items;for(auto&i:r.items){Json::Array parts;for(auto&part:i.parts)parts.push_back(partJson(part));items.emplace_back(Json::Object{{"id",i.id},{"name",i.name},{"prompt",i.prompt},{"source",i.source},{"parts",parts},{"x",double(i.x)},{"z",double(i.z)},{"yaw",double(i.yaw)},{"scale",double(i.scale)}});}rooms.emplace_back(Json::Object{{"id",r.id},{"type",r.type},{"name",r.name},{"free",r.free},{"items",items}});}return Json::Object{{"schemaVersion",1},{"nextId",p.nextId},{"active",p.active},{"rooms",rooms}};}
inline Project fromJson(const Json&j){if(integer(j.at("schemaVersion"),1,1)!=1)throw std::runtime_error("version");Project p;p.nextId=integer(j.at("nextId"),1,100000000);auto&rs=j.at("rooms").arr();if(rs.empty()||rs.size()>12)throw std::runtime_error("room count");p.active=integer(j.at("active"),0,int(rs.size()-1));std::set<int> ids;for(auto&jr:rs){Room r;r.id=integer(jr.at("id"),1,p.nextId-1);if(!ids.insert(r.id).second)throw std::runtime_error("duplicate id");r.type=integer(jr.at("type"),0,2);r.name=bounded(jr.at("name"),192);r.free=jr.at("free").boolean();auto&items=jr.at("items").arr();if(items.size()>size_t(types[r.type].objects))throw std::runtime_error("too many furniture");for(auto&ji:items){Item i;i.id=integer(ji.at("id"),1,p.nextId-1);if(!ids.insert(i.id).second)throw std::runtime_error("duplicate id");i.name=bounded(ji.at("name"),320);i.prompt=ji.at("prompt").str();i.source=bounded(ji.at("source"),30);if(i.source!="demo"&&i.source!="qwen-local"&&i.source!="import")throw std::runtime_error("source");i.x=float(ji.at("x").num());i.z=float(ji.at("z").num());i.yaw=float(ji.at("yaw").num());i.scale=float(ji.at("scale").num());auto&a=ji.at("parts").arr();if(a.empty()||a.size()>32)throw std::runtime_error("part count");for(auto&v:a)i.parts.push_back(parsePart(v));auto err=validate(r,i);if(!err.empty())throw std::runtime_error(err);r.items.push_back(i);}p.rooms.push_back(r);}return p;}
// UI coordinates are mapped onto the floor before snapping. A held object
// keeps its grab offset instead of jumping to its centre when a drag starts.
inline Vec snapPosition(Vec position, float step) {
    if (step <= 0) return position;
    return {std::round(position.x/step)*step, 0, std::round(position.z/step)*step};
}

struct Grab {
    int id = 0;
    Vec offset{};
    static Grab start(const Item& item, Vec floor) {
        return {item.id, {item.x - floor.x, 0, item.z - floor.z}};
    }
    void update(Item& candidate, Vec floor, float step) const {
        Vec position = snapPosition(floor + offset, step);
        candidate.x = position.x;
        candidate.z = position.z;
    }
};

inline bool hasCapacity(const Room& room, const Item& item) {
    auto t = types[room.type];
    return int(room.items.size()) < t.objects &&
           partCount(room) + int(item.parts.size()) <= t.parts;
}

class Editor {
    std::deque<Project> undo_,redo_;
public:
    Project project=initial();
    Room& room() { return project.rooms.at(project.active); }
    const Room& room() const { return project.rooms.at(project.active); }
    void replace(Project p) {
        project=std::move(p);
        undo_.clear();
        redo_.clear();
    }
    void checkpoint() {
        undo_.push_back(project);
        if(undo_.size()>50) undo_.pop_front();
        redo_.clear();
    }
    bool canUndo() const { return !undo_.empty(); }
    bool canRedo() const { return !redo_.empty(); }
    bool undo() {
        if(!canUndo()) return false;
        redo_.push_back(project);
        project=std::move(undo_.back());
        undo_.pop_back();
        return true;
    }
    bool redo() {
        if(!canRedo()) return false;
        undo_.push_back(project);
        project=std::move(redo_.back());
        redo_.pop_back();
        return true;
    }
    bool newRoom(std::string name,int t) {
        if(project.rooms.size()>=12||t<0||t>2||name.empty()||name.size()>192)return false;
        checkpoint();
        Room r;
        r.id=project.nextId++;
        r.type=t;
        r.name=std::move(name);
        project.rooms.push_back(std::move(r));
        project.active=int(project.rooms.size()-1);
        return true;
    }
    bool deleteRoom() {
        if(project.rooms.size()==1) return false;
        checkpoint();
        project.rooms.erase(project.rooms.begin()+project.active);
        project.active=std::min(project.active,int(project.rooms.size()-1));
        return true;
    }
    bool cloneRoom() {
        if(project.rooms.size()>=12) return false;
        checkpoint();
        Room r=room();
        r.id=project.nextId++;
        r.name="Copy "+clipUtf8(r.name,180);
        for(auto& i:r.items) i.id=project.nextId++;
        project.rooms.push_back(std::move(r));
        project.active=int(project.rooms.size()-1);
        return true;
    }
    std::string commit(Item i,int replaceId=0) {
        return commitTo(project.active,std::move(i),replaceId);
    }
    // Previewing a room transfer does not modify project.active. One undo
    // restores the active room, original selection data and destination items.
    std::string commitTo(int roomIndex,Item i,int replaceId=0) {
        if(roomIndex<0 || roomIndex>=int(project.rooms.size()) ||
           (replaceId && roomIndex!=project.active)) return "stale selection";
        auto& dst=project.rooms[roomIndex];
        auto err=validate(dst,i,replaceId);
        if(!err.empty())return err;
        checkpoint();
        if(replaceId) {
            i.id=replaceId;
            for(auto& o:dst.items) {
                if(o.id==replaceId) {o=std::move(i);break;}
            }
        } else {
            i.id=project.nextId++;
            dst.items.push_back(std::move(i));
        }
        project.active=roomIndex;
        return "";
    }
    bool erase(int id) {
        auto& items=room().items;
        auto pos=std::find_if(items.begin(),items.end(),[&](auto&i){return i.id==id;});
        if(pos==items.end())return false;
        checkpoint();
        items.erase(pos);
        return true;
    }
};
}
