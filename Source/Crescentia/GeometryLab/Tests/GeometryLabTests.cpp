#include "Misc/AutomationTest.h"
#include "GeometryLab/TreeDeformation.h"

#if WITH_DEV_AUTOMATION_TESTS


namespace GeometryLabTest
{
	
	constexpr int32  NumSegments = 96, NumRings = 100;
	constexpr double Radius = 30.0, Height = 300.0;
	constexpr int32  VertexI = 3;
	constexpr int32  VertexJ = 51;
	constexpr double Tolerance = 0.001;
	
	static double PushOf(const FVector& Before, const FVector& After)
	{
		return Before.Size2D() - After.Size2D();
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
	
	const double Angle = FMath::DegreesToRadians(360.0 * GeometryLabTest::VertexI / GeometryLabTest::NumSegments);
	const double Z = GeometryLabTest::Height * GeometryLabTest::VertexJ / (GeometryLabTest::NumRings - 1);
	Base.Add(FVector(FMath::Cos(Angle) * GeometryLabTest::Radius, FMath::Sin(Angle) * GeometryLabTest::Radius, Z));
	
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
	const double Angle = FMath::DegreesToRadians(360.0 * GeometryLabTest::VertexI / GeometryLabTest::NumSegments);
	const double Z = GeometryLabTest::Height * GeometryLabTest::VertexJ / (GeometryLabTest::NumRings - 1);
	Base.Add(FVector(FMath::Cos(Angle) * GeometryLabTest::Radius, FMath::Sin(Angle) * GeometryLabTest::Radius, Z));
	
	TreeDeformation::Apply(Base, Cuts, Out);
	TestEqual(TEXT("No cuts found"), Out, Base);
	
	// TEST CASE 4: Local point on Z =====> Expected: No modification on vertices
	FTreeCutRecord Cut; Cut.LocalPoint = FVector(0,0,150); Cuts.Add(Cut);
	
	TreeDeformation::Apply(Base, Cuts, Out);
	TestEqual(TEXT("Cut on axis is ignored"), Out, Base);
	
	return true;
}

#endif
