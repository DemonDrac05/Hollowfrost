#include "Misc/AutomationTest.h"
#include "GeometryLab/TreeCutMask.h"
#include "GeometryLab/TreeDeformation.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GeometryLabTest
{
	constexpr int32  NumSegments = 96, NumRings = 100;
	constexpr double Radius = 30.0, Height = 300.0;
	constexpr int32  VertexI = 3;
	constexpr int32  VertexJ = 51;
	constexpr int32  GoldenIndex = VertexJ * (NumSegments + 1) + VertexI;
	constexpr double Tolerance = 0.001;
	
	static double PushOf(const FVector& Before, const FVector& After)
	{
		return Before.Size2D() - After.Size2D();
	}
	
	static FVector MakeGoldenVertex()
	{
		constexpr double Angle = FMath::DegreesToRadians(360.0 * VertexI / NumSegments);
		constexpr double Z = Height * VertexJ / (NumRings - 1);
		return  FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, Z);
	}
	
	static TArray<FVector> MakeCylinder()
	{
		TArray<FVector> Base;
		
		for (int32 j  = 0; j < NumRings; ++j)
		{
			const float z = Height * (static_cast<float>(j) / static_cast<float>(NumRings - 1));
		
			for (int32 i = 0; i <= NumSegments; ++i)
			{
				const float Angle = (2 * UE_PI * i) / NumSegments;
				const float c = cos(Angle);
				const float s = sin(Angle);
			
				Base.Add(FVector(Radius * c, Radius * s, z));
			}
		}
		
		return Base;
	}
}
	
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTreeApplyGoldenTest,
	"Crescentia.GeometryLab.Apply.Golden",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTreeApplyGoldenTest::RunTest(const FString& Parameters)
{
	TArray<FVector>		   Base;
	TArray<FTreeCutRecord> Cuts;
	TArray<FVector>		   Out;
	
	Base.Add(GeometryLabTest::MakeGoldenVertex());
	
	FTreeCutRecord Cut; Cut.Flatness = 3.0; Cut.RimPower = 1.0; Cuts.Add(Cut);
	
	TreeDeformation::Apply(Base, Cuts, Out);
	TestEqual(TEXT("Flatness 3, RimPower 1"), 
			  GeometryLabTest::PushOf(Base[0], Out[0]), 
			  3.4407, 
			  GeometryLabTest::Tolerance);
		
	// Same vertex, Flatness 2, RimPower 2	=> expected: 2.1352
	Cuts[0].Flatness = 2; Cuts[0].RimPower = 2;
	
	TreeDeformation::Apply(Base, Cuts, Out);
	TestEqual(TEXT("Flatness 2, RimPower 2"), 
			  GeometryLabTest::PushOf(Base[0], Out[0]), 
			  2.1352, 
			  GeometryLabTest::Tolerance);
	
	// Same vertex, (2,2), Irregularity 0	=> expected: 1.9336
	Cuts[0].Irregularity = 0;
	
	TreeDeformation::Apply(Base, Cuts, Out);
	TestEqual(TEXT("Flatness 2, RimPower 2, Irregularity 0"), 
			  GeometryLabTest::PushOf(Base[0], Out[0]), 
			  1.9336, 
			  GeometryLabTest::Tolerance);
	
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTreeApplyPropertiesTest,
	"Crescentia.GeometryLab.Apply.Properties",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTreeApplyPropertiesTest::RunTest(const FString& Parameters)
{
	TArray<FVector>		   Base;
	TArray<FTreeCutRecord> Cuts;
	TArray<FVector>		   Out;
	
	// TEST CASE 3: Empty cuts array =====> Expected: Out matches Base
	Base.Add(GeometryLabTest::MakeGoldenVertex());
	
	TreeDeformation::Apply(Base, Cuts, Out);
	TestEqual(TEXT("No cuts found"), Out, Base);
	
	// TEST CASE 4: Local point on Z =====> Expected: No modification on vertices
	FTreeCutRecord Cut; Cut.LocalPoint = FVector(0,0,150); Cuts.Add(Cut);
	
	TreeDeformation::Apply(Base, Cuts, Out);
	TestEqual(TEXT("Cut on axis is ignored"), Out, Base);
	
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTreePushDepthTest,
	"Crescentia.GeometryLab.PushDepth",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTreePushDepthTest::RunTest(const FString& Parameters)
{
	// Case 1: No cuts -> every depth is 0
	TArray<FVector> Base;
	TArray<FVector> Deformed;
	TArray<float>	Depths;
	
	Base = GeometryLabTest::MakeCylinder();
	TreeDeformation::Apply(Base, {}, Deformed);
	TreeDeformation::ComputePushDepth(Base, Deformed, Depths);
	
	int32 DepthFound = 0;
	for (const float& Depth : Depths) if (Depth != 0) DepthFound++;
	
	TestEqual(TEXT("One depth per vertex"), Depths.Num(), Base.Num());
	TestEqual(TEXT("No cuts -> no non-zero depth"), DepthFound, 0);
	
	// Case 2: One default cut on the 96x100 cylinder -> depth at vertex 4950 ~= 2.1352 (tol 1e-3)
	TArray<FTreeCutRecord> Cuts; const FTreeCutRecord NewCut; Cuts.Add(NewCut);
	TreeDeformation::Apply(Base, Cuts, Deformed);
	TreeDeformation::ComputePushDepth(Base, Deformed, Depths);

	if (!TestTrue(TEXT("Golden vertex exists"), Depths.IsValidIndex(GeometryLabTest::GoldenIndex))) return false;

	TestEqual(TEXT("With default cut, depth at golden vertex (4950) ~= 2.1352"),
					static_cast<double>(Depths[GeometryLabTest::GoldenIndex]),
					2.1352,
					GeometryLabTest::Tolerance);
	
	// Case 3: size differ
	Deformed.Add(FVector(0,0,0));
	TreeDeformation::ComputePushDepth(Base, Deformed, Depths);
	TestEqual(TEXT("Sizes differ -> no depths"), Depths.Num(), 0);
	
	// Case 4: pushed outward
	Base.Reset();
	Deformed.Reset();
	Depths.Reset();
	
	Base.Add({30,0,0});
	Deformed.Add({31,0,0});
	TreeDeformation::ComputePushDepth(Base, Deformed, Depths);

	if (!TestEqual(TEXT("One depth for one vertex"), Depths.Num(), 1)) return false;
	TestEqual(TEXT("Pushed outward -> depth is 0"), static_cast<double>(Depths[0]), 0.0);
	
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTreeCutMaskEncodeTest,
	"Crescentia.GeometryLab.CutMask.Encode",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTreeCutMaskEncodeTest::RunTest(const FString& Parameters)
{
	// Case: EncodeDepth(2.1352f) == 21, EncodeDepth(30.f) == 255, EncodeDepth(-1.f) == 0
	TestEqual(TEXT("Encoding depth(2.1352f) results in 21"), 
					TreeCutMask::EncodeDepth(2.1352), 
					21);
	TestEqual(TEXT("Encoding depth(30.f) results in 255"), 
					TreeCutMask::EncodeDepth(30.f), 
					255);
	TestEqual(TEXT("Encoding depth(-1.f) results in 0"), 
					TreeCutMask::EncodeDepth(-1.f), 
					0);
	
	return true;
}

#endif