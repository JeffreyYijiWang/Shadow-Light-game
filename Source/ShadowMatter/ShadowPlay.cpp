#include "ShadowGame.h"
#include "ProceduralMeshComponent.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
using namespace SM;

void AShadowBody::Render(const FReceiver &R)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(ShadowMesh);
    if (!Shape.Num())
    {
        Ink->ClearAllMeshSections();
        return;
    }
    TArray<V> Points;
    TArray<int32> Indices;
    TArray<FColor> Colors;
    for (int i = 0; i < Shape.Num(); ++i)
    {
        Points.Add(R.World(Shape[i]) + R.Normal * .5);
        Colors.Add(Kind == EBodyKind::Deck ? FColor(38, 38, 38) : FColor::Black);
        if (i >= 2)
            Indices.Append({0, i - 1, i});
    }
    Ink->CreateMeshSection(0, Points, Indices, {}, {}, Colors, {}, false);
}
void APhysicalPlayerController::Simulate(float Dt)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(ShadowMovement);
    double Start = FPlatformTime::Seconds();
    FrameMs = FApp::GetDeltaTime() * 1000;
    auto Held = [&](FKey K) { return IsInputKeyDown(K); };
    auto Hit = [&](FKey K) { return WasInputKeyJustPressed(K); };
    double Input = Held(EKeys::Right) - Held(EKeys::Left) + GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
    if (Solo)
        Input += Held(EKeys::D) - Held(EKeys::A);
    if (FMath::Abs(Input) < .15)
        Input = 0;
    if (Hit(EKeys::SpaceBar) || Hit(EKeys::Gamepad_FaceButton_Bottom))
        Runner.Buffer = .12;
    if (Hit(EKeys::Down) || Hit(EKeys::Gamepad_FaceButton_Right))
    {
        Runner.Drop = .17;
        Runner.Support = -1;
        Runner.Grace = 0;
    }
    double Time = FMath::Min(.1, double(Dt));
    int Steps = FMath::Clamp(FMath::CeilToInt(Time / FMath::Max(.001f, PhysicsStep)), 1, 60);
    for (auto &B : Platforms)
    {
        B.Delta /= Steps;
        if (!B.Delta.IsNearlyZero())
            for (P &Q : B.Shape)
                Q -= B.Delta * Steps;
    }
    for (int i = 0; i < Steps; ++i)
    {
        for (auto &B : Platforms)
            if (!B.Delta.IsNearlyZero())
                for (P &Q : B.Shape)
                    Q += B.Delta;
        Runner.Step(Time / Steps, FMath::Clamp(Input, -1., 1.),
                    Held(EKeys::SpaceBar) || Held(EKeys::Gamepad_FaceButton_Bottom), Platforms, SpeedLimit,
                    Acceleration, Gravity, JumpHeight);
        if (Runner.Pos.Y < -475 || Runner.Pos.Y > 475)
        {
            Runner = FRunner();
            Runner.Pos = Spawn;
        }
    }
    CollisionMs = (FPlatformTime::Seconds() - Start) * 1000;
    Active = Level < 8 && Runner.Support == 1 && FMath::Abs(Runner.Pos.X - Goal.X) < 52;
    if (Active)
    {
        if (Hit(EKeys::Enter) || Hit(EKeys::Gamepad_Special_Left))
            Load(Level + 1);
    }
}
