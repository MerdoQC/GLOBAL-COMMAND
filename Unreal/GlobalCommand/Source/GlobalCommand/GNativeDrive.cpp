#include "GNativeDrive.h"
#include "GDriveAssist.h"
#include "Components/BoxComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/SpringArmComponent.h"
#include "Engine/World.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "PhysicsEngine/PhysicsThrusterComponent.h"
#include "BuoyancyComponent.h"
#include "WaterBodyActor.h"
#include "AerofoilSystem.h"
#include "SuspensionSystem.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarGCDrive(TEXT("gc.NativeDrive"),1,
    TEXT("1: Chaos preview, 0: arcade. Switch before entering an arena."));

struct FGDriveSprings
{
    Chaos::FSimpleSuspensionConfig Setup{};
    TArray<TUniquePtr<Chaos::FSimpleSuspensionSim>> Legs;
    FGDriveSprings()
    {
        Setup.SuspensionAxis=FVector(0,0,-1);
        Setup.SetSuspensionMaxRaise(20.f);
        Setup.SetSuspensionMaxDrop(20.f);
        Setup.SpringRate=2450.f;
        Setup.SpringPreload=0.f;
        Setup.CompressionDamping=210.f;
        Setup.ReboundDamping=210.f;
        Setup.SuspensionSmoothing=0;
        for(int I=0;I<4;++I)Legs.Add(MakeUnique<Chaos::FSimpleSuspensionSim>(&Setup));
    }
};

AGDriveBody::AGDriveBody()
{
    Box=CreateDefaultSubobject<UBoxComponent>(TEXT("PhysicsBody"));
    SetRootComponent(Box);
    Box->SetCollisionProfileName(TEXT("PhysicsActor"));
    Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Ignore);
    Box->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
    Box->SetGenerateOverlapEvents(true);
    Box->SetHiddenInGame(true);
    Box->SetAngularDamping(3.f);
    Engine=CreateDefaultSubobject<UPhysicsThrusterComponent>(TEXT("DriveThrust"));
    Engine->SetupAttachment(Box);
    Engine->SetRelativeRotation(FRotator(0,180,0));
    Engine->ThrustStrength=0.f;
    Engine->SetAutoActivate(false);
}

void UGNativeDrive::ResetDrive()
{
    if(IsValid(Rig))Rig->Destroy();
    Rig=nullptr;
    Springs.Reset();
    if(IsValid(Trail))Trail->DestroyComponent();
    Trail=nullptr;
    bFallback=false;
}

void UGNativeDrive::EndPlay(const EEndPlayReason::Type Reason)
{
    ResetDrive();
    if(IsValid(Inputs)&&Context)Inputs->RemoveMappingContext(Context);
    Super::EndPlay(Reason);
}

float UGNativeDrive::Axis(APlayerController* PC,FKey Positive,FKey Negative)
{
    auto* IC=GetOwner()->FindComponentByClass<UEnhancedInputComponent>();
    if(Context && IC!=BoundInput.Get())
    {
        if(IsValid(Inputs))Inputs->RemoveMappingContext(Context);
        Context=nullptr;
        Actions.Reset();
    }
    if(!Context && IC && PC->GetLocalPlayer())
    {
        Inputs=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
        if(Inputs)
        {
            BoundInput=IC;
            Context=NewObject<UInputMappingContext>(this);
            for(FKey Key:{EKeys::W,EKeys::S,EKeys::A,EKeys::D,EKeys::Up,EKeys::Down})
            {
                auto* Action=NewObject<UInputAction>(Context);
                Action->ValueType=EInputActionValueType::Boolean;
                Action->bConsumeInput=false;
                Context->MapKey(Action,Key);
                IC->BindActionValue(Action);
                Actions.Add(Key,Action);
            }
            Inputs->AddMappingContext(Context,0);
        }
    }
    auto Read=[&](FKey Key){
        if(IC && Actions.Contains(Key))return IC->GetBoundActionValue(Actions[Key].Get()).Get<bool>();
        return PC->IsInputKeyDown(Key);
    };
    return float(Read(Positive))-float(Read(Negative));
}

void UGNativeDrive::SetView(UCameraComponent* Camera,FVector Eye,FRotator View,bool Inside)
{
    if(!Boom)
    {
        Boom=NewObject<USpringArmComponent>(GetOwner());
        Boom->SetupAttachment(GetOwner()->GetRootComponent());
        Boom->bEnableCameraLag=false;
        Boom->CameraRotationLagSpeed=12.f;
        Boom->ProbeSize=8.f;
        Boom->RegisterComponent();
        Camera->AttachToComponent(Boom,FAttachmentTransformRules::SnapToTargetNotIncludingScale,USpringArmComponent::SocketName);
    }
    Boom->bDoCollisionTest=!Inside;
    Boom->bEnableCameraRotationLag=!Inside;
    Boom->TargetArmLength=Inside?0.f:float(Eye.Size());
    Boom->SetRelativeLocationAndRotation(Eye+View.Vector()*Boom->TargetArmLength,View);
    Camera->SetRelativeLocationAndRotation(FVector::ZeroVector,FRotator::ZeroRotator);
}

bool UGNativeDrive::Start(EGDriveKind Kind)
{
    if(!CVarGCDrive.GetValueOnGameThread())return false;
    const FTransform Pose=GetOwner()->GetActorTransform();
    Rig=GetWorld()->SpawnActorDeferred<AGDriveBody>(AGDriveBody::StaticClass(),Pose,GetOwner(),nullptr,
        ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if(!Rig)return false;
    auto* B=Rig->Box.Get();
    const bool Air=Kind==EGDriveKind::Flight,Sea=Kind==EGDriveKind::Sea;
    B->SetBoxExtent(Air?FVector(130,48,18):Sea?FVector(240,49,44):FVector(136,72,32));
    B->SetEnableGravity(!Air);
    if(Sea)
    {
        B->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Overlap);
        B->SetCollisionResponseToChannel(ECC_WorldDynamic,ECR_Overlap);
        Rig->Floatation=NewObject<UBuoyancyComponent>(Rig);
        for(double X:{-165.,165.})for(double Y:{-38.,38.})
        {
            auto& Pontoon=Rig->Floatation->BuoyancyData.Pontoons.AddDefaulted_GetRef();
            Pontoon.RelativeLocation=FVector(X,Y,-20);
            Pontoon.Radius=50.f;
        }
        Rig->Floatation->RegisterComponent();
    }
    if(Kind==EGDriveKind::Ground)Springs=MakeShared<FGDriveSprings>();
    Rig->FinishSpawning(Pose);
    B->SetSimulatePhysics(true);
    if(!B->IsSimulatingPhysics())return false;
    B->SetMassOverrideInKg(NAME_None,100.f,true);
    B->SetLinearDamping(Sea?.3f:.05f);
    if(Air)
    {
        B->SetPhysicsLinearVelocity(GetOwner()->GetActorForwardVector()*600.);
        Rig->Engine->Activate();
    }
    if(Sea)
    {
        B->UpdateOverlaps();
        TArray<AActor*> Water;
        Rig->GetOverlappingActors(Water,AWaterBody::StaticClass());
        if(!Water.Num())return false;
    }
    const TCHAR* FX=Air?TEXT("/Game/GlobalCommand/FX/NS_Air.NS_Air"):
        Sea?TEXT("/Game/GlobalCommand/FX/NS_Spray.NS_Spray"):TEXT("/Game/GlobalCommand/FX/NS_Dust.NS_Dust");
    if(auto* System=LoadObject<UNiagaraSystem>(nullptr,FX,nullptr,LOAD_NoWarn|LOAD_Quiet))
        Trail=UNiagaraFunctionLibrary::SpawnSystemAttached(System,GetOwner()->GetRootComponent(),NAME_None,
            Air?FVector(-190,0,0):Sea?FVector(-280,0,-30):FVector(-145,0,-60),
            FRotator::ZeroRotator,EAttachLocation::KeepRelativeOffset,false);
    return true;
}

void UGNativeDrive::Suspend(float Dt)
{
    auto* B=Rig->Box.Get();
    const FVector Up=B->GetUpVector();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(GCNativeSuspension),false,Rig);
    Query.AddIgnoredActor(GetOwner());
    int Index=0;
    for(double X:{-112.,112.})for(double Y:{-60.,60.})
    {
        auto& Leg=*Springs->Legs[Index++];
        const FVector Point=B->GetComponentTransform().TransformPosition(FVector(X,Y,-40));
        FHitResult Hit;
        const bool Contact=GetWorld()->LineTraceSingleByChannel(Hit,Point,Point-Up*40.,ECC_Visibility,Query);
        Leg.SetSuspensionLength(Contact?Hit.Distance:40.f,0.f);
        Leg.SetLocalVelocity(B->GetComponentTransform().InverseTransformVectorNoScale(B->GetPhysicsLinearVelocityAtPoint(Point)));
        Leg.Simulate(Dt);
        if(Contact && Hit.ImpactNormal.Z>.5)
        {
            const float Force=FMath::Clamp(Leg.GetSuspensionForce(),0.f,73500.f);
            B->AddForceAtLocation(Up*Force,Point);
        }
    }
}

bool UGNativeDrive::Step(EGDriveKind Kind,float Dt,const FVector& Center,const FRotator& Facing,
    float TargetSpeed,float Power,FVector& Position,FRotator& Rotation)
{
    if(bFallback || Dt<=0.f)return false;
    Dt=FMath::Clamp(Dt,.0001f,.05f);
    auto Fail=[this](){
        ResetDrive();
        bFallback=true;
        UE_LOG(LogTemp,Display,TEXT("GC: using arcade drive for %s"),*GetOwner()->GetName());
        return false;
    };
    if(!IsValid(Rig))
    {
        if(!Start(Kind))return Fail();
        UE_LOG(LogTemp,Display,TEXT("GC native drive active on %s"),*GetOwner()->GetName());
    }
    auto* B=Rig->Box.Get();
    const bool Air=Kind==EGDriveKind::Flight,Sea=Kind==EGDriveKind::Sea;
    const FVector V=B->GetPhysicsLinearVelocity();
    FVector P=B->GetComponentLocation();
    if(P.ContainsNaN() || V.ContainsNaN())return Fail();
    if(Sea)
    {
        TArray<AActor*> Water;
        Rig->GetOverlappingActors(Water,AWaterBody::StaticClass());
        if(GCDriveAssist::RecoverSea(Water.Num()>0,P.Z-Center.Z))return Fail();
    }
    if(!Air && !Sea)
    {
        // The existing terrain sweep supplies the expected safe chassis height.
        if(FMath::Abs(P.Z-Position.Z)>85.)return Fail();
        if(FMath::Abs(P.Z-Center.Z)>100000.)return Fail();
    }
    if(Air)
    {
        FVector Local=P-Center;
        Local.X=GCDriveAssist::Wrap(Local.X);
        Local.Y=GCDriveAssist::Wrap(Local.Y);
        Local.Z=FMath::Clamp(Local.Z,-1200.,1800.);
        if(!(P-Center).Equals(Local,.001))
        {
            P=Center+Local;
            B->SetWorldLocation(P,false,nullptr,ETeleportType::TeleportPhysics);
            if((Local.Z>=1800. && V.Z>0.)||(Local.Z<=-1200. && V.Z<0.))
                B->SetPhysicsLinearVelocity(FVector(V.X,V.Y,0));
        }
    }
    else if(Sea && (FMath::Abs(P.X-Center.X)>4800. || FMath::Abs(P.Y-Center.Y)>4800.))
    {
        P=GetOwner()->GetActorLocation();
        B->SetWorldLocation(P,false,nullptr,ETeleportType::TeleportPhysics);
        B->SetPhysicsLinearVelocity(FVector::ZeroVector);
    }

    const FRotator Actual=B->GetComponentRotation();
    const FRotator Error=(Facing-Actual).GetNormalized();
    FVector Spin=B->GetPhysicsAngularVelocityInDegrees();
    Spin.Z=FMath::Clamp(Error.Yaw*10.,-120.,120.);
    if(Air)
    {
        Spin=Actual.Quaternion().RotateVector(FVector(-Error.Roll*8.,-Error.Pitch*8.,0.))+FVector(0,0,Spin.Z);
        // Assisted arcade flight. Chaos evaluates wing forces at game scale.
        Chaos::FAerofoilConfig Setup{};
        Setup.Area=6.f;
        Setup.UpAxis=FVector::UpVector;
        Setup.StallAngle=25.f;
        Setup.LiftMultiplier=1.f;
        Setup.DragMultiplier=1.f;
        Setup.MinCeiling=100.f;
        Setup.MaxCeiling=200.f;
        Chaos::FAerofoil Wing(&Setup);
        Wing.SetDensityOfMedium(1.225f);
        Wing.SetControlSurface(0.f);
        FTransform Body=B->GetComponentTransform();
        const FVector Aero=Wing.GetForce(Body,V*.01f,float(P.Z-Center.Z)*.01f,Dt);
        if(!Aero.ContainsNaN())B->AddForce(Aero.GetClampedToMaxSize(200.)*100.);
        const FVector Forward=B->GetForwardVector();
        const double Along=FVector::DotProduct(V,Forward);
        const double Accel=GCDriveAssist::ForwardAcceleration(TargetSpeed,Along);
        Rig->Engine->ThrustStrength=float(FMath::Max(0.,Accel)*B->GetMass());
        B->AddForce(Forward*FMath::Min(0.,Accel)-(V-Forward*Along)*7.,NAME_None,true);
    }
    else
    {
        if(!Sea)Suspend(Dt);
        const FVector Target=B->GetForwardVector()*TargetSpeed;
        FVector Correction=(Target-V)*(Sea?2.5:6.);
        Correction.Z=0;
        B->AddForce(Correction.GetClampedToMaxSize(Sea?500.:1600.),NAME_None,true);
    }
    B->SetPhysicsAngularVelocityInDegrees(Spin.GetClampedToMaxSize(360.));
    if(IsValid(Trail))
    {
        Trail->SetVariableFloat(TEXT("User.Speed"),FMath::Clamp(Power,0.f,1.f));
        if(Power<.02f && Trail->IsActive())Trail->Deactivate();
        if(Power>=.02f && !Trail->IsActive())Trail->Activate();
    }
    Position=P;
    Rotation=Actual;
    return true;
}
