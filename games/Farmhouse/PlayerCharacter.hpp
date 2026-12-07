#pragma once
#include "Town.hpp"
namespace farmhouse {
struct PlayerCharacter {
    Tile tile{};
    starta::Vec3 location{};
    void place(Tile p){tile=p;location=position(p);}
    void advance(const Town& t,starta::Vec3 delta,bool checkBreakers=false){
        auto canStand=[&](starta::Vec3 p){
            if(checkBreakers && t.supportAt(p)>location.y+1e-8) return false;
            for(double dx:{-.29,.29})for(double dz:{-.29,.29})
                if(!t.open({int(std::floor((p.x+dx)/2.8+.5)),int(std::floor((-p.z+dz)/2.8+.5))}))return false;
            return true;
        };
        int count=std::max(1,int(std::ceil(starta::length(delta)/.14)));
        delta=delta*(1./count);
        for(int i=0;i<count;++i){
            auto p=location;p.x+=delta.x;if(canStand(p))location.x=p.x;
            p=location;p.z+=delta.z;if(canStand(p))location.z=p.z;
        }
        tile={int(std::floor(location.x/2.8+.5)),int(std::floor(-location.z/2.8+.5))};
    }
};
struct Bhai:PlayerCharacter {};
struct Beggar:PlayerCharacter {
    Tile waypoint{};
    bool crossCountry=false;
    double delay=0,speed=3.;
    Beggar(Tile p,bool special,double pause):waypoint(p),crossCountry(special),delay(pause){place(p);}
};
}
