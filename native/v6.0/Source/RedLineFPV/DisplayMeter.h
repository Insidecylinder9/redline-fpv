#pragma once

#include "CoreMinimal.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Rendering/SlateRenderer.h"
#include "RenderingThread.h"
#include "RenderTimer.h"
#include "RHIResources.h"
#include "Widgets/SWindow.h"

// Windows packaged-game benchmark only. The game thread, render thread and
// presentation thread each append to their own buffer. No per-frame file I/O,
// readbacks, waits, native hooks, sync changes or substitution of a present.
// LaunchEngineLoop copies GFrameCounter to GFrameCounterRenderThread in order.
// Slate passes that same counter to EndDrawingViewport for this window.
class FDisplayMeter
{
    struct FGame
    {
        uint64 Counter, Tick;
        int32 Pass, Frame;
        double Sample, Consume, Mixed;
        uint32 GameCycles;
    };
    struct FReady
    {
        uint64 Counter;
        uint32 FrameNumber;
        double At;
        uint32 RenderCycles;
    };
    struct FPresented
    {
        double Start, End;
        int32 Interval;
        uint32 RHICycles, GPUCycles;
        bool bSubmission;
    };
    // In D3D12Viewport.cpp both paths invoke PresentChecked() between the
    // two callbacks. Native return time is not a display scan-out timestamp.
    class FObserver final : public FRHICustomPresent
    {
        double Entered=0.;
        int32 Sync=0;
        bool bSubmission=false;
    public:
        TArray<FPresented> Results;
        bool bResized=false;
        virtual void OnBackBufferResize() override {bResized=true;}
        virtual bool NeedsNativePresent() override {return true;}
        virtual bool Present(FRHIViewport*,IRHICommandContext&,int32& Interval) override
        {
            Sync=Interval;
            bSubmission=false;
            Entered=FPlatformTime::Seconds();
            return true;
        }
        virtual bool PresentOnSubmissionThread(int32& Interval) override
        {
            Sync=Interval;
            bSubmission=true;
            Entered=FPlatformTime::Seconds();
            return true;
        }
        virtual void PostPresent() override
        {
            const double Returned=FPlatformTime::Seconds();
            Results.Add(FPresented{Entered,Returned,Sync,
                uint32(FPlatformAtomics::AtomicRead(reinterpret_cast<volatile int32*>(&GRHIThreadTime))),
                RHIGetGPUFrameCycles(),bSubmission});
        }
    };

    TArray<FGame> Inputs;
    TArray<FReady> Ready;
    TRefCountPtr<FObserver> Observer;
    TRefCountPtr<FRHIViewport> Viewport;
    FDelegateHandle Binding;
    SWindow* WatchedWindow=nullptr;

    void OnReady(SWindow& Window,ISlateViewportProvider&)
    {
        if(&Window!=WatchedWindow)return;
        Ready.Add(FReady{GFrameCounterRenderThread,GFrameNumberRenderThread,
            FPlatformTime::Seconds(),GRenderThreadTime});
    }
    void Detach()
    {
        if(!Observer.IsValid())return;
        // Drain both render and RHI threads outside all measured passes.
        FlushRenderingCommands();
        if(Binding.IsValid() && FSlateApplication::IsInitialized())
            if(auto* Renderer=FSlateApplication::Get().GetRenderer())
                Renderer->OnBackBufferReadyToPresent().Remove(Binding);
        Binding.Reset();
        if(Viewport.IsValid() && Viewport->GetCustomPresent()==Observer.GetReference())
            Viewport->SetCustomPresent(nullptr);
        WatchedWindow=nullptr;
        Viewport.SafeRelease();
        Observer.SafeRelease();
    }
    static FString Time(double T)
    {
        return T>0. && FMath::IsFinite(T)?FString::Printf(TEXT("%.9f"),T):FString();
    }
    static FString Delta(double A,double B)
    {
        return A>0. && B>=A && FMath::IsFinite(B)?
            FString::Printf(TEXT("%.6f"),(B-A)*1000.):FString();
    }
    static FString Cycles(uint32 Value)
    {
        return Value?FString::Printf(TEXT("%.6f"),FPlatformTime::ToMilliseconds(Value)):FString();
    }
public:
    FDisplayMeter()=default;
    FDisplayMeter(const FDisplayMeter&)=delete;
    FDisplayMeter& operator=(const FDisplayMeter&)=delete;
    ~FDisplayMeter(){Detach();}

    bool Start()
    {
        if(Observer.IsValid() || !GEngine || !GEngine->GameViewport ||
           !FSlateApplication::IsInitialized() || RHIGetInterfaceType()!=ERHIInterfaceType::D3D12)
            return false;
        auto Window=GEngine->GameViewport->GetWindow();
        auto* Renderer=FSlateApplication::Get().GetRenderer();
        if(!Renderer || !Window.IsValid())return false;
        FlushRenderingCommands();
        auto* Native=static_cast<FRHIViewport*>(Renderer->GetViewportResource(*Window));
        if(!Native || !Native->GetNativeSwapChain() || Native->GetCustomPresent())return false;
        Inputs.Reset(49152);
        Ready.Reset(49152);
        Observer=new FObserver;
        Observer->Results.Reserve(49152);
        Viewport=Native;
        WatchedWindow=Window.Get();
        Binding=Renderer->OnBackBufferReadyToPresent().AddRaw(this,&FDisplayMeter::OnReady);
        Viewport->SetCustomPresent(Observer.GetReference());
        if(Viewport->GetCustomPresent()!=Observer.GetReference()){Detach();return false;}
        return true;
    }
    void Record(int32 PassNumber,int32 FrameNumber,uint64 SolverTick,
                double RawEventTime,double ConsumptionTime,double MixedTime)
    {
        if(!Observer.IsValid())return;
        Inputs.Add(FGame{GFrameCounter,SolverTick,PassNumber,FrameNumber,
                         RawEventTime,ConsumptionTime,MixedTime,GGameThreadTime});
    }
    bool Save()
    {
        if(!Observer.IsValid())return false;
        TRefCountPtr<FObserver> Finished=Observer;
        Detach();
        const auto& Posts=Finished->Results;
        const FString Dir=FPaths::ProjectSavedDir();
        // Exact FIFO only. A resize, skipped native present, duplicate game
        // window pass, or reversed timestamp must never shift input labels.
        bool bPairable=!Finished->bResized && !Posts.IsEmpty() && Ready.Num()==Posts.Num();
        for(int32 I=0;bPairable && I<Ready.Num();++I)
            bPairable=Ready[I].At<=Posts[I].Start && Posts[I].Start<=Posts[I].End &&
                      (!I || (Ready[I-1].Counter<Ready[I].Counter && Posts[I-1].End<=Posts[I].Start));
        FString Csv=TEXT("pass,frame,solver_tick,game_counter,render_counter,render_frame,sample_s,consume_s,mix_s,render_ready_s,present_start_s,present_s,present_ms,sample_to_consume_ms,sample_to_mix_ms,sample_to_render_ms,sample_to_present_ms,render_to_present_ms,native_call_ms,game_ms,render_ms,rhi_ms,gpu_ms,sync_interval,submission_thread\n");
        Csv.Reserve(Posts.Num()*320+512);
        int32 Matched=0,At=0,Measured=0;
        for(const auto& G:Inputs)if(G.Pass>=0)++Measured;
        for(int32 I=0;I<Posts.Num();++I)
        {
            const auto& P=Posts[I];
            const auto* R=bPairable?&Ready[I]:nullptr;
            if(R)while(At<Inputs.Num() && Inputs[At].Counter<R->Counter)++At;
            const auto* G=R && At<Inputs.Num() && Inputs[At].Counter==R->Counter ? &Inputs[At] : nullptr;
            if(G && G->Pass>=0)++Matched;
            if(G)Csv+=FString::Printf(TEXT("%d,%d,%llu,%llu,"),G->Pass,G->Frame,
                static_cast<unsigned long long>(G->Tick),static_cast<unsigned long long>(G->Counter));
            else Csv+=TEXT(",,,,");
            if(R)Csv+=FString::Printf(TEXT("%llu,%u,"),static_cast<unsigned long long>(R->Counter),R->FrameNumber);
            else Csv+=TEXT(",,");
            const double Sample=G?G->Sample:0., Consume=G?G->Consume:0., Mix=G?G->Mixed:0., Render=R?R->At:0.;
            Csv+=Time(Sample)+TEXT(",")+Time(Consume)+TEXT(",")+Time(Mix)+TEXT(",")+Time(Render)+TEXT(",");
            Csv+=Time(P.Start)+TEXT(",")+Time(P.End)+TEXT(",")+Delta(I?Posts[I-1].End:0.,P.End)+TEXT(",");
            Csv+=Delta(Sample,Consume)+TEXT(",")+Delta(Sample,Mix)+TEXT(",")+Delta(Sample,Render)+TEXT(",");
            Csv+=Delta(Sample,P.End)+TEXT(",")+Delta(Render,P.End)+TEXT(",")+Delta(P.Start,P.End)+TEXT(",");
            // GT/RT/RHI update their previous-frame costs after the respective
            // observer. Use the next consecutive sample only. GPU is the most
            // recent asynchronous RHI result, not a frame-identified GPU query.
            const bool bNext=R && I+1<Ready.Num() && Ready[I+1].Counter==R->Counter+1;
            const bool bNextGame=G && At+1<Inputs.Num() && Inputs[At+1].Counter==G->Counter+1;
            Csv+=Cycles(bNextGame?Inputs[At+1].GameCycles:0)+TEXT(",")+Cycles(bNext?Ready[I+1].RenderCycles:0)+TEXT(",");
            Csv+=Cycles(bNext && !P.bSubmission?Posts[I+1].RHICycles:P.RHICycles)+TEXT(",")+Cycles(P.GPUCycles);
            Csv+=FString::Printf(TEXT(",%d,%d\n"),P.Interval,int32(P.bSubmission));
        }
        const FString Status=FString::Printf(TEXT("game_records=%d render_ready=%d native_returns=%d resized=%d exact_fifo=%d measured=%d matched=%d\n"),
            Inputs.Num(),Ready.Num(),Posts.Num(),int32(Finished->bResized),int32(bPairable),Measured,Matched)
            +TEXT("present_ms is native D3D12 Present return to return, not monitor scanout. GPU cycles are the latest asynchronous sample. Blank fields are unavailable.\n");
        using EEncoding=FFileHelper::EEncodingOptions;
        const bool bData=FFileHelper::SaveStringToFile(Csv,*(Dir/TEXT("display.csv")),EEncoding::ForceUTF8WithoutBOM);
        const bool bInfo=FFileHelper::SaveStringToFile(Status,*(Dir/TEXT("display-status.txt")),EEncoding::ForceUTF8WithoutBOM);
        return bData && bInfo && bPairable && Matched==Measured && Measured>0;
    }
};
