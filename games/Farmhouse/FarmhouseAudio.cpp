#include "FarmhouseAudio.hpp"
#ifdef __APPLE__
#define OPENAL_DEPRECATED
#include <OpenAL/al.h>
#include <OpenAL/alc.h>
#else
#include <AL/al.h>
#include <AL/alc.h>
#endif
#include <array>
#include <fstream>
#include <iostream>
#include <vector>
namespace farmhouse {
namespace {
constexpr std::array files{"Bgm_looped.wav","guest_laugh.wav","beggar_kill.wav","bishoni_kill.wav",
                           "Game_Finished.wav","Game_Over.wav","footstep.wav"};
static_assert(files.size()==static_cast<size_t>(Cue::Count));
// Packaged assets use little-endian 16-bit PCM. Skip optional RIFF metadata chunks.
bool load(ALuint buffer,const std::filesystem::path& path) {
    std::ifstream in(path,std::ios::binary);
    auto word=[&](int n) {
        unsigned result=0;
        for(int i=0;i<n;++i) result|=unsigned(static_cast<unsigned char>(in.get()))<<(8*i);
        return result;
    };
    auto tag=[&](){ std::array<char,4> id{}; in.read(id.data(),4); return std::string(id.data(),4); };
    if(tag()!="RIFF") return false;
    word(4);
    if(tag()!="WAVE") return false;
    unsigned channels=0,rate=0;
    while(in) {
        auto id=tag(); auto size=word(4);
        if(!in || size>64*1024*1024) return false;
        auto next=in.tellg()+std::streamoff(size+(size%2));
        if(id=="fmt ") {
            if(size<16 || word(2)!=1) return false;
            channels=word(2); rate=word(4); word(4); word(2);
            if(word(2)!=16 || (channels!=1 && channels!=2) || !rate || rate>192000) return false;
        } else if(id=="data" && channels) {
            std::vector<char> bytes(size);
            if(!size || size%(channels*2) || !in.read(bytes.data(),size)) return false;
            alBufferData(buffer,channels==1?AL_FORMAT_MONO16:AL_FORMAT_STEREO16,bytes.data(),size,rate);
            return alGetError()==AL_NO_ERROR;
        }
        in.seekg(next);
    }
    return false;
}
}
struct FarmhouseAudio::Mixer {
    ALCdevice* device=nullptr;
    ALCcontext* context=nullptr;
    std::array<ALuint,files.size()> buffers{},voices{};
    std::array<bool,files.size()> ready{};
    bool alternate=false;
    ~Mixer() {
        if(context) {
            auto previous=alcGetCurrentContext();
            if(alcMakeContextCurrent(context)) {
                for(auto v:voices) if(v) alDeleteSources(1,&v);
                for(auto b:buffers) if(b) alDeleteBuffers(1,&b);
                alcMakeContextCurrent(previous==context?nullptr:previous);
            }
            alcDestroyContext(context);
        }
        if(device) alcCloseDevice(device);
    }
};
FarmhouseAudio::FarmhouseAudio(const std::filesystem::path& dir):mixer(std::make_unique<Mixer>()) {
    auto& m=*mixer;
    m.device=alcOpenDevice(nullptr);
    if(!m.device || !(m.context=alcCreateContext(m.device,nullptr)) || !alcMakeContextCurrent(m.context)) {
        std::cerr<<"Farmhouse audio output unavailable\n";return;
    }
    for(size_t i=0;i<files.size();++i) {
        alGenBuffers(1,&m.buffers[i]); alGenSources(1,&m.voices[i]);
        if(!m.voices[i] || !load(m.buffers[i],dir/files[i])) {
            std::cerr<<"Could not load Farmhouse audio: "<<dir/files[i]<<'\n';continue;
        }
        auto v=m.voices[i]; alSourcei(v,AL_BUFFER,m.buffers[i]);
        alSourcei(v,AL_LOOPING,i==0); alSourcei(v,AL_SOURCE_RELATIVE,AL_TRUE);
        alSourcef(v,AL_GAIN,i==0?.20f:i==size_t(Cue::Step)?.24f:.75f);
        m.ready[i]=alGetError()==AL_NO_ERROR;
    }
}
FarmhouseAudio::~FarmhouseAudio()=default;
bool FarmhouseAudio::play(Cue cue) {
    auto i=static_cast<size_t>(cue);
    if(i>=mixer->ready.size() || !mixer->ready[i]) return false;
    auto v=mixer->voices[i];
    if(cue==Cue::Music) {
        ALint status=0; alGetSourcei(v,AL_SOURCE_STATE,&status); if(status==AL_PLAYING)return true;
    }
    if(cue==Cue::Step) {
        mixer->alternate=!mixer->alternate; alSourcef(v,AL_PITCH,mixer->alternate?.94f:1.06f);
    }
    alSourcePlay(v);
    ALint status=0;
    alGetSourcei(v,AL_SOURCE_STATE,&status);
    return status==AL_PLAYING;
}
void FarmhouseAudio::stopMusic() {
    if(mixer->ready[0]) alSourceStop(mixer->voices[0]);
}
}
