#pragma once
#include "CoreMinimal.h"

namespace SM
{
using V = FVector;
using P = FVector2D;
using Poly = TArray<P>;
struct FReceiver
{
    V Origin{0, 0, 0}, Normal{-1, 0, 0}, Right{0, 1, 0}, Up{0, 0, 1};
    P Half{900, 480};
    V World(P Q) const
    {
        return Origin + Right * Q.X + Up * Q.Y;
    }
    P Local(V Q) const
    {
        return P((Q - Origin) | Right, (Q - Origin) | Up);
    }
    Poly Bounds() const
    {
        return {-Half, P(Half.X, -Half.Y), Half, P(-Half.X, Half.Y)};
    }
};
inline double Cross(P A, P B)
{
    return A.X * B.Y - A.Y * B.X;
}
inline double Area(const Poly &A)
{
    double Sum = 0;
    for (int i = 0; i < A.Num(); ++i)
        Sum += Cross(A[i], A[(i + 1) % A.Num()]);
    return Sum * .5;
}
inline bool Inside(const Poly &A, P Q)
{
    for (int i = 0; i < A.Num(); ++i)
        if (Cross(A[(i + 1) % A.Num()] - A[i], Q - A[i]) < -1e-6)
            return false;
    return A.Num() >= 3;
}
inline bool Ray(V O, V D, V Point, V N, V &Hit)
{
    double Den = D | N;
    if (FMath::Abs(Den) < 1e-8)
        return false;
    double T = ((Point - O) | N) / Den;
    Hit = O + D * T;
    return T >= 0 && !Hit.ContainsNaN();
}
Poly Hull(Poly Points);
Poly Clip(Poly Subject, const Poly &Mask);
Poly Project(const TArray<V> &Vertices, V Source, const FReceiver &R, bool Directional = false);
TArray<V> Primitive(V Extent, int Sides = 0);
} // namespace SM
