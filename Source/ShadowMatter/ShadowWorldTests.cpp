#include "ShadowGame.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowFieldTest, "ShadowMatter.Illumination",
                                 EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowFieldTest::RunTest(const FString &)
{
    using namespace SM;
    for (int Res : {128, 256, 512})
    {
        SM::FField Buffer;
        Buffer.Reset(Res, {1, 1});
        Buffer.Raster({{-1, -1}, {0, -1}, {0, 1}, {-1, 1}}, [](float &I) { I = 1; });
        Buffer.March(.5);
        TestEqual(TEXT("straight isoline"), Buffer.Contours.Num(), Res - 1);
        TestTrue(TEXT("isoline position"), FMath::Abs(Buffer.Contours[0].Key.X) < .0001);
        Buffer.Splat({-.5, 0}, 1);
        TestEqual(TEXT("accumulation"), Buffer.Class(Buffer.Light[Res * Res / 2 + Res / 4]), 3);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowWorldTest, "ShadowMatter.Rooms",
                                 EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FShadowWorldTest::RunTest(const FString &)
{
    for (auto &Context : GEngine->GetWorldContexts())
    {
        UWorld *World = Context.World();
        if (!World || !World->IsGameWorld())
            continue;
        auto *C = Cast<APhysicalPlayerController>(World->GetFirstPlayerController());
        if (!C)
            continue;
        for (int i = 1; i <= 8; ++i)
        {
            C->Load(i);
            if (i == 5 || i == 7)
                C->Bodies[3]->SetActorRotation(FRotator::ZeroRotator);
            C->UpdateShapes();
            C->Simulate(1.f / 60);
            TestEqual(TEXT("grounded spawn"), C->Runner.Support, 0);
            int Caster = (i == 5 || i == 8) ? 4 : 3;
            TestTrue(FString::Printf(TEXT("room %d projection"), i), C->Bodies[Caster]->Shape.Num() >= 3);
            C->UpdateShapes();
            TestEqual(TEXT("clean cache"), C->Changed, 0);
            C->Illuminate();
            AddInfo(FString::Printf(TEXT("Room %d   clean projection %.4f ms   simulation %.4f ms   field %.4f ms"),
                i, C->ProjectionMs, C->CollisionMs, C->FieldMs));
            if (i == 1)
            {
                C->Bodies[Caster]->AddActorWorldOffset(FVector(0, 0, 10));
                C->UpdateShapes();
                TestEqual(TEXT("single dirty caster"), C->Changed, 1);
                C->Lamp->AddActorWorldOffset(FVector(0, 0, 10));
                C->UpdateShapes();
                TestEqual(TEXT("only three dependent casters"), C->Changed, 3);
                AddInfo(FString::Printf(TEXT("Three casters projection %.4f ms   mesh %.4f ms"),
                    C->ProjectionMs, C->MeshMs));
            }
            C->Runner.Pos = C->Goal;
            C->Runner.Support = 1;
            C->Simulate(.01f);
            TestTrue(TEXT("goal"), i == 8 || C->Active);
        }
        C->Load(1);
        return true;
    }
    AddError(TEXT("Run with -game and the Entry map"));
    return false;
}
#endif
