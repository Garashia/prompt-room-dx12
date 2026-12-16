#pragma once
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>
#include <vector>
namespace pr {
struct Json {
 using Array=std::vector<Json>; using Object=std::map<std::string,Json>;
 std::variant<std::nullptr_t,bool,double,std::string,Array,Object> v=nullptr;
 Json()=default; Json(bool x):v(x){} Json(double x):v(x){} Json(int x):v(double(x)){} Json(std::string x):v(std::move(x)){} Json(const char*x):v(std::string(x)){} Json(Array x):v(std::move(x)){} Json(Object x):v(std::move(x)){}
 const Object& obj()const{return std::get<Object>(v);} const Array& arr()const{return std::get<Array>(v);} const std::string& str()const{return std::get<std::string>(v);} double num()const{return std::get<double>(v);} bool boolean()const{return std::get<bool>(v);}
 const Json& at(std::string_view k)const{auto i=obj().find(std::string(k));if(i==obj().end())throw std::runtime_error("missing field");return i->second;}
 bool has(std::string_view k)const{return obj().count(std::string(k))!=0;}
};
inline void utf8(std::string& s,unsigned c){if(c<=0x7f)s+=char(c);else if(c<=0x7ff){s+=char(0xc0|(c>>6));s+=char(0x80|(c&63));}else if(c<=0xffff){s+=char(0xe0|(c>>12));s+=char(0x80|((c>>6)&63));s+=char(0x80|(c&63));}else{s+=char(0xf0|(c>>18));s+=char(0x80|((c>>12)&63));s+=char(0x80|((c>>6)&63));s+=char(0x80|(c&63));}}
class Parser {
 std::string_view s;size_t p=0;int nodes=0;
 [[noreturn]] void bad()const{throw std::runtime_error("invalid JSON");}
 void ws(){while(p<s.size()&&(s[p]==' '||s[p]=='\r'||s[p]=='\n'||s[p]=='\t'))++p;}
 bool take(char c){ws();if(p<s.size()&&s[p]==c){++p;return true;}return false;}
 unsigned hex(){unsigned n=0;for(int i=0;i<4;i++){if(p==s.size())bad();char c=s[p++];int v=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;if(v<0)bad();n=n*16+v;}return n;}
 std::string string(){if(!take('"'))bad();std::string out;while(p<s.size()){unsigned char c=s[p++];if(c=='"')return out;if(c<32)bad();if(c!='\\'){out+=char(c);continue;}if(p==s.size())bad();switch(s[p++]){case '"':out+='"';break;case '\\':out+='\\';break;case '/':out+='/';break;case 'n':out+='\n';break;case 'r':out+='\r';break;case 't':out+='\t';break;case 'b':out+='\b';break;case 'f':out+='\f';break;case 'u':{unsigned u=hex();if(u>=0xd800&&u<=0xdbff){if(p+2>s.size()||s.substr(p,2)!="\\u")bad();p+=2;unsigned l=hex();if(l<0xdc00||l>0xdfff)bad();u=0x10000+((u-0xd800)<<10)+(l-0xdc00);}else if(u>=0xdc00&&u<=0xdfff)bad();utf8(out,u);break;}default:bad();} }bad();}
 Json value(int depth){ws();if(depth>24||++nodes>300000||p==s.size())bad();char c=s[p];if(c=='"')return string();if(c=='{'){++p;Json::Object a;if(take('}'))return a;do{auto k=string();if(!take(':')||a.count(k))bad();a.emplace(k,value(depth+1));}while(take(','));if(!take('}'))bad();return a;}if(c=='['){++p;Json::Array a;if(take(']'))return a;do{a.push_back(value(depth+1));}while(take(','));if(!take(']'))bad();return a;}
 for(auto k:{std::string_view("true"),std::string_view("false"),std::string_view("null")})if(s.substr(p,k.size())==k){p+=k.size();return k=="null"?Json():Json(k=="true");}
 size_t start=p;if(c=='-')++p;if(p==s.size())bad();if(s[p]=='0')++p;else{if(s[p]<'1'||s[p]>'9')bad();while(p<s.size()&&s[p]>='0'&&s[p]<='9')++p;}if(p<s.size()&&s[p]=='.'){++p;size_t q=p;while(p<s.size()&&s[p]>='0'&&s[p]<='9')++p;if(p==q)bad();}if(p<s.size()&&(s[p]=='e'||s[p]=='E')){++p;if(p<s.size()&&(s[p]=='+'||s[p]=='-'))++p;size_t q=p;while(p<s.size()&&s[p]>='0'&&s[p]<='9')++p;if(p==q)bad();}double x;auto r=std::from_chars(s.data()+start,s.data()+p,x);if(r.ec!=std::errc()||r.ptr!=s.data()+p||!std::isfinite(x))bad();return x;}
public:explicit Parser(std::string_view in):s(in){if(s.size()>20*1024*1024)bad();}Json parse(){auto out=value(0);ws();if(p!=s.size())bad();return out;}
};
inline std::string quote(std::string_view s){std::string out="\"";const char* hex="0123456789abcdef";for(unsigned char c:s){if(c=='"'||c=='\\'){out+='\\';out+=char(c);}else if(c<32){out+="\\u00";out+=hex[c>>4];out+=hex[c&15];}else out+=char(c);}return out+'"';}
inline std::string dump(const Json& j){if(std::holds_alternative<std::nullptr_t>(j.v))return "null";if(auto p=std::get_if<bool>(&j.v))return *p?"true":"false";if(auto p=std::get_if<double>(&j.v)){if(!std::isfinite(*p))throw std::runtime_error("nonfinite");std::ostringstream o;o.imbue(std::locale::classic());o<<std::setprecision(15)<<*p;return o.str();}if(auto p=std::get_if<std::string>(&j.v))return quote(*p);if(auto a=std::get_if<Json::Array>(&j.v)){std::string s="[";for(auto&v:*a){if(s.size()>1)s+=",";s+=dump(v);}return s+"]";}std::string s="{";for(auto&[k,v]:j.obj()){if(s.size()>1)s+=",";s+=quote(k)+":"+dump(v);}return s+"}";}
}
