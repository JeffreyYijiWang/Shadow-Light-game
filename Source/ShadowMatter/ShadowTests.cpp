#include "ShadowGeometry.h"
#include "ShadowMovement.h"
#include "ShadowOptics.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowMathTest, "ShadowMatter.Geometry",
                                 EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowMathTest::RunTest(const FString &)
{
    using namespace SM;
    FReceiver R;
    FReceiver Mirror;
    Mirror.Origin = {-8, 0, 0};
    Mirror.Normal = {1, 0, 0};
    Mirror.Half = {1, 1};
    FMirrorPath Path({-6, 0, 0}, Mirror, R);
    V Bounce;
    TestTrue(TEXT("virtual"), Path.Virtual.Equals(V(-10, 0, 0)));
    TestTrue(TEXT("aperture"), Path.Bounce({0, 4, 0}, Bounce) && Bounce.Equals(V(-8, .8, 0)));
    TestFalse(TEXT("finite"), Path.Bounce({0, 6, 0}, Bounce));
    V T;
    TestTrue(TEXT("Snell"), Refract({.8, .6, 0}, {-1, 0, 0}, 1 / 1.5, T) && FMath::IsNearlyEqual(T.Y, .4));
    TestFalse(TEXT("TIR"), Refract({.6, .8, 0}, {-1, 0, 0}, 1.5, T));
    FSlab Slab{Mirror, 1, 1.5, .01, .8};
    FGlassRay G;
    TestTrue(TEXT("slab"), Slab.Trace({-12, 0, 0}, {-8.5, .5, 0}, R, G) && G.Hit.Y < 12. / 7 && G.Energy < .8);
    V L(-10, 0, 0), Hit;
    TestTrue(TEXT("ray"), Ray(L, V(1, 1, 0), R.Origin, R.Normal, Hit) && Hit.Equals(V(0, 10, 0)));
    TestFalse(TEXT("parallel"), Ray(L, V(1e-12, 1, 0), R.Origin, R.Normal, Hit));
    TestTrue(TEXT("roundtrip"), R.Local(R.World(P(9, -2))).Equals(P(9, -2)));
    Poly Square = Hull({{1, 1}, {0, 0}, {1, 1}, {1, 0}, {0, 1}, {.5, .5}});
    TestEqual(TEXT("hull"), Square.Num(), 4);
    TestTrue(TEXT("clip"), FMath::IsNearlyEqual(Area(Clip(Square, {{.5, 0}, {2, 0}, {2, 1}, {.5, 1}})), .5));
    TestTrue(TEXT("degenerate"), Hull({{0, 0}, {1, 1}, {2, 2}}).IsEmpty());
    auto Box = Primitive({1, 1, 1});
    TestTrue(TEXT("receiver cut"), !Project(Box, L, R).IsEmpty());
    for (V &Q : Box)
        Q.X -= 5;
    TestTrue(TEXT("perspective"), FMath::IsNearlyEqual(Area(Project(Box, L, R)), 25.));
    TestTrue(TEXT("directional"), FMath::IsNearlyEqual(Area(Project(Box, V::ForwardVector, R, true)), 4.));
    for (V &Q : Box)
        Q.X -= 5;
    TestTrue(TEXT("light cut"), FMath::IsNearlyEqual(Area(Project(Box, L, R)), Area(R.Bounds()), .001));
    for (V &Q : Box)
        Q.X -= 3;
    TestTrue(TEXT("behind"), Project(Box, L, R).IsEmpty());
    Box[0].X = std::numeric_limits<double>::quiet_NaN();
    TestTrue(TEXT("invalid"), Project(Box, L, R).IsEmpty());
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowPhysicsTest, "ShadowMatter.Movement",
                                 EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowPhysicsTest::RunTest(const FString &)
{
    using namespace SM;
    FRunner R;
    R.Pos = {0, 1};
    R.Speed = {0, -300};
    TArray<FPlatform> A = {{1, {{-50, -20}, {50, -20}, {50, 0}, {-50, 0}}}};
    R.Step(.01, 0, false, A);
    TestEqual(TEXT("ground"), R.Support, 1);
    A[0].Delta = {5, 15};
    for (P &Q : A[0].Shape)
        Q = Q + A[0].Delta;
    R.Step(.01, 0, false, A);
    TestTrue(TEXT("ride"), R.Pos.Equals(P(5, 15)));
    A.Reset();
    R.Step(.01, 0, false, A);
    TestTrue(TEXT("removed"), R.Support < 0 && R.Pos.Y < 15);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowRoutes, "ShadowMatter.Routes",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowRoutes::RunTest(const FString &)
{
    using namespace SM;
    FReceiver Wall;
    auto Box = [&](V Center, V Size) {
        auto Vertices = Primitive(Size);
        for (auto &Q : Vertices) Q += Center;
        return Project(Vertices, {-600,0,0}, Wall);
    };
    auto Deck = [](double X,double Y) {
        return Poly{{X-145,Y-40},{X+145,Y-40},{X+145,Y},{X-145,Y}};
    };
    auto Glass = [&](V Center,double Width,double Height,double Thickness,double Index) {
        FReceiver Face;
        Face.Origin=Center;
        Face.Half={Width,Height};
        FSlab Slab{Face,Thickness,Index,.006,.7};
        TArray<FGlassRay> Rays;
        return Slab.Footprint({-600,0,0},Wall,.85,Rays);
    };
    auto Trial = [&](int Room,TArray<Poly> Shapes,double Goal,TArray<double> Jumps) {
        TArray<FPlatform> Platforms={{0,Deck(-750,-310)},{1,Deck(750,Goal)}};
        for (const auto &Shape:Shapes) Platforms.Add(FPlatform{Platforms.Num(),Shape});
        FRunner Runner;
        Runner.Pos={-760,-310};
        int Jump=0, Ride=0;
        for (int Tick=0;Tick<1300;++Tick)
        {
            bool Riding=Room==3 && Runner.Support==2 && Ride<300;
            if (Riding)
            {
                auto &Lift=Platforms[2];
                Lift.Delta={3,1.6};
                for (auto &Q:Lift.Shape) Q+=Lift.Delta;
                ++Ride;
            }
            else Platforms[2].Delta={0,0};
            if (!Riding && Jump<Jumps.Num() && Runner.Pos.X>=Jumps[Jump] && Runner.Support>=0)
            {
                Runner.Buffer=.12;
                ++Jump;
            }
            Runner.Step(1./120,Riding?0:1,true,Platforms);
            if (Runner.Pos.Y < -480) break;
            if (Runner.Pos.X>=720 && Runner.Support==1) return true;
        }
        return false;
    };
    TestTrue(TEXT("staircase"),Trial(1,{Box({-240,-195,-160},{20,62,35}),Box({-240,0,-90},{20,62,35}),
        Box({-240,195,-30},{20,62,35})},100,{-627,-245,80,410}));
    TestTrue(TEXT("bridge"),Trial(2,{Box({-300,0,-135},{16,235,18})},-150,{-625,440}));
    TestTrue(TEXT("elevator"),Trial(3,{Box({-300,-240,-160},{15,55,24})},305,{-710,400}));
    TestTrue(TEXT("scale"),Trial(4,{Box({-454,0,-70},{12,94,14})},-150,{-625,340}));
    FReceiver Face{{-550,0,-62},{1,0,0},{0,1,0},{0,0,1},{175,95}};
    FMirrorPath Path({-340,0,0},Face,Wall);
    auto Block=Primitive({14,338,25});
    for (auto &Q:Block) Q+=V(-145,0,-208);
    TestTrue(TEXT("reflection"),Trial(5,{Path.Silhouette(Block,Wall)},-150,{-625,390}));
    TestTrue(TEXT("transmission"),Trial(6,{Glass({-250,-147,-175},94,32,12,1),
        Glass({-265,145,-144},90,28,16,1)},-150,{-625,-130,380}));
    TestTrue(TEXT("refraction"),Trial(7,{Glass({-310,0,-175},250,65,80,1.52)},-150,{-625,390}));
    return true;
}
#endif
