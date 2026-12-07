#include "Attractions.hpp"
#include "core/SeedRouter.hpp"
#include <algorithm>
#include <numeric>
#include <random>
namespace farmhouse {
const std::array<Attraction,24> catalogue{{
{"FLOATING MARKET","SRINAGAR",Venue::Dock},{"POLO GROUND","LADAKH",Venue::Field},
{"PHULKARI COURT","PUNJAB",Venue::Textile},{"OPEN HAND PLAZA","CHANDIGARH",Venue::Plaza},
{"HILL STATION","SHIMLA",Venue::Station},{"KITE CHOWK","JAIPUR",Venue::Fair},
{"RIVER GHAT","VARANASI",Venue::Steps},{"STEPWELL","BHUJ",Venue::Well},
{"BLOCK PRINT YARD","KUTCH",Venue::Textile},{"FESTIVAL WORKSHOP","PUNE",Venue::Workshop},
{"BANDSTAND","GOA",Venue::Stage},{"HANDLOOM QUARTER","CHANDERI",Venue::Textile},
{"WEEKLY HAAT","BASTAR",Venue::Market},{"PAINTERS COURT","MITHILA",Venue::Gallery},
{"SCULPTORS LANE","KOLKATA",Venue::Workshop},{"ARTISTS STREET","RAGHURAJPUR",Venue::Gallery},
{"MASK WORKSHOP","MAJULI",Venue::Workshop},{"WOMENS MARKET","IMPHAL",Venue::Market},
{"FOOTBALL GROUND","SHILLONG",Venue::Field},{"STONE BAZAAR","HAMPI",Venue::Market},
{"BANGLE BAZAAR","HYDERABAD",Venue::Market},{"KALAMKARI YARD","SRIKALAHASTI",Venue::Textile},
{"FLOWER MARKET","MADURAI",Venue::Fair},{"BOAT LANDING","KERALA",Venue::Dock}
}};
unsigned layoutSeed(unsigned seed,std::uint64_t level,unsigned attempt){
    return unsigned(starta::mix(seed ^ starta::mix(level) ^ starta::mix(attempt+0x641ULL)));
}
Trio drawAttractions(unsigned seed,std::uint64_t level){
    if(level<=1)return showcase;
    // Shuffle bags give each of the 24 places a turn every eight levels.
    // Rotate boundary trios if two bags would repeat the same combination.
    auto bag=[&](std::uint64_t cycle){
        std::array<unsigned,24> ids;std::iota(ids.begin(),ids.end(),0);
        std::mt19937 rng(layoutSeed(seed,cycle,873));std::shuffle(ids.begin(),ids.end(),rng);return ids;
    };
    auto cycle=(level-2)/8;auto ids=bag(cycle);
    Trio previous=showcase;
    if(cycle){auto last=bag(cycle-1);std::copy_n(last.begin()+21,3,previous.begin());}
    std::sort(previous.begin(),previous.end());Trio first{ids[0],ids[1],ids[2]};
    std::sort(first.begin(),first.end());if(first==previous)std::swap(ids[0],ids[3]);
    size_t n=((level-2)%8)*3;return {ids[n],ids[n+1],ids[n+2]};
}
}
