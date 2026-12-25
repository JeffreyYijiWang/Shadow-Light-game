#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "ShadowGeometry.h"
#include "ShadowMovement.h"
#include "ShadowOptics.h"
#include "ShadowField.h"
#include "ShadowGame.generated.h"

UENUM()
enum class EBodyKind : uint8
{
    Block,
    Lamp,
    Mirror,
    Glass,
    Filter,
    Slab,
    Deck
};

UCLASS()
class AShadowBody : public AActor
{
    GENERATED_BODY()
  public:
    AShadowBody();
    UPROPERTY(VisibleAnywhere) TObjectPtr<class UBoxComponent> Box;
    UPROPERTY(EditAnywhere) EBodyKind Kind = EBodyKind::Block;
    UPROPERTY(EditAnywhere) FVector Extent { 30, 55, 35 };
    UPROPERTY(EditAnywhere) int32 Sides = 0;
    UPROPERTY(EditAnywhere) bool Movable = true;
    UPROPERTY(EditAnywhere) bool Directional = false;
    UPROPERTY(EditAnywhere) float RefractiveIndex = 1.52f;
    UPROPERTY(EditAnywhere) float Absorption = .006f;
    UPROPERTY(EditAnywhere) FLinearColor Transmission = FLinearColor(.55f, .85f, .64f);
    TArray<SM::FGlassRay> Paths;
    uint32 MaterialHash = 0;
    bool Glass() const
    {
        return Kind == EBodyKind::Slab || Kind == EBodyKind::Glass || Kind == EBodyKind::Filter;
    }
    bool ChangedProperties();
    FTransform Initial, Last;
    TArray<FVector> Local, Vertices;
    SM::Poly Shape;
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Ink;
    void Render(const SM::FReceiver &R);
    bool Dirty = true;
    void Refresh();
};

UCLASS()
class AShadowGameMode : public AGameModeBase
{
    GENERATED_BODY()
  public:
    AShadowGameMode();
};

UCLASS()
class AShadowDebugManager : public AHUD
{
    GENERATED_BODY()
  public:
    virtual void DrawHUD() override;
};

UCLASS()
class APhysicalPlayerController : public APlayerController
{
    GENERATED_BODY()
  public:
    virtual void BeginPlay() override;
    virtual void PlayerTick(float Dt) override;
    UPROPERTY(EditAnywhere) float RotationRate = 75;
    UPROPERTY(EditAnywhere) float DepthStep = 24;
    UPROPERTY(EditAnywhere) float Snap = 0;
    UPROPERTY(EditAnywhere) FVector Range { 700, 810, 420 };
    UPROPERTY(EditAnywhere) float ViewDistance = 1800;
    UPROPERTY(EditAnywhere) int32 StartLevel = 1;
    UPROPERTY() TArray<TObjectPtr<AShadowBody>> Bodies;
    UPROPERTY() TObjectPtr<AShadowBody> Selected;
    UPROPERTY() TObjectPtr<AShadowBody> Lamp;
    UPROPERTY() TObjectPtr<AShadowBody> Mirror;
    TOptional<SM::FMirrorPath> Path;
    SM::FReceiver Wall;
    FVector Offset = FVector::ZeroVector, Axis = FVector::ForwardVector;
    FVector2D Cursor{0, 0};
    bool Drag = false, Pad = false, Solo = false, Help = true, Debug = false, Edges = false, Rays = false,
         Stats = false, Classes = false;
    int Level = 1, Changed = 0;
    double ProjectionMs = 0;
    AShadowBody *Add(EBodyKind Kind, FVector Pos, FVector E, bool Movable = true,
                     FRotator Rot = FRotator::ZeroRotator, int Sides = 0);
    void Load(int Index);
    void Controls(float Dt);
    void UpdateShapes();
    UPROPERTY(EditAnywhere) float Gravity = 1800;
    UPROPERTY(EditAnywhere) float SpeedLimit = 380;
    UPROPERTY(EditAnywhere) float Acceleration = 2400;
    UPROPERTY(EditAnywhere) float JumpHeight = 150;
    UPROPERTY(EditAnywhere) float ShadowThreshold = .85f;
    UPROPERTY(EditAnywhere) int32 Resolution = 128;
    UPROPERTY(EditAnywhere) bool Caustics = false;
    SM::FField Field;
    double FieldMs = 0;
    void Illuminate();
    UPROPERTY(EditAnywhere) float PhysicsStep = .00833333f;
    SM::FRunner Runner;
    TArray<SM::FPlatform> Platforms;
    SM::P Goal, Spawn;
    bool Active = false;
    double MeshMs = 0, CollisionMs = 0, FrameMs = 0;
    void Simulate(float Dt);
};
