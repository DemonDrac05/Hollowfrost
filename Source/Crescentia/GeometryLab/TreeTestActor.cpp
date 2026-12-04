#include "TreeTestActor.h"
#include "TreeDeformation.h"
#include "KismetProceduralMeshLibrary.h"
#include "TreeCutMask.h"

ATreeTestActor::ATreeTestActor()
{
	PrimaryActorTick.bCanEverTick = false;
	
	TrunkMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("TrunkMesh"));
	SetRootComponent(TrunkMesh);
}

void ATreeTestActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	
	if (SourceMesh) BuildFromStaticMesh();
	else BuildCyclinderData();
	
	TreeDeformation::Apply(BaseVertices, Cuts,DeformedVertices);
	TreeDeformation::ComputePushDepth(BaseVertices, DeformedVertices, PushDepthCm);
	
	BuildVertexColor();
	
	if (CutMaterial) TrunkMesh->SetMaterial(0, CutMaterial);
	
	TreeDeformation::RecalculateNormals(DeformedVertices,Triangles,Normals);
	
	UploadMesh();
}

void ATreeTestActor::BuildVertexColor()
{
	Colors.Init(FColor(0, 0, 0, 0), BaseVertices.Num());
	
	if (PushDepthCm.Num() != Colors.Num()) return;
	
	for (int32 k = 0; k < Colors.Num(); k++) Colors[k].A = TreeCutMask::EncodeDepth(PushDepthCm[k]); 
	
	float MaxPushDepthCm = 0.f;
	for (const float& Depth : PushDepthCm) if (MaxPushDepthCm < Depth) MaxPushDepthCm = Depth;
	
	UE_LOG(LogTemp, Log, TEXT("Largest push depth:   %f"), MaxPushDepthCm);
}

void ATreeTestActor::BuildFromStaticMesh()
{
	BaseVertices.Reset();
	DeformedVertices.Reset();
	
	Triangles.Reset();
	Tangents.Reset();
	Normals.Reset();
	UVs.Reset();
	
	UKismetProceduralMeshLibrary::GetSectionFromStaticMesh(
		SourceMesh,
		0,
		SourceSection,
		BaseVertices,
		Triangles,
		Normals,
		UVs,
		Tangents);
	
	if (BaseVertices.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("Cannot extract vertices from source mesh"));
		return;
	}
	
	FBox Bounds(BaseVertices);
	
	UE_LOG(LogTemp, Log, TEXT("Vertices:   %d"), BaseVertices.Num());
	UE_LOG(LogTemp, Log, TEXT("Triangles:  %d"), Triangles.Num() / 3);
	UE_LOG(LogTemp, Log, TEXT("Bounds[Min]:  %s - Bounds[Max]: %s"), *Bounds.Min.ToString(), *Bounds.Max.ToString());
	UE_LOG(LogTemp, Log, TEXT("Bounds[Center.X]:  %f - Bounds[Center.Y]: %f"), Bounds.GetCenter().X, Bounds.GetCenter().Y);
	
	const double CutZ = Cuts.Num() > 0 ? Cuts[0].LocalPoint.Z : 150.f;
	
	FBox Band(ForceInit);
	for(const FVector& V: BaseVertices) if (FMath::Abs(V.Z - CutZ) <= 50.f) Band += V;
	
	if (Band.IsValid != 0)
	{
		UE_LOG(LogTemp, Log, TEXT("Band[Center.X]:  %f - Band[Center.Y]: %f"), Band.GetCenter().X, Band.GetCenter().Y);
		UE_LOG(LogTemp, Log, TEXT("Average trunk radius: %f"), (Band.GetSize().X + Band.GetSize().Y) / 4);
	}
	
	DeformedVertices = BaseVertices;
	
	TrunkMesh->SetMaterial( 0, SourceMesh->GetMaterial(SourceSection));
}

void ATreeTestActor::BuildCyclinderData()
{
	BaseVertices.Reset();
	DeformedVertices.Reset();
	
	Triangles.Reset();
	Tangents.Reset();
	Normals.Reset();
	UVs.Reset();
	
	const int32 N = NumSegments;
	const int32 M = NumRings;
	const int32 Stride = N + 1;

	for (int32 j  = 0; j < M; ++j)
	{
		const float z = TrunkHeight * (static_cast<float>(j) / static_cast<float>(M - 1));
		
		for (int32 i = 0; i <= N; ++i)
		{
			const float Angle = (2 * UE_PI * i) / N;
			const float c = cos(Angle);
			const float s = sin(Angle);
			
			BaseVertices.Add(FVector(TrunkRadius * c, TrunkRadius * s, z));
			
			Normals.Add(FVector(c, s, 0.f));
			UVs.Add(FVector2D(static_cast<float>(i) / N, static_cast<float>(j) / (M - 1)));
		}
	}
	
	for (int32 j  = 0; j < M - 1; ++j)
	{
		for (int32 i = 0; i < N; ++i)
		{
			const int32 A = j * Stride + i;
			const int32 B = A + 1;
			const int32 C = A + Stride;
			const int32 D = C + 1;
			
			Triangles.Add(A); Triangles.Add(C); Triangles.Add(B);
			Triangles.Add(B); Triangles.Add(C); Triangles.Add(D);
		}
	}
	
	DeformedVertices = BaseVertices;
}

void ATreeTestActor::UploadMesh()
{
	TrunkMesh->CreateMeshSection(
		0,
		DeformedVertices,
		Triangles,
		Normals,
		UVs,
		Colors,
		Tangents,
		false);
}
