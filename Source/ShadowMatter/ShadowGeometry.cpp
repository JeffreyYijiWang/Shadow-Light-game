#include "ShadowGeometry.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

namespace SM
{
Poly Hull(Poly A)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(ShadowHull);
    A.RemoveAll([](P Q) { return Q.ContainsNaN(); });
    A.Sort([](P L, P R) { return L.X == R.X ? L.Y < R.Y : L.X < R.X; });
    Poly Out;
    for (int Pass = 0; Pass < 2; ++Pass)
    {
        int Base = Out.Num();
        for (int j = 0; j < A.Num(); ++j)
        {
            P Q = A[Pass ? A.Num() - 1 - j : j];
            if (Out.Num() > Base && Out.Last().Equals(Q, 1e-6))
                continue;
            while (Out.Num() >= Base + 2 && Cross(Out.Last() - Out.Last(1), Q - Out.Last()) <= 1e-7)
                Out.Pop();
            Out.Add(Q);
        }
        if (Out.Num() > Base)
            Out.Pop();
    }
    if (Area(Out) < 1e-4)
        Out.Reset();
    return Out;
}

Poly Clip(Poly A, const Poly &B)
{
    if (B.Num() < 3)
        return {};
    Poly Out;
    for (int i = 0; i < B.Num() && A.Num(); ++i)
    {
        P Edge = B[(i + 1) % B.Num()] - B[i], Prev = A.Last();
        double D = Cross(Edge, Prev - B[i]);
        Out.Reset();
        for (P Q : A)
        {
            double E = Cross(Edge, Q - B[i]);
            if ((D < 0) != (E < 0))
                Out.Add(Prev + (Q - Prev) * (D / (D - E)));
            if (E >= 0)
                Out.Add(Q);
            D = E;
            Prev = Q;
        }
        Swap(A, Out);
    }
    return Hull(MoveTemp(A));
}

Poly Project(const TArray<V> &A, V L, const FReceiver &R, bool Directional)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(ShadowProjection);
    double H = (L - R.Origin) | R.Normal;
    if (L.ContainsNaN() || (Directional ? (L | R.Normal) >= -1e-8 : H <= .001))
        return {};
    Poly Points;
    auto Add = [&](V Q) {
        V Hit;
        if (Ray(Q, Directional ? L : Q - L, R.Origin, R.Normal, Hit))
            Points.Add(R.Local(Hit));
    };
    // Every true convex edge is included. Extra chord cuts lie inside the section.
    for (int i = 0; i < A.Num(); ++i)
    {
        if (A[i].ContainsNaN())
            return {};
        double D = (A[i] - R.Origin) | R.Normal;
        if (D >= 0 && (Directional || D <= H - .001))
            Add(A[i]);
        for (int j = 0; j < i; ++j)
        {
            double E = (A[j] - R.Origin) | R.Normal;
            for (double Cut : {0., H - .001})
            {
                if (Directional && Cut != 0)
                    continue;
                if ((D < Cut && E > Cut) || (E < Cut && D > Cut))
                    Add(A[i] + (A[j] - A[i]) * ((Cut - D) / (E - D)));
            }
        }
    }
    return Clip(Hull(MoveTemp(Points)), R.Bounds());
}

TArray<V> Primitive(V E, int Sides)
{
    TArray<V> A;
    for (double Z : {-E.Z, E.Z})
    {
        if (Sides < 3)
            A.Append({V(-E.X, -E.Y, Z), V(E.X, -E.Y, Z), V(E.X, E.Y, Z), V(-E.X, E.Y, Z)});
        else
            for (int i = 0; i < Sides; ++i)
            {
                double T = 2 * UE_DOUBLE_PI * i / Sides;
                A.Add(V(E.X * cos(T), E.Y * sin(T), Z));
            }
    }
    return A;
}
} // namespace SM
