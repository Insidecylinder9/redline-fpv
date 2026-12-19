#pragma once
#include "TuneBook.h"
#include "RadioNav.h"
#include "HAL/PlatformApplicationMisc.h"

// A deliberate apply step keeps live controls and undo independent of editing.
struct FTunePanel
{
    using FBook=rl::tune::Book;
    using FFrame=rl::tune::FrameBook;
    using FKind=rl::tune::Kind;
    FBook Book=rl::tune::defaultsBook(), Draft;
    int32 Quad=1,Page=0,Row=0,Axis=0,Pending=0;
    bool bOpen=false,bName=false,bStickNav=false,bDamaged=false;
    int32 Command=0, Letter=0;
    FString Name,Info;
    double Repeat=0;
    struct FAction {float X,Y,W,H; int32 Id;};
    mutable TArray<FAction> Buttons;
    static FString File(){return FPaths::ProjectSavedDir()/TEXT("RedLineTune-v3.txt");}
    void Load()
    {
        Book=rl::tune::defaultsBook();
        bDamaged=false;
        auto Read=[&](const FString& Path){
            const int64 Length=IFileManager::Get().FileSize(*Path);
            TArray<uint8> Bytes;
            return Length>0 && Length<=4096 && FFileHelper::LoadFileToArray(Bytes,*Path) &&
                rl::tune::loadBook(Book,std::string(reinterpret_cast<const char*>(Bytes.GetData()),Bytes.Num()));
        };
        const FString Backup=File()+TEXT(".bak");
        if(Read(File()) || Read(Backup))return;
        const FString Prior=FPaths::ProjectSavedDir()/TEXT("RedLineTune-v2.txt");
        const FString Old=FPaths::ProjectSavedDir()/TEXT("RedLineTune-v1.txt");
        if(!IFileManager::Get().FileExists(*File()) && (Read(Prior) || Read(Prior+TEXT(".bak"))))return;
        bDamaged=IFileManager::Get().FileExists(*File()) || IFileManager::Get().FileExists(*Backup);
        if(!bDamaged && IFileManager::Get().FileExists(*Old))bDamaged=!Read(Old);
        if(bDamaged)Book=rl::tune::defaultsBook();
    }
    bool Write(const FBook& Value)
    {
        if(!rl::tune::valid(Value))return false;
        const auto Raw=rl::tune::saveBook(Value);
        const FString Temp=File()+TEXT(".tmp");
        if(Raw.empty()||!FFileHelper::SaveArrayToFile(
            TArrayView<const uint8>(reinterpret_cast<const uint8*>(Raw.data()),int32(Raw.size())),*Temp))return false;
        const FString Backup=File()+TEXT(".bak");
        const FString Second=Backup+TEXT(".tmp");
        if(IFileManager::Get().Copy(*Second,*Temp)!=COPY_OK)return false;
        if(!IFileManager::Get().Move(*File(),*Temp,true,false,false,true))return false;
        return IFileManager::Get().Move(*Backup,*Second,true,false,false,true);
    }
    void Open(int32 Frame,bool UseRadio=false)
    {
        Draft=Book; Quad=Frame; Page=Row=Axis=Pending=0;Repeat=0;
        bOpen=true; bStickNav=UseRadio; bName=false; Command=Letter=0; Buttons.Reset();
        Info=bDamaged?TEXT("Unreadable profile file. Defaults loaded. Apply to replace it."):TEXT("");
    }
    const FFrame& Data()const{return Draft.frames[Quad];}
    FFrame& Data(){return Draft.frames[Quad];}
    static FString Label(const std::string& V){return FString(UTF8_TO_TCHAR(V.c_str()));}
    FString RateName(int32 Frame)const{
        const auto& Entry=Book.frames[Frame];
        return Label(Entry.rates[Entry.rate].name);
    }
    static const TCHAR* PowerLabel(int32 V){return V==1?TEXT("Race"):TEXT("Freestyle");}
    int32 Count()const{
        const auto& D=Data();const auto& R=D.rates[D.rate];
        if(!Page)return R.legacy?2:(R.rates.kind==FKind::Quick?8:7);
        return Page==1?5:7;
    }
    void Select(int32 P){Page=P;Row=0;Pending=0;Info.Reset();Command=0;}
    static int32 Cycle(int32 V,int32 Dir,int32 N){return (V+(Dir>0?1:-1)+N)%N;}
    void Edit(int32 Dir,int32 Scale)
    {
        using namespace rl::tune;
        auto& D=Data();auto& R=D.rates[D.rate];auto& F=D.feels[D.feel].feel;
        auto Inc=[&](int& Value,int Lo,int Hi,int Step=1){Value=FMath::Clamp(Value+Dir*Step*Scale,Lo,Hi);};
        Pending=0; Info.Reset();
        if(Row==0){
            auto& Slot=Page?D.feel:D.rate; Slot=Cycle(Slot,Dir,3);
            return;
        }
        if(Page==0)
        {
            if(Row==1){
                if(R.legacy){R.legacy=false; R.rates=defaults(FKind::Actual);}
                else setKind(R.rates,FKind(Cycle(int32(R.rates.kind),Dir,3)));
                Info=TEXT("Rate type changed. Starting values loaded for all axes.");
            }
            else if(Row==2)Axis=Cycle(Axis,Dir,3);
            else if(Row==7)R.rates.quickExpo=!R.rates.quickExpo;
            else adjust(R.rates,Axis,Row-3,Dir*Scale);
        }
        else if(Page==1)
        {
            F.classic=false;
            if(Row==1)Inc(F.ff,0,250);
            else if(Row==2)Inc(F.hz,0,255);
            else if(Row==3)Inc(F.boost,0,100);
            else if(Row==4)Inc(F.boostHz,5,50);
        }
        else if(Row==6)D.power=Cycle(D.power,Dir,2);
        else
        {
            F.classic=false;
            if(Row==1)Inc(F.mid,0,100);
            if(Row==2)Inc(F.expo,0,100);
            if(Row==3)Inc(F.limit,1,100);
            if(Row==4)F.clip=!F.clip;
            if(Row==5)Inc(F.idle,0,2000,5);
        }
        Row=FMath::Min(Row,Count()-1);
    }
    void Confirm(int32 Id)
    {
        using namespace rl::tune;
        auto& D=Data();
        if(Pending!=Id){
            Pending=Id;
            Info=Id==20?TEXT("Repeat Copy to replace the next slot with this profile."):
                          TEXT("Repeat Reset to restore this slot's factory settings.");
            return;
        }
        if(Id==20)
        {
            if(Page==0){
                const int Next=(D.rate+1)%3;D.rates[Next]=D.rates[D.rate]; D.rate=Next;
            } else {
                const int Next=(D.feel+1)%3;D.feels[Next]=D.feels[D.feel]; D.feel=Next;
            }
            Info=TEXT("Copied. The destination slot is selected.");
        } else {
            const auto Default=defaultsBook().frames[Quad];
            if(Page==0)D.rates[D.rate]=Default.rates[D.rate];
            else {
                D.feels[D.feel]=Default.feels[D.feel];
                if(Page==2)D.power=Default.power;
            }
            Info=TEXT("Factory settings restored in this draft.");
        }
        Pending=0;Row=0;
    }
    void Rename()
    {
        auto& D=Data();
        auto& Current=Page?D.feels[D.feel].name:D.rates[D.rate].name;
        if(!bName){Name.Reset();bName=true;Letter=0;Pending=0;Info.Reset();return;}
        Name.TrimStartAndEndInline();
        if(Name.IsEmpty()){Info=TEXT("Type a name first or press Esc.");return;}
        Current=TCHAR_TO_UTF8(*Name);bName=false;Info=TEXT("Renamed in this draft.");
    }
    // Pitch walks fields and the complete action list. Page navigation is
    // one row above the first field. Paste remains an explicit PC action.
    int32 Focus()const{
        static constexpr int32 Actions[]={19,20,21,24,25,12,11,23};
        return Command<0?Page+1:Command==0?0:Actions[Command-1];
    }
    void MoveFocus(int32 Direction){
        const int32 Last=Page?7:8;
        const int32 Current=Command<0?0:Command==0?1+Row:Count()+Command;
        const int32 Next=Cycle(Current,Direction,Count()+Last+1);
        Command=Next==0?-1:Next<=Count()?0:Next-Count();
        if(Command==0)Row=Next-1;
        Pending=0;Info.Reset();
    }
    static FString KeyText(int32 I){
        if(I<62)return FString::Chr(TEXT("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789")[I]);
        static const TCHAR* Names[]={TEXT("SPACE"),TEXT("-"),TEXT("."),TEXT("DEL"),
            TEXT("CLEAR"),TEXT("KEEP"),TEXT("BACK"),TEXT("A-Z")};
        return Names[I-62];
    }
    // 0 keeps the editor open. 1 discards. 2 commits and requests an idle restart.
    int32 Input(APlayerController* PC,RedLineNav::Reader& Nav,RedLineNav::Action Event,bool Connected,double Now)
    {
        using E=RedLineNav::Action;
        bStickNav=Connected && Nav.active;
        if(Event==E::Enable)Info.Reset();
        const auto Key=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
        const bool Shift=PC->IsInputKeyDown(EKeys::LeftShift)||PC->IsInputKeyDown(EKeys::RightShift);
        const bool Ctrl=PC->IsInputKeyDown(EKeys::LeftControl)||PC->IsInputKeyDown(EKeys::RightControl);
        if(bName){
            if(Key(EKeys::Escape)||Event==E::Back){bName=false;Info.Reset();return 0;}
            if(Key(EKeys::Enter)){Rename();return 0;}
            if(Event==E::Up)Letter=(Letter+60)%70;
            if(Event==E::Down)Letter=(Letter+10)%70;
            if(Event==E::Right)Letter=Letter/10*10+(Letter%10+1)%10;
            if(Event==E::Left)Letter=Letter/10*10+(Letter%10+9)%10;
            if(Event==E::Select){
                if(Letter==65){if(!Name.IsEmpty())Name.LeftChopInline(1);}
                else if(Letter==66)Name.Reset();
                else if(Letter==67)Rename();
                else if(Letter==68){bName=false;Info.Reset();}
                else if(Letter==69)Letter=0;
                else if(Name.Len()<18)Name.AppendChar(Letter==62?TCHAR(' '):KeyText(Letter)[0]);
                return 0;
            }
            if(Key(EKeys::BackSpace)&&!Name.IsEmpty())Name.LeftChopInline(1);
            if(Name.Len()<18){
                static const FKey Alpha[]={EKeys::A,EKeys::B,EKeys::C,EKeys::D,EKeys::E,EKeys::F,EKeys::G,EKeys::H,EKeys::I,EKeys::J,EKeys::K,EKeys::L,EKeys::M,EKeys::N,EKeys::O,EKeys::P,EKeys::Q,EKeys::R,EKeys::S,EKeys::T,EKeys::U,EKeys::V,EKeys::W,EKeys::X,EKeys::Y,EKeys::Z,EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::SpaceBar,EKeys::Period,EKeys::Hyphen};
                for(int32 I=0;I<int32(UE_ARRAY_COUNT(Alpha));++I)if(Key(Alpha[I])){
                    TCHAR Ch=TEXT("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .-")[I];
                    Name.AppendChar(Shift?Ch:FChar::ToLower(Ch));break;
                }
            }
            return 0;
        }
        int32 Action=0;
        if(bStickNav){
            if(Event==E::Back)Action=12;
            if(Event==E::Up||Event==E::Down)MoveFocus(Event==E::Down?1:-1);
            if(Event==E::Left||Event==E::Right){
                const int32 Direction=Event==E::Right?1:-1;
                if(Command<0){Select(Cycle(Page,Direction,3));Command=-1;}
                else if(Command==0)Edit(Direction,Nav.fast?10:1);
            }
            if(Event==E::Select && Command!=0)Action=Focus();
        }
        if(Key(EKeys::LeftMouseButton)){
            float X,Y;
            if(PC->GetMousePosition(X,Y))for(const auto& B:Buttons)
                if(X>=B.X&&Y>=B.Y&&X<B.X+B.W&&Y<B.Y+B.H){Action=B.Id;break;}
        }
        if(Key(EKeys::Escape)||Action==12){bOpen=false;return 1;}
        if(Key(EKeys::Enter)||Action==11){
            if(!Write(Draft)){Info=TEXT("Could not save settings. Check disk space.");return 0;}
            Book=Draft;bDamaged=bOpen=false;return 2;
        }
        if(Key(EKeys::One)||Action==1)Select(0);
        if(Key(EKeys::Two)||Action==2)Select(1);
        if(Key(EKeys::Three)||Action==3)Select(2);
        if(Key(EKeys::Tab))Select(Cycle(Page,Shift?-1:1,3));
        if(Key(EKeys::F3)||Action==19){Rename();return 0;}
        if(Key(EKeys::F4)||Action==20){Confirm(20);return 0;}
        if(Key(EKeys::F5)||Action==21){Confirm(21);return 0;}
        if(Key(EKeys::F6)||Action==24){
            auto& D=Data();const auto Fresh=rl::tune::defaultsBook().frames[Quad];
            D.rate=D.feel=1;
            D.rates[1]=Fresh.rates[1];D.feels[1]=Fresh.feels[1];
            Row=0;Pending=0; Info=TEXT("V5.1 Classic rates selected. Motor preset unchanged.");return 0;
        }
        if(Page==0){
            auto& R=Data().rates[Data().rate];
            if((Ctrl&&Key(EKeys::V))||Action==22){
                FString Clip; FPlatformApplicationMisc::ClipboardPaste(Clip);
                if(Clip.Len()>0&&Clip.Len()<=16384&&rl::tune::importRates(R.rates,TCHAR_TO_UTF8(*Clip))){
                    R.legacy=false;Row=0;Info=TEXT("Rate lines imported into this slot. Enter to apply.");
                }else Info=TEXT("No valid rate settings. The draft is unchanged.");
                Pending=0;return 0;
            }
            if((Ctrl&&Key(EKeys::C))||Action==23){
                if(R.legacy)Info=TEXT("Classic uses the original simulator curve. No matching CLI preset.");
                else{
                    const auto Raw=rl::tune::exportRates(R.rates);
                    FPlatformApplicationMisc::ClipboardCopy(UTF8_TO_TCHAR(Raw.c_str()));
                    Info=TEXT("Rate lines copied to clipboard.");
                }
                return 0;
            }
        }
        if((Key(EKeys::J)||Action==25)&&Connected){
            Nav.active=!Nav.active;Nav.stop();bStickNav=Nav.active;Command=0;
            Info=bStickNav?TEXT("Pitch selects. Roll edits. Yaw right confirms."):
                TEXT("Preview only. Idle, centre, then hold yaw left 1 s to navigate.");
        }
        int32 Move=Key(EKeys::Down)?1:Key(EKeys::Up)?-1:0, Dir=0;
        if(Move){Command=0;Row=Cycle(Row,Move,Count());Pending=0;}
        if(Action>=100){
            Command=0;
            Row=(Action-100)/3;
            Dir=(Action-100)%3-1;
            if(Row>=Count()){Row=0;return 0;}
        }
        const bool Minus=PC->IsInputKeyDown(EKeys::Left),Plus=PC->IsInputKeyDown(EKeys::Right);
        if(!Ctrl&&(Minus||Plus)&&(Now>=Repeat||Key(EKeys::Left)||Key(EKeys::Right))){
            Dir=Plus?1:-1; Repeat=Now+((Key(EKeys::Left)||Key(EKeys::Right))?.35:.07);
        }
        if(Dir){Command=0;Edit(Dir,Shift?10:1);}
        return 0;
    }
};
