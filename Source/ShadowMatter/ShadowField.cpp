#include "ShadowGame.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
using namespace SM;

void APhysicalPlayerController::Illuminate()
{
    TRACE_CPUPROFILER_EVENT_SCOPE(ShadowIllumination);
    double Start = FPlatformTime::Seconds();
    if (Resolution != 256 && Resolution != 512)
        Resolution = 128;
    Field.Reset(Resolution, Wall.Half);
    // The reflection room masks the direct source. Sandbox adds both paths.
    if (Level != 5)
    {
        Field.Raster(Wall.Bounds(), [](float &I) { I = 1; });
        for (auto B : Bodies)
            if (B->Kind == EBodyKind::Block)
                Field.Raster(Project(B->Vertices,
                                     Lamp->Directional ? Lamp->GetActorForwardVector() : Lamp->GetActorLocation(),
                                     Wall, Lamp->Directional),
                             [](float &I) { I = 0; });
    }
    if (Path.IsSet())
    {
        Field.Raster(Path->Window, [](float &I) { I += 1; });
        // Project incoming occlusion to the mirror before mapping back to the wall.
        TArray<Poly> Masks;
        for (auto B : Bodies)
            if (B->Kind == EBodyKind::Block)
            {
                auto In = Project(B->Vertices, Path->Light, Path->Face);
                TArray<V> Points;
                for (P Q : In)
                    Points.Add(Path->Face.World(Q));
                Masks.Add(Project(Points, Path->Virtual, Wall));
                Masks.Add(B->Shape);
            }
        TArray<uint8> Removed;
        Removed.Init(0, Resolution * Resolution);
        for (const auto &Mask : Masks)
            Field.Raster(Mask, [&](float &I) {
                auto &Seen = Removed[&I - Field.Light.GetData()];
                if (!Seen)
                    I = FMath::Max(0.f, I - 1);
                Seen = 1;
            });
    }
    for (auto B : Bodies)
        if (B->Glass())
        {
            double Energy = 0;
            for (const auto &G : B->Paths)
                Energy += G.Energy;
            if (B->Paths.Num())
                Energy /= B->Paths.Num();
            Field.Raster(B->Shape, [&](float &I) { I *= float(Energy); });
            if (Caustics)
                for (const auto &G : B->Paths)
                    Field.Splat(Wall.Local(G.Hit), float(G.Energy * .7));
        }
    Field.March(ShadowThreshold);
    FieldMs = (FPlatformTime::Seconds() - Start) * 1000;
}
