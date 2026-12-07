#include "ArtModel.hpp"
namespace farmhouse {
namespace {
constexpr Vec3 stone{.84,.64,.42},red{.71,.24,.15},cream{.95,.84,.60},
             timber{.35,.20,.11},water{.09,.53,.63},green{.28,.53,.29};
}
// All solid props occupy the reserved 5 x 2 footprint immediately behind a meeting point.
void buildLandmark(Model& m,Tile site,unsigned id){
    auto base=position(site)+Vec3{0,0,-4.2};
    Vec3 dye{.28+.14*(id%5),.28+.12*((id+2)%5),.32+.13*((id+1)%4)};
    auto box=[&](double x,double y,double z,double w,double h,double d,Vec3 c){
        m.box(base+Vec3{x,y,z},{w,h,d},c);
    };
    auto canopy=[&](double x,double z,double w,Vec3 color){
        for(double dx:{-w+.12,w-.12})for(double dz:{-.73,.73})
            box(x+dx,1.04,z+dz,.075,1.04,.075,timber);
        box(x,2.18,z,w,.14,.91,color);
        for(int k=-2;k<=2;++k)box(x+k*w*.36,2.34,z,w*.085,.025,.9,cream);
    };
    auto goods=[&](double x,double z,Vec3 c){box(x,.48,z,.95,.47,.44,timber);
        for(int n=-1;n<=1;++n)m.frustum(base+Vec3{x+n*.54,.95,z},.22,.16,.21,6,c);};
    switch(catalogue[id].venue){
    case Venue::Well:{
        // Four inset flights descend between the rim and a turquoise pool.
        box(0,.07,0,6.7,.07,2.52,water);
        for(int j=0;j<5;++j){
            double x=6.55-.43*j,z=2.56-.32*j,y=.96-.16*j;
            for(double side:{-1.,1.}){
                box(0,y*.5,side*z,x,y*.5,.17,stone);
                box(side*x,y*.5,0,.23,y*.5,z,stone);
            }
        }
        for(double x:{-5.,0.,5.}){box(x,1.4,-2.1,.19,1.35,.19,red);box(x,2.85,-2.1,.65,.16,.65,cream);}
        break;}
    case Venue::Dock:{
        box(0,.02,2.03,6.72,.16,.63,timber);
        for(int k=-8;k<=8;++k)box(k*.78,.19,2.03,.36,.025,.62,stone);
        auto boat=[&](double x,double z,double len,Vec3 color){
            box(x,.15,z,len,.18,.36,color);
            for(double end:{-1.,1.}){
                auto a=base+Vec3{x+end*len,.27,z-.36},b=a+Vec3{0,0,.72};
                auto tip=base+Vec3{x+end*(len+.83),.72,z};
                triangle(m.mesh,a,b,tip,color,{0,1,0});
            }
            for(double k=-len+.3;k<len;k+=.65)box(x+k,.38,z,.08,.04,.36,cream);
        };
        if(id==23){boat(0,-.25,5.25,timber);for(int i=-5;i<=5;++i)box(i*.75,.36,.35,.044,.045,.52,red);}
        else {boat(-3,-.4,1.7,timber);boat(2.4,-1.1,2.,dye);goods(-3,-.4,green);}
        break;}
    case Venue::Steps:
        for(int k=0;k<6;++k)box(0,.12*k+.06,2.25-k*.57,6.5,.12*k+.06,.29,stone);
        canopy(-4,-1.5,1.15,red);break;
    case Venue::Market:
        if(id==17){
            // Parallel market halls frame the large public forecourt.
            for(double x:{-3.25,3.25}){canopy(x,-.6,2.85,{.56,.17,.18});goods(x,.55,green);}
            for(double x:{-5.,-2.,2.,5.})box(x,.66,1.64,.82,.64,.38,stone);
        }else if(id==19){
            for(int k=-4;k<=4;++k)for(double z:{-1.8,1.75})box(k*1.34,.94,z,.19,.94,.26,stone);
            for(double z:{-1.8,1.75})box(0,1.96,z,6.15,.19,.52,stone);
        }else{for(int i=-2;i<=2;++i){double z=i%2?.7:-.82;canopy(i*2.55,z,1.12,i%2?dye:red);goods(i*2.55,z,id==20?Vec3{.9,.58,.17}:green);}}
        break;
    case Venue::Field:
        box(0,.05,0,6.6,.05,2.52,green);
        for(double z:{-2.22,2.22})box(0,.12,z,6.2,.016,.04,cream);
        for(double x:{-6.,0.,6.})box(x,.12,0,.04,.016,2.22,cream);
        for(double x:{-6.,6.}){for(double z:{-.85,.85})box(x,.7,z,.06,.7,.06,cream);
            if(id==18)box(x,1.42,0,.06,.06,.91,cream);}
        break;
    case Venue::Station:
        box(0,.32,1.38,6.7,.32,.85,stone);
        for(double z:{-1.58,-.87})box(0,.08,z,6.85,.08,.05,timber);
        box(-1,.82,-1.23,2.2,.61,.58,{.13,.29,.36});box(-2.35,1.64,-1.23,.57,.44,.60,dye);
        m.frustum(base+Vec3{.44,1.3,-1.23},.18,.24,.68,8,timber);canopy(2.8,1.3,2.5,red);break;
    case Venue::Textile:
    case Venue::Gallery:
    case Venue::Workshop:
        canopy(-4,-.62,2.,red);
        for(int k=0;k<4;++k){
            double x=-1.4+k*2.0;
            if(catalogue[id].venue==Venue::Workshop){
                m.frustum(base+Vec3{x,0,.2},.52,.34,.9,7,timber);
                m.frustum(base+Vec3{x,.9,.2},.62,.35,1.03,7,id==16?dye:stone);
                box(x,1.64,.73,.23,.05,.04,timber);
            }else{
                box(x,1.,0,.065,1.,.065,timber);box(x+.85,1.,0,.065,1.,.065,timber);
                box(x+.43,1.27,0,.50,.56,.045,k%2?dye:red);
                for(int j=-1;j<=1;++j)box(x+.43+j*.21,1.27,.051,.037,.4,.016,cream);
            }
        } break;
    case Venue::Stage:case Venue::Plaza:case Venue::Fair:
        m.frustum(base,2.,2.,.55,8,stone);
        if(id==10){for(int i=0;i<6;++i){double a=i*pi/3;box(1.6*std::cos(a),1.52,1.6*std::sin(a),.09,1.,.09,cream);}
            m.frustum(base+Vec3{0,2.53,0},2.15,.1,.8,8,red);}
        else if(id==3){box(0,1.7,0,.17,1.2,.16,timber);box(0,2.97,0,.55,.42,.13,dye);
            for(int i=0;i<5;++i)box(-.49+i*.23,3.46,0,.09,.35-.05*std::abs(2-i),.11,dye);}
        else if(id==5){for(int i=-2;i<=2;++i){double x=i*2.;box(x,1.6,0,.035,1.6,.035,timber);
            auto p=base+Vec3{x,3.28,0};triangle(m.mesh,p+Vec3{- .6,0,0},p+Vec3{0,.78,0},p+Vec3{.6,0,0},dye,{0,0,1});
            triangle(m.mesh,p+Vec3{-.6,0,0},p+Vec3{0,-.72,0},p+Vec3{.6,0,0},red,{0,0,1});}}
        else for(double x:{-4.,0.,4.})goods(x,.8,x==0?dye:red);
        break;
    }
}
}
