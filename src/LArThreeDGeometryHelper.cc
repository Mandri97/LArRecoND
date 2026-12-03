/**
 *  @file   src/LArThreeDGeometryHelper.cc
 *
 *  @brief  Implementation of the 3D geometry helper class. 
 *
 *  $Log: $
 */

#include "Managers/GeometryManager.h"

#include "Objects/CartesianVector.h"

#include "Pandora/Pandora.h"
#include "Pandora/PandoraEnumeratedTypes.h"

#include "Geometry/DetectorGap.h"

#include "LArThreeDGeometryHelper.h"

#include <limits>
#include <vector>

using namespace pandora;

namespace lar_nd_reco
{

float LArThreeDGeometryHelper::CalculateGapPathLength(
        const Pandora &pandora, const CartesianVector& startPoint, const CartesianVector& endPoint, const HitType hitType)
{
    const CartesianVector delta(endPoint - startPoint);
    const float length(delta.GetMagnitude());

    if( length < std::numeric_limits<float>::epsilon())
        return 0.f;

    std::vector<std::pair<float, float>> intervals;

    for( const DetectorGap *const pDetectorGap : pandora.GetGeometry()->GetDetectorGapList() )
    {
        const BoxGap *const pBoxGap = dynamic_cast<const BoxGap *>(pDetectorGap);

        if( (!pBoxGap) || (hitType != TPC_3D) )
            throw StatusCodeException(STATUS_CODE_INVALID_PARAMETER);

        float tMin{0.f}, tMax{1.f};

        for( const CartesianVector &side : {pBoxGap->GetSide1(), pBoxGap->GetSide2(), pBoxGap->GetSide3()} )
        {
            const CartesianVector& axis{side.GetUnitVector()};
            const float sideLength{side.GetMagnitude()};
            const float p0{(startPoint - pBoxGap->GetVertex()).GetDotProduct(axis)};
            const float d{ delta.GetDotProduct(axis) };

            if (std::fabs(d) < std::numeric_limits<float>::epsilon())
            {
                // Unlikely to cross the current gap if the projection into
                // a face of the gap is almost 0 and start position is before or
                // after the gap vertex
                if ((p0 < 0.f) || (p0 > sideLength))
                {
                    tMax = tMin;
                    break;
                }

                continue;
            }

            // The portion of the distance between start and
            // end point within the gap is: 0 <= p0 + t*d <= sideLength
            // Solve for t.
            float t1{-p0/d}, t2{(sideLength-p0)/d};

            if( t1 > t2)
                std::swap(t1, t2);

            tMin = std::max(tMin, t1);
            tMax = std::min(tMax, t2);

            if( tMax <= tMin )
                break;
        }

        if( tMax > tMin )
            intervals.emplace_back(tMin, tMax);
    }

    std::sort(intervals.begin(), intervals.end());

    float gapFraction{0.f}, currentStart{0.f}, currentEnd{0.f};

    for( const auto &[start, end] : intervals )
    {
        if(start > currentEnd)
        {
            gapFraction += (currentEnd - currentStart);
            currentStart = start;
            currentEnd = end;
        }
        else
        {
            currentEnd = std::max(currentEnd, end);
        }
    }

    gapFraction += currentEnd - currentStart;

    return gapFraction * length;
}

} // namespace lar_nd_reco
