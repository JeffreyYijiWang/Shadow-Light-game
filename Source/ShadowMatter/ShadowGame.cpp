#include "ShadowGame.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Canvas.h"
#include "Kismet/GameplayStatics.h"

using namespace SM;
AShadowGameMode::AShadowGameMode()
{
    DefaultPawnClass = nullptr;
    PlayerControllerClass = APhysicalPlayerController::StaticClass();
    HUDClass = AShadowDebugManager::StaticClass();
}
AShadowBody::AShadowBody()
{
    Box = CreateDefaultSubobject<UBoxComponent>("Bounds");
    RootComponent = Box;
    Box->SetCollisionProfileName("BlockAllDynamic");
    Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}
void AShadowBody::Refresh()
{
    Last = GetActorTransform();
    Vertices.Reset();
    for (V Q : Local)
        Vertices.Add(Last.TransformPosition(Q));
    Dirty = false;
}
bool AShadowBody::ChangedProperties()
{
    uint32 H = HashCombine(GetTypeHash(Extent), GetTypeHash(Sides));
    H = HashCombine(H, GetTypeHash((int32)Kind * 2 + Directional));
    H = HashCombine(H, GetTypeHash(Absorption));
    H = HashCombine(H, GetTypeHash(RefractiveIndex));
    H = HashCombine(H, GetTypeHash(Transmission.ToFColor(false)));
    if (H == MaterialHash)
        return false;
    MaterialHash = H;
    Local = Primitive(Extent, Sides);
    Box->SetBoxExtent(Extent);
    return true;
}
AShadowBody *APhysicalPlayerController::Add(EBodyKind K, V Pos, V E, bool CanMove, FRotator Rot, int Count)
{
    auto *B = GetWorld()->SpawnActor<AShadowBody>();
    B->Kind = K;
    B->Extent = E;
    B->Movable = CanMove;
    B->Sides = Count;
    B->Box->SetBoxExtent(E);
    B->SetActorLocationAndRotation(Pos, Rot);
    B->Initial = B->GetActorTransform();
    B->Local = Primitive(E, Count);
    if (K == EBodyKind::Deck)
        B->Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    B->Ink = NewObject<UProceduralMeshComponent>(B);
    B->Ink->SetCastShadow(false);
    B->Ink->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    B->Ink->SetAbsolute(true, true, true);
    B->Ink->RegisterComponent();
    B->Ink->SetWorldTransform(FTransform::Identity);
    B->Ink->SetMaterial(
        0, LoadObject<UMaterialInterface>(
               nullptr,
               TEXT("/Engine/EngineDebugMaterials/VertexColorViewMode_ColorOnly.VertexColorViewMode_ColorOnly")));
    Bodies.Add(B);
    return B;
}
void APhysicalPlayerController::BeginPlay()
{
    Super::BeginPlay();
    bAutoManageActiveCameraTarget = false;
    auto *Cam = GetWorld()->SpawnActor<ACameraActor>(V(-ViewDistance, 0, 0), FRotator::ZeroRotator);
    Cam->GetCameraComponent()->SetFieldOfView(61);
    Cam->GetCameraComponent()->bConstrainAspectRatio = true;
    SetViewTarget(Cam);
    auto *Sun = GetWorld()->SpawnActor<ADirectionalLight>(V::ZeroVector, FRotator(-35, 0, 0));
    auto *Light = CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetCastShadows(false);
    Light->SetIntensity(3);
    auto Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto Panel = [&](V Pos, V Size, float Gray) {
        auto *A = GetWorld()->SpawnActor<AStaticMeshActor>();
        auto *C = A->GetStaticMeshComponent();
        C->SetMobility(EComponentMobility::Movable);
        C->SetStaticMesh(Cube);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCastShadow(false);
        A->SetActorLocation(Pos);
        A->SetActorScale3D(Size / 100);
        C->CreateDynamicMaterialInstance(0)->SetVectorParameterValue("Color", FLinearColor(Gray, Gray, Gray));
    };
    Panel({10, 0, 0}, {20, 1800, 960}, 1);
    Panel({-200, 0, -495}, {420, 2100, 30}, .3f);
    for (int S : {-1, 1})
        Panel({-50, S * 920., 0}, {120, 40, 960}, .4f);
    bShowMouseCursor = true;
    SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
    Load(StartLevel);
}
void APhysicalPlayerController::Load(int Index)
{
    Selected = nullptr;
    Drag = false;
    Mirror = nullptr;
    Path.Reset();
    for (auto B : Bodies)
        B->Destroy();
    Bodies.Reset();
    Level = FMath::Clamp(Index, 1, 8);
    Platforms.Reset();
    Active = false;
    Axis = V::ForwardVector;
    Runner = FRunner();
    Spawn = {-760, -310};
    Goal = {755, Level == 1 ? 100. : Level == 3 ? 305. : -150.};
    Runner.Pos = Spawn;
    Add(EBodyKind::Deck, {-1, -750, Spawn.Y - 20}, {1, 145, 20}, false);
    Add(EBodyKind::Deck, {-1, 750, Goal.Y - 20}, {1, 145, 20}, false);
    Lamp = Add(EBodyKind::Lamp, {-600, 0, 0}, {17, 17, 17});
    if (Level == 1)
        for (int i = -1; i <= 1; ++i)
            Add(EBodyKind::Block, {-240, i * 195., -130}, {20, 62, 35});
    if (Level == 2)
        Add(EBodyKind::Block, {-300, 0, -135}, {16, 235, 18}, true, FRotator(0, 0, 55));
    if (Level == 3)
        Add(EBodyKind::Block, {-300, -240, -160}, {15, 55, 24});
    if (Level == 4)
        Add(EBodyKind::Block, {-190, 0, -80}, {12, 94, 14});
    if (Level == 5)
    {
        Lamp->SetActorLocation({-340, 0, 0});
        Lamp->Initial = Lamp->GetActorTransform();
        Lamp->Movable = false;
        Mirror = Add(EBodyKind::Mirror, {-550, 0, -62}, {6, 175, 95}, true, FRotator(0, 28, 0));
        Add(EBodyKind::Block, {-145, 0, -208}, {14, 338, 25}, false);
        Axis = V::UpVector;
    }
    if (Level == 6)
    {
        Add(EBodyKind::Glass, {-250, -120, -181}, {6, 94, 32});
        Add(EBodyKind::Filter, {-265, 140, -180}, {8, 90, 28})->Transmission = FLinearColor(.1f, .46f, .22f);
    }
    if (Level == 7)
    {
        Add(EBodyKind::Slab, {-310, 0, -142}, {40, 250, 65}, true, FRotator(0, 0, 54));
        Axis = V::ForwardVector;
    }
    if (Level == 8)
    {
        Mirror = Add(EBodyKind::Mirror, {-680, 0, 0}, {5, 210, 175});
        Add(EBodyKind::Block, {-180, 180, -160}, {65, 65, 50}, true, FRotator::ZeroRotator, 16);
        Add(EBodyKind::Glass, {-220, -165, -95}, {10, 85, 30});
    }
}
void APhysicalPlayerController::UpdateShapes()
{
    double Start = FPlatformTime::Seconds();
    Changed = 0;
    MeshMs = 0;
    for (auto B : Bodies)
        B->Dirty |= B->ChangedProperties();
    bool All = Lamp->Dirty || !Lamp->Last.Equals(Lamp->GetActorTransform());
    if (Lamp->Directional)
        Path.Reset();
    else if (Mirror)
    {
        All |= Mirror->Dirty || !Mirror->Last.Equals(Mirror->GetActorTransform());
        if (All)
        {
            FReceiver Face{Mirror->GetActorLocation(), Mirror->GetActorForwardVector(),
                           Mirror->GetActorRightVector(), Mirror->GetActorUpVector(),
                           P(Mirror->Extent.Y, Mirror->Extent.Z)};
            Path.Emplace(Lamp->GetActorLocation(), Face, Wall);
        }
    }
    Platforms.SetNum(Bodies.Num());
    for (int Index = 0; Index < Bodies.Num(); ++Index)
    {
        auto B = Bodies[Index];
        auto &Platform = Platforms[Index];
        Platform.Id = Index;
        Platform.Delta = P(0, 0);
        bool Moved = B->Dirty || !B->Last.Equals(B->GetActorTransform());
        if (Moved)
            B->Refresh();
        if (!Moved && !All)
            continue;
        if (!Moved && B->Kind == EBodyKind::Deck)
            continue;
        if (B->Kind == EBodyKind::Deck)
            B->Shape = Project(B->Vertices, V::ForwardVector, Wall, true);
        else if (B->Kind == EBodyKind::Block && Path.IsSet())
            B->Shape = Path->Silhouette(B->Vertices, Wall);
        else if (B->Kind == EBodyKind::Block)
            B->Shape =
                Project(B->Vertices, Lamp->Directional ? Lamp->GetActorForwardVector() : Lamp->GetActorLocation(),
                        Wall, Lamp->Directional);
        else if (B->Glass())
        {
            FReceiver Face{B->GetActorLocation(), B->GetActorForwardVector(), B->GetActorRightVector(),
                           B->GetActorUpVector(), P(B->Extent.Y, B->Extent.Z)};
            FSlab Slab{Face, 2 * B->Extent.X, B->Kind == EBodyKind::Slab ? double(B->RefractiveIndex) : 1.,
                       B->Absorption, B->Transmission.GetLuminance()};
            B->Shape = Slab.Footprint(Lamp->GetActorLocation(), Wall, ShadowThreshold, B->Paths);
        }
        else
            continue;
        auto Anchor = [](const Poly &A) {
            P Lo = A[0], Hi = Lo;
            for (P Q : A)
            {
                Lo = Lo.ComponentMin(Q);
                Hi = Hi.ComponentMax(Q);
            }
            return P((Lo.X + Hi.X) * .5, Hi.Y);
        };
        if (Platform.Shape.Num() && B->Shape.Num())
            Platform.Delta = Anchor(B->Shape) - Anchor(Platform.Shape);
        Platform.Shape = B->Shape;
        double T = FPlatformTime::Seconds();
        B->Render(Wall);
        MeshMs += (FPlatformTime::Seconds() - T) * 1000;
        ++Changed;
    }
    ProjectionMs = (FPlatformTime::Seconds() - Start) * 1000 - MeshMs;
}
void APhysicalPlayerController::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    Controls(Dt);
    UpdateShapes();
    if (Classes && (Changed || Field.N != Resolution))
        Illuminate();
    Simulate(Dt);
}
void APhysicalPlayerController::Controls(float Dt)
{
    auto Hit = [&](FKey K) { return WasInputKeyJustPressed(K); };
    auto Held = [&](FKey K) { return IsInputKeyDown(K); };
    if (Hit(EKeys::Tab))
        Solo = !Solo;
    const FKey Numbers[] = {EKeys::One,  EKeys::Two, EKeys::Three, EKeys::Four,
                            EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight};
    for (int i = 0; i < 8; ++i)
        if (Hit(Numbers[i]))
            Load(i + 1);
    if (Level == 8)
    {
        if (Hit(EKeys::B) || Hit(EKeys::C))
            Add(EBodyKind::Block, {-290, 0, 120}, {45, 60, 35}, true, FRotator::ZeroRotator,
                Hit(EKeys::C) ? 20 : 0);
        if (Hit(EKeys::G))
            Add(EBodyKind::Slab, {-200, 100, 100}, {24, 92, 55});
        if (Hit(EKeys::T))
        {
            auto *Stem = Add(EBodyKind::Block, {-230, -225, 80}, {32, 26, 72});
            auto *Bar = Add(EBodyKind::Block, {-230, -225, 177}, {32, 96, 25});
            Bar->AttachToActor(Stem, FAttachmentTransformRules::KeepWorldTransform);
        }
        if (Hit(EKeys::L))
            Lamp->Directional = !Lamp->Directional;
    }
    if (Hit(EKeys::F1))
        Help = !Help;
    if (Hit(EKeys::F2))
        Debug = !Debug;
    if (Hit(EKeys::F3))
        Edges = !Edges;
    if (Hit(EKeys::F4))
        Rays = !Rays;
    if (Hit(EKeys::F5) || Hit(EKeys::Gamepad_Special_Right))
        Load(Level);
    if (Hit(EKeys::F6))
        UGameplayStatics::SetGlobalTimeDilation(this,
                                                UGameplayStatics::GetGlobalTimeDilation(this) < .9 ? 1 : .25);
    if (Hit(EKeys::F7))
        Stats = !Stats;
    if (Hit(EKeys::F8))
    {
        Classes = !Classes;
        Field.N = 0;
    }
    if (Hit(EKeys::I))
        Resolution = Resolution == 512 ? 128 : Resolution * 2;
    if (Hit(EKeys::K))
    {
        Caustics = !Caustics;
        Field.N = 0;
    }
    if (Hit(EKeys::X))
        Axis = V::ForwardVector;
    if (Hit(EKeys::Y))
        Axis = V::RightVector;
    if (Hit(EKeys::Z))
        Axis = V::UpVector;
    if (Hit(EKeys::Gamepad_FaceButton_Top))
        Axis = V(Axis.Z, Axis.X, Axis.Y);
    int W, H;
    GetViewportSize(W, H);
    float X, Y;
    GetInputMouseDelta(X, Y);
    P Stick(GetInputAnalogKeyState(EKeys::Gamepad_RightX), -GetInputAnalogKeyState(EKeys::Gamepad_RightY));
    if (Stick.Size() > .15 || Hit(EKeys::Gamepad_RightTrigger))
        Pad = true;
    if (X || Y || Hit(EKeys::LeftMouseButton))
        Pad = false;
    if (Pad)
        Cursor = (Cursor + Stick * Dt * 750).ClampAxes(0, W).ComponentMin(P(W, H));
    else if (GetMousePosition(X, Y))
        Cursor = P(X, Y);
    V O, D, Q;
    if (!DeprojectScreenPositionToWorld(Cursor.X, Cursor.Y, O, D))
        return;
    if (Hit(EKeys::LeftMouseButton) || Hit(EKeys::Gamepad_RightTrigger))
    {
        FHitResult Result;
        FCollisionQueryParams Params;
        for (auto B : Bodies)
            if (!B->Movable)
                Params.AddIgnoredActor(B);
        GetWorld()->LineTraceSingleByChannel(Result, O, O + D * 5000, ECC_Visibility, Params);
        Selected = Cast<AShadowBody>(Result.GetActor());
        if (Selected && Selected->GetAttachParentActor())
            Selected = Cast<AShadowBody>(Selected->GetAttachParentActor());
        if (Selected && !Selected->Movable)
            Selected = nullptr;
        Drag = Selected && Ray(O, D, Selected->GetActorLocation(), V::ForwardVector, Q);
        if (Drag)
            Offset = Selected->GetActorLocation() - Q;
    }
    Drag &= Held(EKeys::LeftMouseButton) || Held(EKeys::Gamepad_RightTrigger);
    if (!Selected)
        return;
    if (Hit(EKeys::R) || Hit(EKeys::Gamepad_FaceButton_Left))
    {
        Selected->SetActorTransform(Selected->Initial);
        Drag = false;
        return;
    }
    float DX, DY;
    GetInputMouseDelta(DX, DY);
    double Angle =
        Dt * RotationRate *
        (Held(EKeys::E) + Held(EKeys::Gamepad_RightShoulder) - Held(EKeys::Q) - Held(EKeys::Gamepad_LeftShoulder));
    if (Held(EKeys::RightMouseButton))
        Angle += DX;
    if (Angle)
        Selected->AddActorWorldRotation(FQuat(Axis, FMath::DegreesToRadians(Angle)));
    V Target = Selected->GetActorLocation();
    Target.X += DepthStep * (Hit(EKeys::MouseScrollUp) - Hit(EKeys::MouseScrollDown) +
                             Hit(EKeys::Gamepad_DPad_Up) - Hit(EKeys::Gamepad_DPad_Down));
    if (Drag && !Held(EKeys::RightMouseButton) && Ray(O, D, Target, V::ForwardVector, Q))
        Target = Q + Offset;
    if (Snap > 0)
        Target = Target.GridSnap(Snap);
    Target = Target.ComponentMax(-Range).ComponentMin(V(-40, Range.Y, Range.Z));
    if (Level == 5)
        Target.X = FMath::Min(Target.X, -395.);
    Selected->SetActorLocation(Target, true);
}
void AShadowDebugManager::DrawHUD()
{
    Super::DrawHUD();
    auto *C = Cast<APhysicalPlayerController>(PlayerOwner);
    if (!C || !C->Lamp)
        return;
    auto Screen = [&](V A) {
        P B;
        C->ProjectWorldLocationToScreen(A, B);
        return B;
    };
    auto Line = [&](P A, P B, FLinearColor Color, float Width = 2) { DrawLine(A.X, A.Y, B.X, B.Y, Color, Width); };
    for (auto B : C->Bodies)
    {
        FLinearColor Color = B == C->Selected ? FLinearColor(1, .3f, 0)
                             : B == C->Lamp   ? FLinearColor::Yellow
                                              : FLinearColor(0, .25, 1);
        if (B == C->Mirror && B != C->Selected)
            Color = FLinearColor(0, 1, 1);
        if (B->Glass() && B != C->Selected)
            Color = FLinearColor(0, .7f, .2f, .75f);
        if (C->Rays)
            for (int i = 0; i < B->Paths.Num(); i += 100)
            {
                auto &G = B->Paths[i];
                Line(Screen(C->Lamp->GetActorLocation()), Screen(G.Entry), FLinearColor::Yellow, 1);
                Line(Screen(G.Entry), Screen(G.Exit), FLinearColor::Green, 2);
                Line(Screen(G.Exit), Screen(G.Hit), FLinearColor::Green, 1);
            }
        int N = B->Kind == EBodyKind::Deck ? 0 : B->Vertices.Num() / 2;
        for (int i = 0; i < 2 * N; ++i)
        {
            P A = Screen(B->Vertices[i]);
            Line(A, Screen(B->Vertices[i - i % N + (i + 1) % N]), Color);
            if (i < N)
                Line(A, Screen(B->Vertices[i + N]), Color);
        }
        for (int i = 0; (C->Edges || C->Rays) && i < B->Shape.Num(); ++i)
        {
            P A = Screen(C->Wall.World(B->Shape[i]));
            Line(A, Screen(C->Wall.World(B->Shape[(i + 1) % B->Shape.Num()])),
                 C->Edges ? FLinearColor::Red : FLinearColor::Black);
            if (C->Rays && B->Kind == EBodyKind::Block)
            {
                P Source = Screen(C->Lamp->GetActorLocation());
                V Q;
                if (C->Path.IsSet() && C->Path->Bounce(C->Wall.World(B->Shape[i]), Q))
                {
                    Line(Source, Screen(Q), FLinearColor::Yellow, 1);
                    Line(Screen(Q), A, FLinearColor(0, 1, 1), 1);
                    Line(Screen(C->Path->Virtual), Screen(Q), FLinearColor::Blue, 1);
                }
                else
                    Line(Source, A, FLinearColor::Yellow, 1);
            }
        }
    }
    if (C->Pad)
        DrawRect(FLinearColor::Red, C->Cursor.X - 4, C->Cursor.Y - 4, 8, 8);
    auto At = [&](P Q) { return Screen(C->Wall.World(Q)); };
    if (C->Classes && C->Field.N)
    {
        auto &Grid = C->Field;
        FLinearColor Palette[] = {FLinearColor(.2f, 0, .5f, .52f), FLinearColor(0, .8f, .4f, .5f),
                                  FLinearColor(1, 1, 0, .22f), FLinearColor(1, .1f, 0, .65f)};
        for (int Y = 0; Y < Grid.N; ++Y)
        {
            for (int X = 0; X < Grid.N;)
            {
                int Start = X;
                int Class = Grid.Class(Grid.Light[Y * Grid.N + X++]);
                while (X < Grid.N && Grid.Class(Grid.Light[Y * Grid.N + X]) == Class)
                    ++X;
                P A = At(Grid.Local({Start - .5, Y + .5})), B = At(Grid.Local({X - .5, Y - .5}));
                DrawRect(Palette[Class], A.X, A.Y, B.X - A.X, B.Y - A.Y);
            }
        }
        for (auto &Pair : Grid.Contours)
            Line(At(Pair.Key), At(Pair.Value), FLinearColor::White, 1);
        DrawText(
            FString::Printf(TEXT("%d  %.2f ms    purple shadow / green partial / yellow lit / red concentrated"),
                            Grid.N, C->FieldMs),
            FLinearColor::Red, 20, 107);
    }
    Line(At({-900, -475}), At({900, -475}), FLinearColor::Red, 5);
    if (C->Level < 8)
    {
        P A = At(C->Goal), B = At(C->Goal + P(0, 65));
        Line(A, B, FLinearColor::Green, 8);
        Line(A - P(22, 3), A + P(22, -3), FLinearColor(1, .3f, 0), 7);
        if (C->Active)
            DrawText(TEXT("ENTER"), FLinearColor::Black, B.X - 25, B.Y - 25);
    }
    P Feet = At(C->Runner.Pos), Head = At(C->Runner.Pos + P(0, 46));
    Line(Feet, Head, FLinearColor::White, 17);
    Line(Feet, Head, FLinearColor::Black, 12);
    const TCHAR *Names[] = {TEXT("Staircase"),  TEXT("Bridge"),       TEXT("Elevator"),   TEXT("Scale"),
                            TEXT("Reflection"), TEXT("Transmission"), TEXT("Refraction"), TEXT("Sandbox")};
    DrawRect(FLinearColor(0, 0, 0, .84f), 8, 5, 880, C->Help ? 72 : 27);
    DrawText(FString::Printf(TEXT("SHADOWMATTER    %d   %s     F1 Controls    %s"), C->Level, Names[C->Level - 1],
                             C->Solo ? TEXT("Solo A/D") : TEXT("Co-op")),
             FLinearColor::White, 20, 10, nullptr, 1.3f);
    if (C->Help)
        DrawText(TEXT("Arrows move / Space jump / Down drop / Enter at green flag / 1-8 rooms / F2-4 debug / F6 "
                      "slow / F7 stats / F8 light"),
                 FLinearColor::White, 20, 54);
    if (C->Stats || C->Debug)
        DrawText(FString::Printf(TEXT("%.2f ms   projection %.3f   mesh %.3f   collision %.3f    %d bodies   %d "
                                      "updated    support %d"),
                                 C->FrameMs, C->ProjectionMs, C->MeshMs, C->CollisionMs, C->Bodies.Num(),
                                 C->Changed, C->Runner.Support),
                 FLinearColor::Red, 20, 85);
    if (C->Debug)
    {
        for (auto B : C->Bodies)
        {
            if (B->Kind == EBodyKind::Deck) continue;
            P Where = Screen(B->GetActorLocation());
            DrawText(FString::Printf(TEXT("X %.0f   area %.0f   %d vertices"), B->GetActorLocation().X,
                    Area(B->Shape), B->Shape.Num()), FLinearColor::Red, Where.X, Where.Y);
        }
    }
    if (C->Help)
        DrawText(
            TEXT("Drag LMB  /  Wheel depth  /  RMB or Q E rotate  /  X Y Z axis  /  R restore  /  F5 restart"),
            FLinearColor::White, 20, 35);
}
