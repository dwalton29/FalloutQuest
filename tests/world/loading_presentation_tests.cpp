#include "../../app/src/main/cpp/ui/loading/fo3-loading-catalog.h"
#include "../../app/src/main/cpp/ui/loading/fo3-loading-menu.h"
#include "../../app/src/main/cpp/ui/loading/fo3-loading-state.h"
#include "../../app/src/main/cpp/player/fo3-arrival-facing.h"
#include <fstream>
#include <cassert>
#include <set>
#include <iostream>
using namespace fo3loadingpose;
static bool near(float a,float b){return std::fabs(a-b)<0.0001f;}
static std::vector<uint8_t> field(const char* type,const std::string& value) {
    std::vector<uint8_t> b(type,type+4);size_t n=value.size()+1;b.push_back(n&255);b.push_back(n>>8);
    b.insert(b.end(),value.begin(),value.end());b.push_back(0);return b;
}
int main(int argc,char**argv) {
    // A pending load/aim change has no published arrival. Only a completed
    // transaction applies once, including startup and script-driven XTEL.
    fo3arrival::Facing arrival;
    uint64_t consumed=0;float yaw=0.7f;
    assert(!arrival.Apply(consumed,0.4f,yaw) && near(yaw,0.7f));
    const float pi=std::acos(-1.0f);
    for(float gameYaw:{0.0f,pi/2,-pi/2,pi,-2.4f,7.0f}) {
        for(float physical:{0.0f,0.7f,-2.0f}) {
            arrival.Publish(0x1234,gameYaw);
            assert(arrival.Apply(consumed,physical,yaw));
            // XR view forward is (-sin(yaw),0,-cos(yaw)); convert the
            // original clockwise (+sin(rz),+cos(rz),0) game direction.
            const float heading=yaw+physical;
            assert(near(-std::sin(heading),std::sin(gameYaw)));
            assert(near(-std::cos(heading),-std::cos(gameYaw)));
            const float applied=yaw;
            assert(!arrival.Apply(consumed,physical+1,yaw) && yaw==applied);
        }
    }
    const auto serial=arrival.serial;
    arrival.Publish(0,std::nanf(""));assert(arrival.serial==serial);
    arrival.Publish(0x24720,pi);
    assert(!arrival.Apply(consumed,std::nanf(""),yaw));
    assert(arrival.Apply(consumed,0,yaw));
    assert(near(std::cos(yaw),-1)); // Original cave arrival faces game -Y.

    fo3loadingmenu::Definition menu;
    fo3loadingmenu::ReadIni("[Other]\niSystemColorMainMenuRed=12\n[Interface]\niSystemColorMainMenuRed=200 ; note\niSystemColorMainMenuGreen=999\niSystemColorMainMenuBlue=12junk\n",menu);
    assert(menu.red==200 && menu.green==255 && menu.blue==165);
    fo3loadingmenu::ReadXml("<menufade>0.9</menufade><nif name=\"loading_nif\"><filename>Interface\\Custom.NIF</filename></nif><nif name=\"loading_pinwheel\"><filename>Interface\\Wheel.NIF</filename><animation>AuthoredIdle</animation></nif>",menu);
    assert(menu.overlayPath=="Interface\\Custom.NIF" && menu.compassPath=="Interface\\Wheel.NIF" && menu.compassAnimation=="AuthoredIdle" && near(menu.fadeSeconds,0.9f));
    fo3loadingmenu::ReadXml("<menufade>nan</menufade><nif name=\"loading_nif\"><filename>bad</filename>",menu);
    assert(near(menu.fadeSeconds,0.9f) && menu.overlayPath=="Interface\\Custom.NIF");
    BeginFo3Loading(1,2);
    assert(!ShouldDelayFo3TransitionConsume());
    const auto firstLoad=GetFo3LoadingGeneration();
    assert(!IsFo3LoadingAudioCurrent(firstLoad));
    MarkFo3TransitionWorkStarted();
    for(unsigned i=0;i<100;++i)MarkFo3LoadingFramePresented(false);
    assert(IsFo3LoadingVisible() && !IsFo3LoadingAudioCurrent(firstLoad));
    constexpr uint64_t submitted=100;
    MarkFo3LoadingAudioFramePresented(firstLoad,submitted);
    assert(IsFo3LoadingAudioCurrent(firstLoad,submitted));
    assert(!IsFo3LoadingAudioCurrent(firstLoad,submitted+Fo3LoadingAudioFrameTimeoutUs+1));
    NotifyFo3TransitionComplete();assert(IsFo3LoadingVisible());
    assert(!IsFo3LoadingAudioCurrent(firstLoad));
    MarkFo3LoadingFramePresented(false);assert(!IsFo3LoadingVisible());
    BeginFo3Loading(3,4);
    const auto secondLoad=GetFo3LoadingGeneration();
    MarkFo3LoadingFramePresented();
    MarkFo3LoadingAudioFramePresented(secondLoad);
    assert(!IsFo3LoadingAudioCurrent(firstLoad) && IsFo3LoadingAudioCurrent(secondLoad));
    CancelFo3Loading();
    assert(!IsFo3LoadingAudioCurrent(secondLoad));
    {
        fo3loadingmenu::Definition title;
        fo3loadingmenu::ReadIni("[Display]\niMaxScreens_MainMenu=2\n[Loading]\nsMainMenuBackground=power\n"
            "iMaxScreens_MainMenu=12\nfMainMenuBkgdUpdateInterval=8.5\n",title);
        assert(title.titleLimit==12 && near(title.titleInterval,8.5f) && title.titleBackground=="power");
        fo3loadingmenu::ReadIni("[Loading]\nsMainMenuBackground=../bad\niMaxScreens_MainMenu=-1\n"
            "fMainMenuBkgdUpdateInterval=nan\n",title);
        assert(title.titleLimit==12 && near(title.titleInterval,8.5f) && title.titleBackground=="power");
    }
    if(argc==3) {
        auto read=[](const char* path){std::ifstream f(path);assert(f.good());return std::string(std::istreambuf_iterator<char>(f),{});};
        menu=fo3loadingmenu::Definition{};fo3loadingmenu::ReadXml(read(argv[1]),menu);fo3loadingmenu::ReadIni(read(argv[2]),menu);
        assert(menu.overlayPath=="Interface\\Loading\\LoadingAnim01.NIF" && menu.compassPath=="Interface\\Circular Loading\\loading01.nif");
        assert(menu.compassAnimation=="Idle" && menu.red==199 && menu.green==255 && menu.blue==165 && near(menu.fadeSeconds,0.75f));
        assert(menu.titleLimit==20 && near(menu.titleInterval,10) && menu.titleBackground=="main_background");
        std::cout<<"Original XML/INI loading definition verified\n";
    }
    Matrix a=Anchor(1,1.6f,3,0,0,0,1);
    assert(near(a.m[12],1)&&near(a.m[13],1.6f)&&near(a.m[14],0.5f));
    Matrix right=Anchor(1,1.6f,3,0,std::sqrt(0.5f),0,std::sqrt(0.5f));
    assert(near(right.m[12],-1.5f)&&near(right.m[14],3));
    Matrix exhibit=Multiply(a,Placement(ModelX,ModelY,PanelDistance-ModelDistance,0));
    assert(near(3-exhibit.m[14],ModelDistance));
    assert(near(exhibit.m[12],1+ModelX) && near(exhibit.m[13],1.6f+ModelY));
    assert(ModelX<0 && ModelY<0 && ModelDistance<2.1f);
    // Same tracking-space panel produces opposite horizontal offsets for eyes
    // 64mm apart. This guards against the old zero-disparity overlay regression.
    Matrix leftEye=Placement(0.032f,0,0,0),rightEye=Placement(-0.032f,0,0,0);
    Matrix l=Multiply(leftEye,a),r=Multiply(rightEye,a);
    assert(near(l.m[12]-r.m[12],0.064f));
    assert(near(l.m[14],r.m[14]));
    assert(near(RotationRadiansPerSecond*30,6));
    auto payload=field("EDID","Test");auto icon=field("ICON","Interface\\Loading\\test.dds");
    payload.insert(payload.end(),icon.begin(),icon.end());
    fo3loading::ParseLoadingRecord(42,payload);assert(fo3loading::gScreens.size()==1);
    assert(fo3loading::gScreens[0].iconPath=="Interface\\Loading\\test.dds");
    assert(fo3loading::TitlePictures(1,20).empty());
    fo3loading::ParseLoadingRecord(43,payload,0x400);
    fo3loading::ParseLoadingRecord(44,field("ICON","Interface/Loading/TEST.dds"),0x400);
    fo3loading::ParseLoadingRecord(45,field("ICON","Interface/Loading/other.dds"),0x404);
    assert(fo3loading::TitlePictures(1,20).size()==2);
    assert(fo3loading::TitlePictures(1,1).size()==1);
    assert(fo3loading::TitlePictures(1,0).empty());
    auto model=field("MODL","Weapons\\Pistol.NIF");fo3loading::ParseModelRecord(model);
    fo3loading::ParseModelRecord(model);assert(fo3loading::gModels.size()==1);
    fo3loading::ParseModelRecord(field("MODL","Clutter\\BodyParts\\BodyPart01.NIF"));
    assert(fo3loading::gModels.size()==1);
    model.back()=0;model[4]=255;fo3loading::ParseModelRecord(model);assert(fo3loading::gModels.size()==1);
    fo3loading::gScreens={ {1,"generic","","a",{}},{2,"world","","b",{9}},
                          {3,"cell","","c",{8}},{4,"generic2","","d",{}} };
    assert(fo3loading::Select(8,9)->formId==3);assert(fo3loading::Select(7,9)->formId==2);
    std::set<uint32_t> chosen;
    for(uint64_t i=0;i<100;++i)chosen.insert(fo3loading::Select(7,6,Mix(i))->formId);
    assert(chosen==std::set<uint32_t>({1,4}));
    std::vector<uint8_t> inflated;assert(!fo3loading::InflateRecord({1,2,3},fo3loading::COMPRESSED_RECORD,inflated));
    if(argc==2) {
        fo3loading::gScreens.clear();fo3loading::gModels.clear();fo3loading::gScreensPrepared=false;
        fo3loading::Prepare(argv[1]);assert(fo3loading::gScreens.size()==150);assert(!fo3loading::gModels.empty());
        const auto eligible=std::count_if(fo3loading::gScreens.begin(),fo3loading::gScreens.end(),
            [](const auto& s){return s.mainMenu;});
        const auto slides=fo3loading::TitlePictures(1,20);
        assert(eligible==19 && slides.size()==18 && slides==fo3loading::TitlePictures(1,20));
        assert(slides!=fo3loading::TitlePictures(2,20));
        std::cout<<"Title: "<<eligible<<" eligible records, "<<slides.size()<<" distinct pictures\n";
        std::cout<<"Original ESM: "<<fo3loading::gScreens.size()<<" pictures, "<<fo3loading::gModels.size()<<" exhibits\n";
    }
    std::cout<<"Loading presentation tests passed\n";
}
