#pragma once
#include "ShadowGeometry.h"
namespace SM
{
struct FPlatform
{
    int Id;
    Poly Shape;
    P Delta{0, 0};
};
struct FRunner
{
    P Pos{-760, -300}, Speed{0, 0};
    int Support = -1;
    double Buffer = 0, Grace = 0, Drop = 0;
    static bool Covered(P Q, const TArray<FPlatform> &Platforms, int Id)
    {
        Q.Y += .001;
        for (const auto &B : Platforms)
            if (B.Id != Id && Inside(B.Shape, Q))
                return true;
        return false;
    }
    void Step(double Dt, double Input, bool Held, const TArray<FPlatform> &Platforms, double MaxSpeed = 380,
              double Accel = 2400, double Gravity = 1800, double Height = 150)
    {
        if (Support >= 0)
            Grace = .1;
        if (Buffer > 0 && Grace > 0 && Drop <= 0)
        {
            Speed.Y = sqrt(2 * Gravity * Height);
            Support = -1;
            Buffer = Grace = 0;
        }
        Buffer -= Dt;
        Grace -= Dt;
        Drop -= Dt;
        Speed.X += FMath::Clamp(Input * MaxSpeed - Speed.X, -Accel * Dt, Accel * Dt);
        Speed.Y -= Gravity * Dt * (Speed.Y > 0 && !Held ? 2.6 : 1.);
        P Next = Pos + Speed * Dt;
        for (const auto &B : Platforms)
            if (B.Id == Support)
                Next = Next + B.Delta;
        Next.X = FMath::Clamp(Next.X, -888., 888.);
        int Ground = -1;
        double Best = -1e9;
        if (Drop <= 0)
            for (const auto &B : Platforms)
            {
                P From = Pos + B.Delta;
                for (int i = 0; i < B.Shape.Num(); ++i)
                {
                    P A = B.Shape[i], D = B.Shape[(i + 1) % B.Shape.Num()] - A;
                    if (D.X >= -1e-6 || FMath::Abs(D.Y) > 2 * (-D.X))
                        continue;
                    auto Surface = [&](double X) { return A.Y + (X - A.X) * D.Y / D.X; };
                    double Before = From.Y - Surface(From.X), After = Next.Y - Surface(Next.X);
                    double Y = Surface(Next.X);
                    if (Next.X < A.X + D.X - .001 || Next.X > A.X + .001 || Y <= Best)
                        continue;
                    bool Follow = Support >= 0 && FMath::Abs(Y - From.Y) <= 2 * FMath::Abs(Next.X - From.X) + .5;
                    if (!Follow)
                    {
                        if (Before < -.01 || After > 0 || Before <= After)
                            continue;
                        double X = From.X + (Next.X - From.X) * Before / (Before - After);
                        if (X < A.X + D.X - .001 || X > A.X + .001)
                            continue;
                    }
                    if (Covered({Next.X, Y}, Platforms, B.Id))
                        continue;
                    Ground = B.Id;
                    Best = Y;
                }
            }
        if (Ground >= 0)
        {
            Next.Y = Best;
            Speed.Y = 0;
        }
        Pos = Next;
        Support = Ground;
    }
};
} // namespace SM
