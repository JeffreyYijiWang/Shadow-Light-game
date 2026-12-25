#pragma once
#include "ShadowGeometry.h"

namespace SM
{
// Irradiance in units of one unobstructed source.
struct FField
{
    int N = 0;
    P Half;
    TArray<float> Light;
    TArray<TPair<P, P>> Contours;
    P Grid(P Q) const
    {
        return (Q / Half + P(1, 1)) * (N * .5) - P(.5, .5);
    }
    P Local(P Q) const
    {
        return ((Q + P(.5, .5)) * (2. / N) - P(1, 1)) * Half;
    }
    void Reset(int Size, P Bounds)
    {
        N = Size;
        Half = Bounds;
        Light.Init(0, N * N);
        Contours.Reset();
    }
    void Splat(P Q, float Value)
    {
        P UV = Grid(Q);
        int X = FMath::RoundToInt(UV.X), Y = FMath::RoundToInt(UV.Y);
        if (X >= 0 && Y >= 0 && X < N && Y < N)
            Light[Y * N + X] += Value;
    }
    template <class F> void Raster(const Poly &Shape, F Apply)
    {
        if (!Shape.Num())
            return;
        Poly UV;
        for (P Q : Shape)
            UV.Add(Grid(Q));
        for (int Y = 0; Y < N; ++Y)
        {
            double Lo = N, Hi = -1;
            P A = UV.Last();
            for (P B : UV)
            {
                if ((A.Y > Y) != (B.Y > Y))
                {
                    double X = A.X + (B.X - A.X) * (Y - A.Y) / (B.Y - A.Y);
                    Lo = FMath::Min(Lo, X);
                    Hi = FMath::Max(Hi, X);
                }
                A = B;
            }
            for (int X = FMath::Max(0, FMath::CeilToInt(Lo)); X <= FMath::Min(N - 1, FMath::FloorToInt(Hi)); ++X)
                Apply(Light[Y * N + X]);
        }
    }
    static int Class(float V0)
    {
        return V0 < .1f ? 0 : V0 < .85f ? 1 : V0 < 1.15f ? 2 : 3;
    }
    void March(float Iso)
    {
        for (int Y = 0; Y < N - 1; ++Y)
            for (int X = 0; X < N - 1; ++X)
            {
                int I = Y * N + X;
                float Z[] = {Light[I], Light[I + 1], Light[I + N + 1], Light[I + N]};
                P Q[] = {P(X, Y), P(X + 1, Y), P(X + 1, Y + 1), P(X, Y + 1)};
                P Hits[4];
                int Count = 0;
                for (int A = 0; A < 4; ++A)
                {
                    int B = (A + 1) % 4;
                    if ((Z[A] < Iso) != (Z[B] < Iso))
                        Hits[Count++] = Local(Q[A] + (Q[B] - Q[A]) * ((Iso - Z[A]) / (Z[B] - Z[A])));
                }
                if (Count == 4 && ((Z[0] + Z[1] + Z[2] + Z[3] < 4 * Iso) != (Z[0] < Iso)))
                    Swap(Hits[1], Hits[3]);
                for (int J = 0; J < Count; J += 2)
                    Contours.Emplace(Hits[J], Hits[J + 1]);
            }
    }
};
} // namespace SM
