#pragma once

#include "CoreMinimal.h"

// Contract with M_Pine_Trunk_Cut:
//   Vertex color A = push depth in millimetres, 0..255
//   Material side: DepthCm = VertexColor.A * 25.5
// Tested 3/12 on SM_Pine_1: wind reads R, G and B; A is free.
//   New tree species = new material -> redo the (0,0,0,0) test before trusting A.
namespace TreeCutMask
{
	constexpr float MaxDepthCm = 25.5f;
	
	inline uint8 EncodeDepth(float DepthCm)
	{
		return static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(DepthCm * 10.f), 0, 255));
	}
}