#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProceduralMeshComponent.h"

#include "TreeCutRecord.h"

#include "TreeTestActor.generated.h"

UCLASS()
class CRESCENTIA_API ATreeTestActor : public AActor
{
	GENERATED_BODY()
	
public:
	ATreeTestActor();
	
	virtual void OnConstruction(const FTransform& Transform) override;
	
	UPROPERTY(EditAnywhere, Category = "Trunk")
	float TrunkRadius = 30.0f;
	
	UPROPERTY(EditAnywhere, Category = "Trunk")
	float TrunkHeight = 300.f;
	
	UPROPERTY(EditAnywhere, Category = "Trunk", meta = (ClampMin = "3"))
	int32 NumSegments = 48;
	
	UPROPERTY(EditAnywhere, Category = "Trunk", meta = (ClampMin = "2"))
	int32 NumRings = 32;
	
	UPROPERTY(EditAnywhere, Category = "Source")
	TObjectPtr<UStaticMesh> SourceMesh;
	
	UPROPERTY(EditAnywhere, Category = "Source", meta = (ClampMin = "0"))
	int32 SourceSection = 0;
	
	UPROPERTY(EditAnywhere, Category = "Cut Visual")
	TObjectPtr<UMaterialInterface> CutMaterial;
	
private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UProceduralMeshComponent> TrunkMesh;
	
	UPROPERTY(EditAnywhere, Category = "Cuts")
	TArray<FTreeCutRecord> Cuts;
	
	TArray<FVector> BaseVertices;
	TArray<FVector> DeformedVertices;
	
	TArray<int32>			 Triangles;
	TArray<FVector>			 Normals;
	TArray<FVector2D>		 UVs;
	TArray<FProcMeshTangent> Tangents;
	
	TArray<float> PushDepthCm;
	TArray<FColor> Colors;
	void BuildVertexColor();
	
	void BuildFromStaticMesh();
	void BuildCyclinderData();
	void UploadMesh();
};
