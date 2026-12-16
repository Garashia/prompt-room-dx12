#pragma once
#include "room.hpp"

namespace pr {
// These are skills the player has demonstrated, not a checklist of objects
// that must remain in the room. Undo does not take a learned skill away.
struct Tutorial {
    enum Goal { Rewrite, Move, AddLamp, Style, Count };
    std::array<bool,Count> learned{};
    int total, current=Rewrite;

    explicit Tutorial(bool effects):total(effects?Count:Style){}
    int completed() const {return int(std::count(learned.begin(),learned.end(),true));}
    bool finished() const {return completed()==total;}
    void choose(int goal) {
        if(goal>=0 && goal<total)current=goal;
    }
    void effectsUnavailable() {
        // Resizing can drop the post-process texture mid-lesson. Keep any
        // earned credit, and never require an unavailable action to finish.
        if(total==Style||learned[Style])return;
        total=Style;
        if(current==Style) {
            current=0;
            while(current<total&&learned[current])++current;
            if(current==total)current=Count;
        }
    }
    void credit(Goal goal) {
        if(goal>=total || learned[goal])return;
        learned[goal]=true;
        if(finished()){current=Count;return;}
        if(learned[current]){
            do {current=(current+1)%total;} while(learned[current]);
        }
    }
    // Only called after Editor::commitTo succeeds. The old item is a value
    // copied before the editor invalidates references into the project.
    void confirmed(const std::optional<Item>& old,const Item& placed) {
        if(old) {
            if(old->prompt!=placed.prompt)credit(Rewrite);
            if(std::abs(old->x-placed.x)>.001f || std::abs(old->z-placed.z)>.001f)
                credit(Move);
        } else if(isLampPrompt(placed.prompt))credit(AddLamp);
    }
};

// A deterministic S room, independent of the active project and all save
// files. Keep the centre and the two front corners clear for placement.
inline Project tutorialProject() {
    Project p;
    Room r;
    r.id=p.nextId++; r.name="月夜のアトリエ"; r.type=0;
    auto add=[&](Item i,float x,float z) {
        i.id=p.nextId++;i.x=x;i.z=z;
        r.items.push_back(std::move(i));
    };
    auto desk=demo("青い結晶の机");
    desk.name="結晶の机";
    add(std::move(desk),.5f,-.75f);

    auto decor=[](const char* name,const char* prompt) {
        Item i;
        i.name=name;i.prompt=prompt;i.source="import";
        return i;
    };
    constexpr uint32_t walnut=0x744236,oak=0xCB7850,honey=0xFFBE66,
        ink=0x292849,cream=0xFFEAC3,coral=0xE96953,teal=0x208C88;
    auto window=decor("月明かりの窓","星と金色の月が浮かぶ、夜の街の出窓");
    auto& sky=window.parts;
    sky.push_back(part("box",{3.46f,1.94f,.10f},{0,1.98f,0},walnut));
    sky.push_back(part("box",{3.31f,1.78f,.06f},{0,1.98f,.055f},0x25366A));
    sky.push_back(part("box",{3.30f,.72f,.05f},{0,1.46f,.09f},0x705A97));
    sky.push_back(part("cylinder",{.68f,.08f,.68f},{.62f,2.31f,.1f},0xFFDF82,{pi/2,0,0},true));
    for(int k=0;k<9;++k){
        float h=.26f+.08f*((k*7)%5);
        sky.push_back(part("box",{.37f,h,.06f},{(k-4)*.36f,1.10f+h/2,.13f},ink));
    }
    for(Vec pt:std::array<Vec,5>{{{-1.4f,2.50f,.12f},{-.85f,2.13f,.12f},{-.43f,2.56f,.12f},
                                  {.01f,2.13f,.12f},{1.28f,2.51f,.12f}}}){
        sky.push_back(part("box",{.06f,.19f,.06f},pt,cream,{},true));
        sky.push_back(part("box",{.14f,.06f,.06f},pt,cream,{},true));
    }
    for(float x:{-1.13f,.16f})sky.push_back(part("box",{.07f,1.84f,.10f},{x,1.98f,.17f},oak));
    sky.push_back(part("box",{3.60f,.11f,.28f},{0,1.06f,.15f},honey));
    add(std::move(window),.40f,-2.87f);

    auto shelf=decor("絵の具の棚","画集と色とりどりの絵の具を飾った木の棚");
    auto& books=shelf.parts;
    books.push_back(part("box",{2.20f,2.30f,.10f},{0,1.15f,-.23f},walnut));
    for(float x:{-1.09f,1.09f})books.push_back(part("box",{.12f,2.32f,.58f},{x,1.16f,0},oak));
    for(float y:{.12f,.84f,1.56f,2.28f})books.push_back(part("box",{2.38f,.10f,.64f},{0,y,0},honey));
    constexpr uint32_t colors[]={teal,cream,coral,0x8176C3,0xFFAC34,0x66BCA2};
    for(int j=0;j<3;++j)for(int k=0;k<6;++k){
        float h=.35f+.08f*((j+3*k)%4);
        books.push_back(part("box",{.29f,h,.4f},{(k-2.5f)*.32f,.17f+.72f*j+h/2,0},colors[(k+j*2)%6]));
    }
    shelf.yaw=pi/2;
    add(std::move(shelf),-2.62f,-1.43f);

    auto plant=decor("窓辺の鉢植え","素焼きの鉢に植えた大きな丸い葉の観葉植物");
    plant.parts={part("cylinder",{.60f,.54f,.60f},{0,.27f,0},coral),
                 part("cylinder",{.70f,.12f,.70f},{0,.54f,0},honey),
                 part("cylinder",{.07f,1.13f,.07f},{0,1.04f,0},teal)};
    for(int k=0;k<9;++k){
        float a=std::fmod(2.4f*k,2*pi);
        plant.parts.push_back(part("sphere",{.39f,.70f,.16f},
            {.24f*std::sin(a),.9f+.11f*k,.24f*std::cos(a)},k%2?0x5DC889:teal,{.7f,a,0}));
    }
    add(std::move(plant),-1.72f,-1.92f);

    auto seat=decor("空色の長椅子","青緑の長椅子に朱色と蜂蜜色のクッション");
    auto& cushions=seat.parts;
    cushions.push_back(part("box",{2.12f,.39f,.89f},{0,.27f,0},0x146568));
    cushions.push_back(part("box",{2.10f,.72f,.24f},{0,.78f,-.38f},teal));
    for(float x:{-.5f,.5f}) {
        cushions.push_back(part("box",{.96f,.18f,.72f},{x,.53f,.10f},0x47BAAC));
        cushions.push_back(part("box",{.45f,.44f,.22f},{x,.84f,-.07f},x<0?coral:honey,{-.18f,0,x*.32f}));
    }
    for(float x:{-1.f,1.f})cushions.push_back(part("box",{.14f,.42f,.9f},{x,.59f,0},teal));
    seat.yaw=pi/2;
    add(std::move(seat),-2.34f,1.36f);
    p.rooms.push_back(std::move(r));
    return p;
}
}
