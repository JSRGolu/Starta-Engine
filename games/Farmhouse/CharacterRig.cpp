#include "CharacterRig.hpp"
#include "ArtModel.hpp"
namespace farmhouse {
using namespace starta;
FigureParts makeFigure(Figure kind, int outfit) {
    Model body, head, arm, leg;
    Vec3 skin{.79,.54,.34}, hair{.15,.105,.09};
    bool guest = kind == Figure::Guest;
    Vec3 cloth = guest ? std::array<Vec3,3>{{{.91,.22,.46},{.54,.29,.81},{.06,.68,.67}}}.at(outfit)
        : kind == Figure::Bhai ? Vec3{.17,.20,.23} : kind == Figure::Bishnoi ? Vec3{.76,.20,.16} : Vec3{.86,.74,.53};
    body.box({0,.98,0},{.29,.38,.20},cloth);
    if (guest) {
        body.frustum({0,.26,0},.42,.24,.64,8,cloth);
        body.box({.12,1.02,-.21},{.06,.34,.025},{.93,.76,.49});
    }
    head.box({0,.17,0},{.22,.23,.20},skin);
    head.box({0,.40,.015},{.235,.085,.22},hair);
    if (guest) head.box({0,.13,.20},{.22,.24,.09},hair);
    if (kind == Figure::Bhai) {
        head.box({0,.22,-.206},{.22,.052,.035},{.065,.09,.10});
        arm.box({0,-.42,-.01},{.105,.055,.15},{.18,.83,.80});
    }
    arm.box({0,-.20,0},{.10,.22,.12},cloth);
    arm.box({0,-.46,0},{.085,.115,.10},skin);
    leg.box({0,-.28,0},{.125,.29,.15},kind==Figure::Bhai ? Vec3{.2,.36,.6} : Vec3{.33,.18,.12});
    leg.box({0,-.51,-.06},{.14,.09,.19},hair);
    return {body.finish(),head.finish(),arm.finish(),leg.finish()};
}
CharacterRig::CharacterRig(Scene& scene,const FigureParts& parts,Figure type,Vec3 pos,double offset)
    : previous(pos),kind(type),yaw(type==Figure::Guest?pi:0),phase(offset),idleTime(offset) {
    auto create=[&](const char* name,MeshAsset mesh) {
        auto& e=scene.spawn(name,pos);
        e.mesh=MeshComponent{mesh};
        return &e;
    };
    torso=create("Torso",parts.torso);
    head=create("Head",parts.head);
    for (int i=0;i<2;++i) {
        arms[i]=create("Arm",parts.arm);
        legs[i]=create("Leg",parts.leg);
    }
    pose(pos,0);
}
void CharacterRig::show(bool visible) {
    for(auto* e:{torso,head,arms[0],arms[1],legs[0],legs[1]}) e->mesh->visible=visible;
}
bool CharacterRig::pose(Vec3 pos,double dt,bool teleport) {
    Vec3 delta=pos-previous;
    previous=pos;
    delta.y=0;
    double distance=teleport?0:length(delta);
    double speed=dt>0?distance/dt:0;
    if(teleport) blend=0;
    idleTime+=dt;
    if(distance>1e-6) {
        double target=std::atan2(delta.x,-delta.z);
        yaw+=std::remainder(target-yaw,2*pi)*(-std::expm1(-18*dt));
    }
    blend+=(std::clamp(speed/7.,0.,1.)-blend)*(-std::expm1(-14*dt));
    double old=phase;
    // Scale stride length with speed so sprinting takes longer steps as well as quicker ones.
    phase+=distance*pi/(1.0+.13*std::min(12.,speed));
    bool contact=int(old/pi)!=int(phase/pi);
    phase=std::fmod(phase,2*pi);
    double stride=std::sin(phase)*blend, breath=std::sin(idleTime*2.3);
    Vec3 upper=pos+Vec3{0,.025*(1+breath)*(1-blend)+.065*std::abs(stride),0};
    Vec3 right{std::cos(yaw),0,std::sin(yaw)};
    torso->transform.position=upper;
    torso->transform.rotation={0,yaw+.07*stride,.028*breath*(1-blend)};
    head->transform.position=upper+Vec3{0,1.36,0};
    head->transform.rotation={.035*breath,yaw+.14*std::sin(idleTime*.9)*(1-blend),0};
    double tuck=kind==Figure::Bhai ? std::clamp(pos.y/.95,0.,1.) : 0.;
    for(int i=0;i<2;++i) {
        double side=i?1.:-1.;
        auto& arm=arms[i]->transform;
        arm.position=upper+right*(side*.35)+Vec3{0,1.26,0};
        double wave=kind==Figure::Guest && i==1 ? std::pow(.5+.5*std::sin(idleTime*.85),4) : 0;
        arm.rotation={side*.8*stride-.06*breath+.4*tuck,yaw,side*(.10+wave*(1.9+.15*std::sin(idleTime*7)))};
        auto& leg=legs[i]->transform;
        leg.position=pos+right*(side*.17)+Vec3{0,.60+.05*std::max(0.,side*stride)+.09*tuck,0};
        leg.rotation={-side*.86*stride-.40*tuck,yaw,0};
    }
    return contact && distance>0;
}
}
