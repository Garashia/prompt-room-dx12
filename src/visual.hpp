#pragma once
#include "json.hpp"
#include <array>

namespace pr {
struct StyleEntry {
    const char* key;
    const wchar_t* label;
};
// Index is the HLSL selector. Only the stable, nonlocalized key is serialized.
inline constexpr StyleEntry styles[]={
    {"standard", L"標準"},          {"wire", L"ワイヤーメッシュ"},
    {"blueprint", L"青写真"},       {"clay", L"白い模型"},
    {"pixel", L"レトロドット"},      {"crt", L"ブラウン管"},
    {"lcd", L"携帯液晶"},           {"neon", L"ネオン"},
    {"cel", L"セル画"},             {"pen", L"ペン画"},
    {"comic", L"コミック"},         {"pastel", L"パステル"},
    {"sunset", L"夕暮れ"},          {"moon", L"月明かり"},
    {"noir", L"白黒フィルム"},       {"sepia", L"古写真"}
};
inline constexpr int styleCount=int(std::size(styles));
struct Visual {
    int index=0;
    int strength=100;
    bool compare=false,held=false;
    int active()const {return compare||held?0:index;}
    void select(int id){
        index=(id%styleCount+styleCount)%styleCount;
        compare=held=false;
    }
    std::string encode()const {
        return dump(Json::Object{{"style",styles[index].key},{"strength",strength}});
    }
    static Visual decode(std::string_view bytes) {
        if(bytes.size()>4096)return {};
        try{
            auto json=Parser(bytes).parse();
            const auto& key=json.at("style").str();
            auto value=json.at("strength").num();
            if(value!=25&&value!=50&&value!=75&&value!=100)return {};
            for(int k=0;k<styleCount;++k)
                if(key==styles[k].key)return {k,int(value)};
        }catch(const std::exception&){}
        return {};
    }
};
}
