"""Exercise the map mark publisher against synthetic snapshots, without game data."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

class PlayerMapMarks(unittest.TestCase):
    def test_layers_types_colours_and_minimap(self):
        compiler = shutil.which('g++') or shutil.which('clang++')
        if not compiler:
            self.skipTest('no C++ compiler')
        with tempfile.TemporaryDirectory() as temp:
            work = Path(temp)
            src=(ROOT / 'games/totk/duo/vendor/companions/native/modules/0100F2C0115B6000.cpp').read_text()
            method=src[src.index('void Module::PublishPlacedMarks('):src.index('void Module::PublishInventory() {')]
            head=r'''
            #include <algorithm>
            #include <array>
            #include <cassert>
            #include <cmath>
            #include <cstdint>
            #include <map>
            #include <mutex>
            #include <optional>
            #include <string>
            #include <vector>
            #include <nlohmann/json.hpp>
            using s64=int64_t;using json=nlohmann::json;
            const std::string Prefix="module:totk:";
            namespace TotkLayer {enum Layer {Ground=0,Sky=1,Underground=2};struct Params{}; Layer Calc(const Params&,float,float y,float){return y< -65?Underground:y>750?Sky:Ground;}}
            double Num(const json&o,const char*k,double fallback=NAN){auto i=o.find(k);return i!=o.end()&&i->is_number()?i->get<double>():fallback;}
            std::string Str(const json&o,const char*k){auto i=o.find(k);return i!=o.end()&&i->is_string()?i->get<std::string>():std::string{};}
            struct Module {
             struct {json map_marks=json::object();} model;
             struct {void* userdata=nullptr; const char*(*get_text)(void*,const char*)=nullptr;} host;
             std::mutex text_mutex; std::optional<TotkLayer::Params> layer_romfs=TotkLayer::Params{};bool layer_field=true;
             std::map<std::string,s64> ints;std::map<std::string,double> floats;std::map<std::string,std::string> texts;
             void I64(std::string k,s64 v){ints[k]=v;} void F64(std::string k,double v){floats[k]=v;} void Text(std::string k,std::string v){texts[k]=v;}
             void PublishPlacedMarks(int,int,bool,double,double);
            };
            '''
            tail=r'''
            static const char* getpage(void* p,const char*){return static_cast<const char*>(p);}
            int main(){
             Module m; m.host.get_text=getpage; m.host.userdata=(void*)"map";
             m.model.map_marks=json::parse(R"({"pins":[{"type":"Red","x":1,"y":80,"z":2},{"type":"Blue","x":3,"y":900,"z":4},{"type":"Invalid","x":5,"y":80,"z":5}],"stamps":[{"type":"Sword","x":7,"z":8,"layer":"Ground"},{"type":"Star","x":9,"z":10,"layer":"UnderGround"},{"type":"Sword","x":11,"z":12}]})");
             m.PublishPlacedMarks(0,0,true,0,0);
             assert(m.ints.at("totk.map.marks.valid")==1);
             assert(m.floats.at("totk.map.marks.0.x")==1 && m.floats.at("totk.map.marks.0.y")==-2);
             assert(m.texts.at("totk.map.marks.1.icon").find("MapIconWeapon")!=std::string::npos);
             assert(!m.ints.count("totk.map.marks.2.kind"));
             m.ints.clear();m.floats.clear();m.texts.clear();m.PublishPlacedMarks(0,2,true,0,0);
             assert(m.texts.at("totk.map.marks.0.icon").find("MapIconStar")!=std::string::npos);
             m.ints.clear();m.floats.clear();m.texts.clear();m.PublishPlacedMarks(0,1,true,0,0);
             assert(m.ints.at("totk.map.marks.0.tint")==0xFF51AFFF);
             m.host.userdata=(void*)"ready";m.ints.clear();m.floats.clear();m.texts.clear();m.PublishPlacedMarks(0,0,true,0,0);
             assert(m.floats.at("totk.map.ready.marks.0.x")==1 && m.floats.at("totk.map.ready.marks.1.x")==7);
             assert(m.ints.at("totk.map.ready.marks.2.kind")==-1);
             m.layer_field=false;m.ints.clear();m.PublishPlacedMarks(0,0,true,0,0);assert(m.ints.at("totk.map.ready.marks.0.kind")==-1);
             return 0;
            }
            '''
            p=work / 'player_marks_test.cpp';p.write_text(head+method+tail)
            inc=ROOT / 'games/totk/duo/vendor/third_party'
            subprocess.run([compiler,'-std=c++20','-O1','-Wall','-Wextra','-Werror','-I',str(inc),str(p),'-o',str(work / 'player_marks_test')],check=True)
            subprocess.run([str(work / 'player_marks_test')],check=True)
