#pragma once
#include "ShadowGeometry.h"
namespace SM
{
inline bool Refract(V I, V N, double Eta, V &T)
{
    double C = -(N | I), K = 1 - Eta * Eta * (1 - C * C);
    if (C < 0 || K < 0)
        return false;
    T = I * Eta + N * (Eta * C - sqrt(K));
    return !T.ContainsNaN();
}
struct FGlassRay
{
    V Entry, Exit, Hit;
    double Energy = 0;
};
struct FSlab
{
    FReceiver Face;
    double Thickness, Index, Absorption, Transmission;
    bool Trace(V L, V Entry, const FReceiver &Target, FGlassRay &Out) const
    {
        V N = Face.Normal;
        if (((L - Face.Origin) | N) < 0)
            N = -N;
        V D = Entry - L, InsideRay, ExitRay;
        double Len = sqrt(D | D);
        if (Len < 1e-7 || Index <= 0 || !Refract(D * (1 / Len), N, 1 / Index, InsideRay))
            return false;
        double Cos = -(InsideRay | N);
        if (Cos <= 1e-7 || !Refract(InsideRay, N, Index, ExitRay))
            return false;
        double Distance = Thickness / Cos;
        Out.Entry = Entry;
        Out.Exit = Entry + InsideRay * Distance;
        auto Valid = [&](V Q) {
            P UV = Face.Local(Q);
            return FMath::Abs(UV.X) <= Face.Half.X + 1e-6 && FMath::Abs(UV.Y) <= Face.Half.Y + 1e-6;
        };
        Out.Energy = Transmission * exp(-Distance * Absorption);
        return Valid(Entry) && Valid(Out.Exit) && Ray(Out.Exit, ExitRay, Target.Origin, Target.Normal, Out.Hit);
    }
    Poly Footprint(V L, const FReceiver &Target, double Threshold, TArray<FGlassRay> &Rays) const
    {
        Rays.Reset();
        Poly Samples;
        V N = Face.Normal;
        if (((L - Face.Origin) | N) < 0)
            N = -N;
        for (int i = -24; i <= 24; ++i)
            for (int j = -12; j <= 12; ++j)
            {
                P UV(Face.Half.X * i / 24., Face.Half.Y * j / 12.);
                FGlassRay G;
                if (Trace(L, Face.World(UV) + N * (Thickness * .5), Target, G))
                {
                    if (G.Energy < Threshold)
                        Samples.Add(Target.Local(G.Hit));
                    Rays.Add(G);
                }
            }
        return Clip(Hull(MoveTemp(Samples)), Target.Bounds());
    }
};
inline V Reflect(V L, V M, V Normal)
{
    return L - Normal * (2 * ((L - M) | Normal));
}
struct FMirrorPath
{
    V Light, Virtual;
    Poly Window;
    FReceiver Face;
    FMirrorPath(V L, FReceiver Mirror, const FReceiver &Target)
        : Light(L), Virtual(Reflect(L, Mirror.Origin, Mirror.Normal)), Face(Mirror)
    {
        if (((L - Face.Origin) | Face.Normal) <= 0)
            return;
        TArray<V> Corners;
        for (P Q : Face.Bounds())
            Corners.Add(Face.World(Q));
        Window = Project(Corners, Virtual, Target);
    }
    bool Bounce(V End, V &Point) const
    {
        return ((End - Face.Origin) | Face.Normal) > 0 &&
               Ray(Virtual, End - Virtual, Face.Origin, Face.Normal, Point) &&
               Inside(Face.Bounds(), Face.Local(Point));
    }
    Poly Silhouette(const TArray<V> &Vertices, const FReceiver &Target) const
    {
        TArray<V> Front;
        for (int i = 0; i < Vertices.Num(); ++i)
        {
            double D = (Vertices[i] - Face.Origin) | Face.Normal;
            if (D >= 0)
                Front.Add(Vertices[i]);
            for (int j = 0; j < i; ++j)
            {
                double E = (Vertices[j] - Face.Origin) | Face.Normal;
                if (D * E < 0)
                    Front.Add(Vertices[i] + (Vertices[j] - Vertices[i]) * (D / (D - E)));
            }
        }
        return Clip(Project(Front, Virtual, Target), Window);
    }
};
} // namespace SM
