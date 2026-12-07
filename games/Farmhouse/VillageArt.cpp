#include "ArtModel.hpp"
#include "mesh/ChunkMesher.hpp"
namespace farmhouse {
using namespace starta;
namespace {
constexpr Vec3 tile{.69, .26, .135}, cream{.93, .76, .49}, teal{.12, .42, .39}, wood{.33, .18, .12};
} // namespace
// Use a separate random stream for the scenery so it cannot affect roads, houses or patrols.
static void forest(Model& m, const Town& t, unsigned seed) {
    std::mt19937 trees(seed ^ 0x5fe312bf);
    auto roll = [&] { return std::generate_canonical<double,32>(trees); };
    for (int z=-16; z<t.height+16; ++z) for (int x=-16; x<t.width+16; ++x) {
        Tile cell{x,z};
        if (t.at(cell)!=Ground::Water) continue;
        auto p=position(cell);
        if (starta::length(p-position(t.home)) < 8.) continue;
        bool edge=false;
        for (int j=-1;j<=1;++j) for (int i=-1;i<=1;++i)
            edge |= t.at({x+i,z+j})!=Ground::Water;
        double radius=(edge?.94:1.62)*(.88+.22*roll());
        double height=(edge?1.8:3.65)*(.8+.36*roll());
        p.x+=(roll()-.5)*(edge?.35:1.);
        p.z+=(roll()-.5)*(edge?.35:1.);
        double shade=.75+roll()*.38, angle=roll()*pi;
        Vec3 color=Vec3{.16+.10*roll(),.43+.13*roll(),.17}*shade;
        m.frustum(p+Vec3{0,-.42,0},.19,.12,height*.55,5,wood,angle);
        m.frustum(p+Vec3{0,height*.18,0},radius,radius*.74,height*.46,6,color,angle);
        m.frustum(p+Vec3{0,height*.54,0},radius*.84,radius*.21,height*.46,6,color*1.13,angle+.22);
    }
}
MeshAsset villageMesh(const Town &t, unsigned seed) {
    Model m;
    std::mt19937 rng(seed);
    auto center = position({t.width / 2, t.height / 2});
    m.box(center + Vec3{0, -.58, 0}, {t.width * 2. + 60, .15, t.height * 2. + 60}, {.23, .33, .16});
    forest(m,t,seed);
    for (int z = 0; z < t.height; ++z)
        for (int x = 0; x < t.width; ++x) {
            Tile cell{x, z};
            auto p = position(cell);
            auto g = t.at(cell);
            if (g == Ground::Water) {
                rng(); // Preserve the existing village palette sequence.
                continue;
            }
            if(g==Ground::Basin){
                m.box(p+Vec3{0,-.18,0},{1.4,.08,1.4},{.12,.54,.62});
                m.box(p+Vec3{.38,-.09,.34},{.46,.01,.035},{.50,.79,.79});
                continue;
            }
            bool street = t.street(cell);
            bool shore = std::any_of(steps.begin(), steps.end(),
                                     [&](Tile d) { return t.at(cell + d) == Ground::Water; });
            Vec3 grass = shore ? Vec3{.79, .69, .43} : Vec3{.51, .64, .32};
            m.box(p + Vec3{0, -.21, 0}, {1.4, .21, 1.4}, street ? Vec3{.43, .42, .36} : grass);
            if (street && !t.safe(cell) && (t.street(cell+steps[0])==t.street(cell+steps[2])) && (t.street(cell+steps[1])==t.street(cell+steps[3])) && (t.street(cell+steps[0])!=t.street(cell+steps[1]))) {
                m.box(p + Vec3{0, .009, 0}, t.street(cell+steps[0]) ? Vec3{.48, .008, .045} : Vec3{.045, .008, .48},
                      {.91, .79, .49});
            }
            if (g == Ground::House || g == Ground::TreeHouse) {
                auto c = p + Vec3{-.24, 0, 0};
                double h = 1.15 + .12 * (rng() % 4);
                Vec3 wall = (rng() % 3) ? cream : Vec3{.83, .56, .36};
                m.box(c + Vec3{.10, .012, .11}, {.94, .012, 1.0}, {.35, .44, .23});
                m.box(c + Vec3{0, h / 2, 0}, {.80, h / 2, .84}, wall);
                m.frustum(c + Vec3{0, h, 0}, 1.48, .70, .54, 4, tile, pi / 4);
                m.box(c + Vec3{0, .44, .85}, {.22, .44, .03}, teal);
                for (double k : {-.54, .54})
                    m.box(c + Vec3{k, .7, .86}, {.13, .17, .035}, wood);
                // A street-facing awning gives the bazaar a continuous line of shopfronts.
                for(auto side:steps)if(t.street(cell+side)){
                    Vec3 facing{double(side.x),0,-double(side.z)},along{-facing.z,0,facing.x};
                    auto awning=c+facing*.90+Vec3{0,.99,0};
                    m.box(awning,{side.x?.24:.63,.06,side.x?.63:.24},rng()%2?teal:tile);
                    for(double stripe:{-.43,-.12,.22,.48}){
                        m.box(awning+along*stripe+Vec3{0,.068,0},
                              {side.x?.24:.045,.012,side.x?.045:.24},cream);
                    }
                    break;
                }
                if (g == Ground::TreeHouse) {
                    auto q = p + Vec3{.96, 0, -.62};
                    m.box(q + Vec3{0, .57, 0}, {.09, .57, .09}, wood);
                    m.frustum(q + Vec3{0, .85, 0}, .47, .26, .78, 7, {.22, .48, .25});
                }
            }
        }
    for(const auto& breaker:t.breakers) {
        auto center=breaker.center();
        auto half=breaker.halfSize();
        m.box(center+Vec3{0,half.y,0},half,{.12,.11,.10});
        Vec3 across=breaker.direction.x ? Vec3{0,0,1} : Vec3{1,0,0};
        for(int i=-2;i<=2;++i) {
            Vec3 stripe=half;stripe.y=.012;
            if(breaker.direction.x) stripe.z=.14; else stripe.x=.14;
            m.box(center+across*(i*.55)+Vec3{0,breaker.height,0},stripe,{1.,.76,.13});
        }
    }
    for(int n=0;n<3;++n)buildLandmark(m,t.guests[n],t.attractions[n]);
    auto p = position(t.home);
    // Build the homestead beyond the coastal entrance, keeping every playable tile clear.
    for (auto d : steps) {
        if (t.at(t.home + d) != Ground::Water)
            continue;
        Vec3 out{double(d.x), 0, -double(d.z)}, side{-out.z, 0, out.x};
        auto offset = [&](double across, double y, double back) {
            return p + side * across + out * back + Vec3{0, y, 0};
        };
        auto extent = [&](double across, double y, double back) {
            return Vec3{std::abs(side.x) * across + std::abs(out.x) * back, y,
                        std::abs(side.z) * across + std::abs(out.z) * back};
        };
        m.box(offset(0, -.18, 3.25), extent(2.1, .26, 2.25), {.62, .53, .35});
        m.box(offset(0, .97, 3.95), extent(1.7, .91, 1.12), cream);
        m.box(offset(0, 1.95, 3.65), extent(1.94, .12, 1.57), tile);
        m.box(offset(0, 2.12, 3.85), extent(1.65, .08, 1.17), {.79, .36, .21});
        m.box(offset(0, .73, 2.80), extent(.33, .67, .035), teal);
        for (double x : {-1.35, 1.35}) {
            m.box(offset(x, 1.05, 2.22), extent(.085, .90, .085), cream);
            m.box(offset(x * .78, 1.14, 2.81), extent(.26, .28, .04), teal);
        }
        break;
    }
    // Open courtyard beneath a terracotta gateway. The flag marks the return tile.
    m.box(p + Vec3{0, .05, 0}, {1.35, .05, 1.32}, {.80, .57, .32});
    for (double k : {-1.07, 1.07})
        m.box(p + Vec3{k, 1.00, -.54}, {.20, 1, .24}, cream);
    m.box(p + Vec3{0, 2.06, -.54}, {1.35, .15, .39}, tile);
    m.box(p + Vec3{-1.08, 2.8, -.54}, {.04, .7, .04}, wood);
    m.box(p + Vec3{-.73, 3.20, -.54}, {.34, .18, .035}, {1, .57, .13});
    return m.finish();
}
} // namespace farmhouse
