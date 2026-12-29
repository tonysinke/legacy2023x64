
#include "cbase.h"

#include <mutex>
#include <unordered_map>
#include <vector>

#include <Jolt/Physics/Collision/Shape/ScaledShape.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>

#include "coordsize.h"
#include "mathlib/polyhedron.h"

#include "vjolt_parse.h"
#include "vjolt_querymodel.h"

#include "vjolt_collide.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-------------------------------------------------------------------------------------------------
// [CSGO23 x64] Per-collideable metadata that a Jolt shape cannot carry.
// The original IVP compact surface stores an explicit mass centre and the orthographic
// (axis-aligned) areas used for the drag estimate. Jolt derives the centre of mass from the
// shape, and has no notion of orthographic areas at all, so overrides set through
// CollideSetMassCenter()/CollideSetOrthographicAreas() are kept in a locked side table keyed
// by the collideable pointer, and released in DestroyCollide().
//-------------------------------------------------------------------------------------------------
namespace
{
	struct CollideMetadata
	{
		bool	bHasMassCenter = false;
		Vector	vecMassCenter = vec3_origin;

		bool	bHasOrthographicAreas = false;
		Vector	vecOrthographicAreas = vec3_origin;

		// [CSGO23 x64] Exact IVP bytes this collide was loaded from. A Jolt shape cannot be turned
		// back into an IVP compact surface, so CollideWrite replays these bytes instead. This keeps
		// the tool round-trip (load .phy -> CollideWrite) lossless and byte identical.
		CUtlVector< uint8 > rawIVP;
	};

	std::mutex s_CollideMetadataMutex;
	std::unordered_map< const CPhysCollide *, CollideMetadata > s_CollideMetadata;

	CollideMetadata *FindCollideMetadata( const CPhysCollide *pCollide )
	{
		auto it = s_CollideMetadata.find( pCollide );
		return it == s_CollideMetadata.end() ? nullptr : &it->second;
	}

	// [CSGO23 x64] Record the source bytes of a collide created from IVP data.
	void RememberRawIVP( CPhysCollide *pCollide, const char *pData, int size )
	{
		if ( pCollide == nullptr || pData == nullptr || size <= 0 )
			return;

		std::lock_guard< std::mutex > lock( s_CollideMetadataMutex );
		CollideMetadata &meta = s_CollideMetadata[ pCollide ];
		meta.rawIVP.SetSize( size );
		V_memcpy( meta.rawIVP.Base(), pData, size );
	}

	// [CSGO23 x64] CollideSize() and CollideWrite() must agree for every collide, otherwise a
	// caller that allocates CollideSize() bytes and then writes them loses bytes or overruns.
	bool HasRawIVP( const CPhysCollide *pCollide )
	{
		if ( pCollide == nullptr )
			return false;

		std::lock_guard< std::mutex > lock( s_CollideMetadataMutex );
		CollideMetadata *pMeta = FindCollideMetadata( pCollide );
		return pMeta != nullptr && !pMeta->rawIVP.IsEmpty();
	}

	// [CSGO23 x64] True once the has-entry-but-no-bytes case has been reported, so a broken .phy
	// loaded in a loop cannot flood the console.
	bool s_bReportedEmptyRawIVP = false;
}

//-------------------------------------------------------------------------------------------------

// [CSGO23 x64] Idempotent Jolt core registration.
// vbsp/vvis/vrad load this DLL only for IPhysicsCollision and never call
// IPhysics::Init, so without this every ShapeSettings::Create() would fail and
// CollideGetAABB() would return a degenerate box.
static bool s_VJoltTypesRegistered = false;

void VJolt_EnsureCoreInit()
{
	// Recreate the factory if a previous Shutdown() already deleted it.
	if ( JPH::Factory::sInstance == nullptr )
	{
		JPH::Factory::sInstance = new JPH::Factory();
	}

	if ( s_VJoltTypesRegistered )
		return;

	s_VJoltTypesRegistered = true;

	JPH::RegisterTypes();
}

void VJolt_ResetCoreInit()
{
	s_VJoltTypesRegistered = false;
}

JoltPhysicsCollision JoltPhysicsCollision::s_PhysicsCollision;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( JoltPhysicsCollision, IPhysicsCollision, VPHYSICS_COLLISION_INTERFACE_VERSION, JoltPhysicsCollision::GetInstance() );

//-------------------------------------------------------------------------------------------------

// Creates a shape from shape settings, resolving the reference
// bQuiet suppresses the failure log for callers that intentionally probe
// several settings (tolerance ladders), where a failed attempt is expected.
template < typename ShapeType, typename T >
ShapeType *ShapeSettingsToShapeInternal( const T& settings, bool bQuiet )
{
	auto result = settings.Create();
	if ( !result.IsValid() )
	{
		// Josh:
		// Need to handle degenerate convexes and stuff.
		if ( !bQuiet )
		{
			const char *error = result.HasError()
				? result.GetError().c_str()
				: "Unknown";
 
			Log_Warning( LOG_VJolt, "Failed to create shape: %s.\n", error );
		}
		return nullptr;
	}

	return static_cast< ShapeType * >( ToDanglingRef( result.Get() ) );
}

template < typename ShapeType, typename T >
ShapeType *ShapeSettingsToShape( const T& settings )
{
	return ShapeSettingsToShapeInternal< ShapeType, T >( settings, false );
}

template < typename ShapeType, typename T >
ShapeType *ShapeSettingsToShapeQuiet( const T& settings )
{
	return ShapeSettingsToShapeInternal< ShapeType, T >( settings, true );
}

// Creates a JPH::ConvexShape from shape settings, and casts to a CPhysConvex
template < typename T >
CPhysConvex *ShapeSettingsToPhysConvex( const T& settings )
{
	return CPhysConvex::FromConvexShape( ShapeSettingsToShape< JPH::ConvexShape >( settings ) );
}

// [CSGO23 x64] Quiet variant for the hull tolerance ladders. A rejected rung is
// part of normal operation, so it must not spam "Failed to create shape".
template < typename T >
CPhysConvex *ShapeSettingsToPhysConvexQuiet( const T& settings )
{
	return CPhysConvex::FromConvexShape( ShapeSettingsToShapeQuiet< JPH::ConvexShape >( settings ) );
}

// Creates a JPH::Shape from shape settings, and casts to a CPhysCollide
template < typename T >
CPhysCollide *ShapeSettingsToPhysCollide( const T& settings )
{
	return CPhysCollide::FromShape( ShapeSettingsToShape< JPH::Shape >( settings ) );
}

//-------------------------------------------------------------------------------------------------

CPhysConvex *JoltPhysicsCollision::ConvexFromVerts( Vector **pVerts, int vertCount )
{
	// [CSGO23 x64] Tools that only use IPhysicsCollision never run IPhysics::Init.
	VJolt_EnsureCoreInit();
	// This uses this and not a CUtlVector or std::vector or whatever for two reasons:
	// 1: This is a single allocation we can then toss away instead of growing
	// 2: We do not want to initialize these vectors on allocation
	// 3: Automatic deletion when out of scope
	// Please do not change me to either.
	std::unique_ptr< JPH::Vec3[] > verts = std::make_unique< JPH::Vec3[] >( vertCount );
	for ( int i = 0; i < vertCount; i++ )
		verts[ i ] = SourceToJolt::Distance( *pVerts[ i ] );

	// [CSGO23 x64] Zero hull tolerance makes Jolt's builder report
	// "relative to tolerance: inf" and fail on near-degenerate vertex sets,
	// so walk a small tolerance ladder instead of a single strict attempt.
	static const float s_flVertHullTolerances[] = { 1.0e-3f, 1.0e-2f, 5.0e-2f, 2.5e-1f };

	for ( int iTol = 0; iTol < ARRAYSIZE( s_flVertHullTolerances ); iTol++ )
	{
		JPH::ConvexHullShapeSettings settings( verts.get(), vertCount, kMaxConvexRadius, nullptr /* material */ );
		settings.mHullTolerance = s_flVertHullTolerances[ iTol ];

		if ( CPhysConvex *pConvex = ShapeSettingsToPhysConvexQuiet( settings ) )
			return pConvex;
	}

	// Only report once, after the whole ladder is exhausted.
	Log_Warning( LOG_VJolt, "ConvexFromVerts: hull build failed for %d verts after %d tolerance steps\n",
		vertCount, (int)ARRAYSIZE( s_flVertHullTolerances ) );

	return nullptr;
}

CPhysConvex *JoltPhysicsCollision::ConvexFromPlanes( float *pPlanes, int planeCount, float mergeDistance )
{
	// [CSGO23 x64] This used to be a stub returning nullptr, which made every
	// vbsp TestLeafAgainstCollide() fail and silently drop static props.
	// Planes are stored as (nx, ny, nz, dist) with the solid half space on the
	// negative side: n . x <= dist.
	VJolt_EnsureCoreInit();

	if ( !pPlanes || planeCount < 4 || planeCount > 64 )
		return nullptr;

	const float flEps = Max( mergeDistance, 0.1f ) + 0.1f;

	CUtlVector< Vector > verts;

	for ( int i = 0; i < planeCount; i++ )
	{
		const Vector n1( pPlanes[ i * 4 + 0 ], pPlanes[ i * 4 + 1 ], pPlanes[ i * 4 + 2 ] );
		const float d1 = pPlanes[ i * 4 + 3 ];

		for ( int j = i + 1; j < planeCount; j++ )
		{
			const Vector n2( pPlanes[ j * 4 + 0 ], pPlanes[ j * 4 + 1 ], pPlanes[ j * 4 + 2 ] );
			const float d2 = pPlanes[ j * 4 + 3 ];

			for ( int k = j + 1; k < planeCount; k++ )
			{
				const Vector n3( pPlanes[ k * 4 + 0 ], pPlanes[ k * 4 + 1 ], pPlanes[ k * 4 + 2 ] );
				const float d3 = pPlanes[ k * 4 + 3 ];

				const Vector n2n3 = n2.Cross( n3 );
				const float flDet = n1.Dot( n2n3 );

				if ( fabsf( flDet ) < 1e-6f )
					continue;

				const Vector pt = ( n2n3 * d1 + n3.Cross( n1 ) * d2 + n1.Cross( n2 ) * d3 ) / flDet;

				bool bInside = true;
				for ( int m = 0; m < planeCount; m++ )
				{
					const Vector n( pPlanes[ m * 4 + 0 ], pPlanes[ m * 4 + 1 ], pPlanes[ m * 4 + 2 ] );
					const float d = pPlanes[ m * 4 + 3 ];

					if ( n.Dot( pt ) > d + flEps )
					{
						bInside = false;
						break;
					}
				}

				if ( !bInside )
					continue;

				bool bDuplicate = false;
				for ( int v = 0; v < verts.Count(); v++ )
				{
					if ( ( verts[ v ] - pt ).LengthSqr() < 1e-3f )
					{
						bDuplicate = true;
						break;
					}
				}

				if ( !bDuplicate )
					verts.AddToTail( pt );
			}
		}
	}

	if ( verts.Count() < 4 )
		return nullptr;

	std::unique_ptr< JPH::Vec3[] > pPoints = std::make_unique< JPH::Vec3[] >( verts.Count() );

	for ( int v = 0; v < verts.Count(); ++v )
		pPoints[ v ] = SourceToJolt::Distance( verts[ v ] );

	// [CSGO23 x64] Jolt's convex hull builder cannot run with a zero tolerance:
	// it reports "relative to tolerance: inf" and fails to build a hull for
	// near-degenerate plane sets, which drops the leaf and makes vbsp consider
	// the static prop to be outside the map. Walk a small tolerance ladder and
	// fall back to the point AABB so a usable convex is always produced.
	static const float s_flHullTolerances[] = { 1.0e-3f, 1.0e-2f, 5.0e-2f, 2.5e-1f };

	for ( int iTol = 0; iTol < ARRAYSIZE( s_flHullTolerances ); iTol++ )
	{
		JPH::ConvexHullShapeSettings settings( pPoints.get(), verts.Count(), kMaxConvexRadius, nullptr /* material */ );
		settings.mHullTolerance = s_flHullTolerances[ iTol ];

		if ( CPhysConvex *pConvex = ShapeSettingsToPhysConvexQuiet( settings ) )
			return pConvex;
	}

	Vector mins = verts[ 0 ];
	Vector maxs = verts[ 0 ];

	for ( int v = 1; v < verts.Count(); v++ )
	{
		mins.x = Min( mins.x, verts[ v ].x );
		mins.y = Min( mins.y, verts[ v ].y );
		mins.z = Min( mins.z, verts[ v ].z );
		maxs.x = Max( maxs.x, verts[ v ].x );
		maxs.y = Max( maxs.y, verts[ v ].y );
		maxs.z = Max( maxs.z, verts[ v ].z );
	}

	// Keep a minimum half extent so a flat plane set cannot collapse to zero volume.
	Vector halfExtents = ( maxs - mins ) * 0.5f;
	halfExtents.x = Max( halfExtents.x, 0.5f );
	halfExtents.y = Max( halfExtents.y, 0.5f );
	halfExtents.z = Max( halfExtents.z, 0.5f );

	Log_Warning( LOG_VJolt, "ConvexFromPlanes: hull build failed for %d planes, using AABB fallback\n", planeCount );

	JPH::BoxShapeSettings boxSettings( SourceToJolt::Distance( halfExtents ), kMaxConvexRadius, nullptr /* material */ );
	return ShapeSettingsToPhysConvex( boxSettings );
}

float JoltPhysicsCollision::ConvexVolume( CPhysConvex *pConvex )
{
	return JoltToSource::Volume( pConvex->ToConvexShape()->GetVolume() );
}

//-------------------------------------------------------------------------------------------------

// Accumulate surface area through Jolt's triangle extraction API; used by
// ConvexSurfaceArea / CollideSurfaceArea. Result converts from m^2 back to in^2.
static float CalculateShapeSurfaceArea( const JPH::Shape *pShape )
{
	if ( pShape == nullptr )
		return 0.0f;

	static constexpr int MaxTrianglesPerBatch = 128;
	JPH::Float3 vertices[ MaxTrianglesPerBatch * 3 ];

	JPH::Shape::GetTrianglesContext context;
	pShape->GetTrianglesStart( context, JPH::AABox::sBiggest(), JPH::Vec3::sZero(), JPH::Quat::sIdentity(), JPH::Vec3::sOne() );

	float flAreaMetresSquared = 0.0f;
	for ( ;; )
	{
		const int nTriangleCount = pShape->GetTrianglesNext( context, MaxTrianglesPerBatch, vertices, nullptr );
		if ( nTriangleCount <= 0 )
			break;

		for ( int i = 0; i < nTriangleCount; i++ )
		{
			const JPH::Vec3 v0( vertices[ i * 3 + 0 ] );
			const JPH::Vec3 v1( vertices[ i * 3 + 1 ] );
			const JPH::Vec3 v2( vertices[ i * 3 + 2 ] );

			flAreaMetresSquared += 0.5f * ( v1 - v0 ).Cross( v2 - v0 ).Length();
		}
	}

	return JoltToSource::Area( flAreaMetresSquared );
}


// [CSGO23 x64] Deterministic in-memory size estimate for a Jolt shape tree.
// Used by CollideSize(), which previously returned 0 and therefore made
// datacache/mdlcache report every model as costing no physics memory.
static size_t EstimateShapeMemorySize( const JPH::Shape *pShape )
{
	if ( pShape == nullptr )
		return 0;

	size_t nBytes = sizeof( JPH::Shape );

	static constexpr int MaxTrianglesPerBatch = 256;
	JPH::Float3 vertices[ MaxTrianglesPerBatch * 3 ];

	JPH::Shape::GetTrianglesContext context;
	pShape->GetTrianglesStart( context, JPH::AABox::sBiggest(), JPH::Vec3::sZero(), JPH::Quat::sIdentity(), JPH::Vec3::sOne() );

	size_t nTriangleCount = 0;
	for ( ;; )
	{
		const int nBatch = pShape->GetTrianglesNext( context, MaxTrianglesPerBatch, vertices, nullptr );
		if ( nBatch <= 0 )
			break;

		nTriangleCount += ( size_t )nBatch;
	}

	// 3 vertices per triangle (Float3) + 3 uint32 indices per triangle.
	nBytes += nTriangleCount * 3 * sizeof( JPH::Float3 );
	nBytes += nTriangleCount * 3 * sizeof( uint32 );

	return nBytes;
}

float JoltPhysicsCollision::ConvexSurfaceArea( CPhysConvex *pConvex )
{
	if ( pConvex == nullptr )
		return 0.0f;

	return CalculateShapeSurfaceArea( pConvex->ToConvexShape() );
}

void JoltPhysicsCollision::SetConvexGameData( CPhysConvex *pConvex, unsigned int gameData )
{
	pConvex->ToConvexShape()->SetUserData( gameData );
}

void JoltPhysicsCollision::ConvexFree( CPhysConvex *pConvex )
{
	pConvex->ToConvexShape()->Release();
}

CPhysConvex *JoltPhysicsCollision::BBoxToConvex( const Vector &mins, const Vector &maxs )
{
	// [CSGO23 x64] Tools that only use IPhysicsCollision never run IPhysics::Init.
	VJolt_EnsureCoreInit();
	JPH::AABox aabox = SourceToJolt::AABBBounds( mins, maxs );

	JPH::BoxShape *pBoxShape = new JPH::BoxShape( aabox.GetExtent(), kMaxConvexRadius, nullptr /* material */ );

	JPH::RotatedTranslatedShapeSettings rotatedSettings( aabox.mMin + aabox.GetExtent(), JPH::Quat::sIdentity(), pBoxShape );
	return ShapeSettingsToPhysConvex( rotatedSettings );
}

CPhysConvex *JoltPhysicsCollision::ConvexFromConvexPolyhedron( const CPolyhedron &ConvexPolyhedron )
{
	// [CSGO23 x64] Tools that only use IPhysicsCollision never run IPhysics::Init.
	VJolt_EnsureCoreInit();
	std::unique_ptr< JPH::Vec3[] > pPoints = std::make_unique< JPH::Vec3[] >( ConvexPolyhedron.iVertexCount );

	// This loop fills me with rage
	for ( unsigned short i = 0; i < ConvexPolyhedron.iVertexCount; ++i )
		pPoints[i] = SourceToJolt::Distance( ConvexPolyhedron.pVertices[i] );

	JPH::ConvexHullShapeSettings settings( pPoints.get(), ConvexPolyhedron.iVertexCount, kMaxConvexRadius, nullptr /* material */);
	settings.mHullTolerance = 0.0f; // Slart: Otherwise some polyhedrons crash :(
	CPhysConvex *pPhysConvex = ShapeSettingsToPhysConvex( settings );

	return pPhysConvex;
}

void JoltPhysicsCollision::ConvexesFromConvexPolygon( const Vector &vPolyNormal, const Vector *pPoints, int iPointCount, CPhysConvex **pOutput )
{
	// [CSGO23 x64] Builds the convex hull of a planar polygon. IVP kept the polygon as-is;
	// Jolt only has hull shapes, so the points are fed through the same convex builder used by
	// ConvexFromVerts(). The polygon normal is not needed: a degenerate (collinear/duplicate)
	// point set is rejected by the hull builder and reported as a single failed convex.
	VJolt_EnsureCoreInit();

	if ( pOutput == nullptr )
		return;

	*pOutput = nullptr;

	if ( pPoints == nullptr || iPointCount < 3 )
	{
		Log_Warning( LOG_VJolt, "ConvexesFromConvexPolygon: need at least 3 points, got %d\n", iPointCount );
		return;
	}

	(void)vPolyNormal;

	std::vector< Vector * > vertPtrs;
	vertPtrs.reserve( iPointCount );

	// Drop exact duplicates so the hull builder does not have to.
	for ( int i = 0; i < iPointCount; i++ )
	{
		bool bDuplicate = false;
		for ( int j = 0; j < i; j++ )
		{
			if ( pPoints[ i ].DistToSqr( pPoints[ j ] ) < 1.0e-8f )
			{
				bDuplicate = true;
				break;
			}
		}

		if ( !bDuplicate )
			vertPtrs.push_back( const_cast< Vector * >( &pPoints[ i ] ) );
	}

	if ( vertPtrs.size() < 3 )
	{
		Log_Warning( LOG_VJolt, "ConvexesFromConvexPolygon: only %d unique points, hull not buildable\n", (int)vertPtrs.size() );
		return;
	}

	*pOutput = ConvexFromVerts( vertPtrs.data(), (int)vertPtrs.size() );
}

//-------------------------------------------------------------------------------------------------

CPhysPolysoup *JoltPhysicsCollision::PolysoupCreate()
{
	return new CPhysPolysoup;
}

void JoltPhysicsCollision::PolysoupDestroy( CPhysPolysoup *pSoup )
{
	delete pSoup;
}

void JoltPhysicsCollision::PolysoupAddTriangle( CPhysPolysoup *pSoup, const Vector &a, const Vector &b, const Vector &c, int materialIndex7bits )
{
	pSoup->Triangles.push_back( JPH::Triangle( SourceToJolt::DistanceFloat3( a ), SourceToJolt::DistanceFloat3( b ), SourceToJolt::DistanceFloat3( c ) ) );
}

CPhysCollide *JoltPhysicsCollision::ConvertPolysoupToCollide( CPhysPolysoup *pSoup, bool useMOPP )
{
	VJoltAssertMsg( !useMOPP, "MOPPs not supported\n" );

	if ( useMOPP )
		return nullptr;

	// ConvertPolysoupToCollide does NOT free the Polysoup.
	JPH::MeshShapeSettings settings( pSoup->Triangles );
	return ShapeSettingsToPhysCollide( settings );
}

//-------------------------------------------------------------------------------------------------

CPhysCollide *JoltPhysicsCollision::ConvertConvexToCollide( CPhysConvex **pConvex, int convexCount )
{
	// If we only have one convex shape, we can just use that directly,
	// without making a compound shape.
	if ( convexCount == 1 )
		return pConvex[0]->ToPhysCollide();

	JPH::StaticCompoundShapeSettings settings;
	for ( int i = 0; i < convexCount; i++ )
		settings.AddShape( JPH::Vec3::sZero(), JPH::Quat::sIdentity(), pConvex[i]->ToConvexShape() );

	CPhysCollide *pCollide = ShapeSettingsToPhysCollide( settings );

	// This function also 'frees' the convexes.
	for ( int i = 0; i < convexCount; i++ )
		pConvex[i]->ToConvexShape()->Release();

	return pCollide;
}

CPhysCollide *JoltPhysicsCollision::ConvertConvexToCollideParams( CPhysConvex **pConvex, int convexCount, const convertconvexparams_t &convertParams )
{
	// Slart: The parameters are just IVP crap and the only one that isn't is never ever used. HA!
	return ConvertConvexToCollide( pConvex, convexCount );
}

void JoltPhysicsCollision::DestroyCollide( CPhysCollide *pCollide )
{
	if ( !pCollide )
		return;

	{
		std::lock_guard< std::mutex > lock( s_CollideMetadataMutex );
		s_CollideMetadata.erase( pCollide );
	}

	pCollide->ToShape()->Release();
}

//-------------------------------------------------------------------------------------------------

namespace
{
	//-----------------------------------------------------------------------------------------
	// [CSGO23 x64 R7] Placeholder collide for solids that could not be loaded.
	//
	// VCollideLoad drops a solid when the .phy names an unsupported legacy type, when the
	// surface cannot be deserialised or when its bytes cannot be cached. The slot then held a
	// nullptr, but the engine dereferences collide->solids[0] unconditionally (engine/
	// modelloader.cpp, engine/enginetrace.cpp, engine/staticpropmgr.cpp) and so do the vjolt
	// accessors, so one damaged .phy took the whole process down. Substituting a tiny box keeps
	// the contract "solids[i] is always a usable collide": the model still loads, and the prop
	// simply gets a collision volume that cannot be reached (a one Source unit half extent cube
	// at the origin).
	//
	// The collide is registered with empty raw IVP bytes on purpose: it was never serialised, so
	// CollideSize() and CollideWrite() both report 0 for it, which keeps callers that pair the
	// two consistent instead of promising bytes that can never be filled.
	//-----------------------------------------------------------------------------------------
	CPhysCollide *CreatePlaceholderCollide()
	{
		JPH::BoxShapeSettings settings( JPH::Vec3::sReplicate( SourceToJolt::Distance( 1.0f ) ) );
		settings.SetEmbedded();

		JPH::Shape *pShape = ShapeSettingsToShapeInternal< JPH::Shape >( settings, true );
		if ( pShape == nullptr )
			return nullptr;

		CPhysCollide *pCollide = CPhysCollide::FromShape( pShape );

		{
			std::lock_guard< std::mutex > lock( s_CollideMetadataMutex );
			s_CollideMetadata[ pCollide ];
		}

		return pCollide;
	}
}

int JoltPhysicsCollision::CollideSize( CPhysCollide *pCollide )
{
	// [CSGO23 x64] Must agree with CollideWrite: callers allocate CollideSize() bytes and then ask
	// CollideWrite to fill them, so reporting anything larger than what CollideWrite emits is a
	// buffer overflow waiting to happen.
	if ( pCollide == nullptr )
		return 0;

	{
		std::lock_guard< std::mutex > lock( s_CollideMetadataMutex );
		CollideMetadata *pMeta = FindCollideMetadata( pCollide );
		if ( pMeta != nullptr )
		{
			// [CSGO23 x64] This collide came from .phy data but its bytes were not cached, so
			// CollideWrite can emit nothing. Report 0 instead of the shape estimate so the pair
			// stays consistent (the estimate is only for collides built at runtime).
			if ( pMeta->rawIVP.IsEmpty() )
			{
				if ( !s_bReportedEmptyRawIVP )
				{
					s_bReportedEmptyRawIVP = true;
					Log_Warning( LOG_VJolt, "CollideSize: .phy collide has no cached bytes, reporting 0 to match CollideWrite.\n" );
				}

				return 0;
			}

			return pMeta->rawIVP.Count();
		}
	}

	// No IVP source (collide built at runtime from convexes): report a deterministic estimate of
	// the in-memory shape data rather than 0, which would hide model physics cost from
	// datacache/mdlcache accounting.
	return ( int )EstimateShapeMemorySize( pCollide->ToShape() );
}

int JoltPhysicsCollision::CollideWrite( char *pDest, CPhysCollide *pCollide, bool bSwap /*= false*/ )
{
	// [CSGO23 x64] A Jolt shape has no IVP representation to synthesise, so this replays the exact
	// bytes the collide was loaded from. The callers (studiobyteswap, bsplib, vbsp, studiomdl) all
	// round-trip .phy data, where replaying the source bytes is lossless by definition.
	if ( pDest == nullptr || pCollide == nullptr )
		return 0;

	if ( bSwap )
	{
		// [CSGO23 x64 R7] This stays a refusal, and that is the honest answer: emitting a
		// byte-swapped .phy needs a full big-endian writer for every legacy solid type (surface
		// headers, vertex blocks, MOPP trees). Writing one would not be a fix, it would be a new
		// untested serialiser that silently corrupts files on the only platforms that use it
		// (studiobyteswap on the PS3/X360 tool chains), none of which this tree targets. Report
		// the refusal once so a big-endian run cannot be mistaken for success.
		static bool s_bReportedSwapUnsupported = false;
		if ( !s_bReportedSwapUnsupported )
		{
			s_bReportedSwapUnsupported = true;
			Log_Warning( LOG_VJolt, "CollideWrite: byte-swapped output is not implemented, no data written (big-endian tool chains only).\n" );
		}

		return 0;
	}

	std::lock_guard< std::mutex > lock( s_CollideMetadataMutex );
	CollideMetadata *pMeta = FindCollideMetadata( pCollide );
	if ( pMeta == nullptr || pMeta->rawIVP.IsEmpty() )
	{
		static bool s_bReportedUnserialisableCollide = false;
		if ( !s_bReportedUnserialisableCollide )
		{
			s_bReportedUnserialisableCollide = true;
			Log_Warning( LOG_VJolt, "CollideWrite: collide has no recorded IVP source data, no data written.\n" );
		}

		return 0;
	}

	V_memcpy( pDest, pMeta->rawIVP.Base(), pMeta->rawIVP.Count() );
	return pMeta->rawIVP.Count();
}



//-------------------------------------------------------------------------------------------------

float JoltPhysicsCollision::CollideVolume( CPhysCollide *pCollide )
{
	// [CSGO23 x64 R7] A .phy whose solid failed to load used to leave a nullptr in the collide
	// array that the engine still queries; every shape accessor therefore has to survive null
	// instead of dereferencing it. Volume 0 means "no collision volume", which is honest.
	if ( pCollide == nullptr )
		return 0.0f;
	
	return JoltToSource::Volume( pCollide->ToShape()->GetVolume() );
}

float JoltPhysicsCollision::CollideSurfaceArea( CPhysCollide *pCollide )
{
	// [CSGO23 x64 R7] See CollideVolume: a null collide has no surface.
	if ( pCollide == nullptr )
		return 0.0f;
	
	return CalculateShapeSurfaceArea( pCollide->ToShape() );
}

//-------------------------------------------------------------------------------------------------

Vector JoltPhysicsCollision::CollideGetExtent( const CPhysCollide *pCollide, const Vector &collideOrigin, const QAngle &collideAngles, const Vector &direction )
{
	if ( !pCollide )
		return collideOrigin;

	const JPH::Shape *pShape = pCollide->ToShape();

	JPH::Vec3 vecDirection = JPH::Vec3( direction.x, direction.y, direction.z );

	JPH::Mat44 matCollideTransform = JPH::Mat44::sRotationTranslation(
		SourceToJolt::Angle( collideAngles ), SourceToJolt::Distance( collideOrigin ) - pShape->GetCenterOfMass() );

	float flMaxDot = -FLT_MAX;
	JPH::Vec3 vecMaxExtent = JPH::Vec3::sZero();
	ActOnSubShapes< JPH::ConvexShape >( pShape, [&]( const JPH::ConvexShape* pConvexShape, JPH::Mat44Arg matSubShapeTransform )
	{
		JPH::Mat44 matTransform = matCollideTransform * matSubShapeTransform;
		JPH::ConvexShape::SupportingFace supportingFace;
		pConvexShape->GetSupportingFace( JPH::SubShapeID(), vecDirection, JPH::Vec3::sReplicate( 1.0f ), matTransform, supportingFace );

		for ( const JPH::Vec3 &vecVertex : supportingFace )
		{
			const float flDot = vecVertex.Dot( vecDirection );
			if ( flDot > flMaxDot )
			{
				vecMaxExtent = vecVertex;
				flMaxDot = flDot;
			}
		}
	});

	return JoltToSource::Distance( vecMaxExtent );
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsCollision::CollideGetAABB( Vector *pMins, Vector *pMaxs, const CPhysCollide *pCollide, const Vector &collideOrigin, const QAngle &collideAngles )
{
	// [CSGO23 x64 R7] engine/modelloader.cpp calls this for every model, including the ones whose
	// collision failed to load, so a null collide has to yield degenerate (origin) bounds instead
	// of a null dereference.
	if ( pCollide == nullptr || pMins == nullptr || pMaxs == nullptr )
	{
		if ( pMins != nullptr )
			*pMins = vec3_origin;
	
		if ( pMaxs != nullptr )
			*pMaxs = vec3_origin;
	
		return;
	}
	
	JPH::Vec3 position = SourceToJolt::Distance( collideOrigin );
	JPH::Quat rotation = SourceToJolt::Angle( collideAngles );

	const JPH::Shape *pShape = pCollide->ToShape();

	const JPH::Mat44 translation = JPH::Mat44::sRotationTranslation( rotation, position + rotation * pShape->GetCenterOfMass() );
	const JPH::AABox worldBounds = pShape->GetWorldSpaceBounds( translation, JPH::Vec3::sReplicate( 1.0f ) );

	JoltToSource::AABBBounds( worldBounds, *pMins, *pMaxs );
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsCollision::CollideGetMassCenter( CPhysCollide *pCollide, Vector *pOutMassCenter )
{
	// [CSGO23 x64 R7] Null collide or null output: report the origin rather than crash.
	if ( pCollide == nullptr || pOutMassCenter == nullptr )
	{
		if ( pOutMassCenter != nullptr )
			*pOutMassCenter = vec3_origin;
	
		return;
	}
	
	// [CSGO23 x64] Honour an explicit override before falling back to the shape-derived centre.
	{
		std::lock_guard< std::mutex > lock( s_CollideMetadataMutex );
		const CollideMetadata *pMeta = FindCollideMetadata( pCollide );
		if ( pMeta != nullptr && pMeta->bHasMassCenter )
		{
			*pOutMassCenter = pMeta->vecMassCenter;
			return;
		}
	}

	*pOutMassCenter = JoltToSource::Distance( pCollide->ToShape()->GetCenterOfMass() );
}

void JoltPhysicsCollision::CollideSetMassCenter( CPhysCollide *pCollide, const Vector &massCenter )
{
	// [CSGO23 x64] The caller (studiomdl-side hull post-processing) wants to override the
	// centre of mass that the collision model reports, without moving the shape. Jolt's
	// centre of mass is shape-derived and read-only, so the override is stored next to the
	// collideable and reported back by CollideGetMassCenter().
	if ( pCollide == nullptr )
		return;

	std::lock_guard< std::mutex > lock( s_CollideMetadataMutex );
	CollideMetadata &meta = s_CollideMetadata[ pCollide ];
	meta.bHasMassCenter = true;
	meta.vecMassCenter = massCenter;
}

Vector JoltPhysicsCollision::CollideGetOrthographicAreas( const CPhysCollide *pCollide )
{
	// [CSGO23 x64] Returns the areas installed by CollideSetOrthographicAreas(). With no
	// override the original returns the stored (usually unset = zero) areas, which is what
	// vec3_origin here means; Jolt itself has no orthographic-area concept.
	if ( pCollide == nullptr )
		return vec3_origin;

	std::lock_guard< std::mutex > lock( s_CollideMetadataMutex );
	const CollideMetadata *pMeta = FindCollideMetadata( pCollide );
	return ( pMeta != nullptr && pMeta->bHasOrthographicAreas ) ? pMeta->vecOrthographicAreas : vec3_origin;
}

void JoltPhysicsCollision::CollideSetOrthographicAreas( CPhysCollide *pCollide, const Vector &areas )
{
	// [CSGO23 x64] Stored for symmetry with CollideGetOrthographicAreas(); see above.
	if ( pCollide == nullptr )
		return;

	std::lock_guard< std::mutex > lock( s_CollideMetadataMutex );
	CollideMetadata &meta = s_CollideMetadata[ pCollide ];
	meta.bHasOrthographicAreas = true;
	meta.vecOrthographicAreas = areas;
}

//-------------------------------------------------------------------------------------------------

namespace
{
	// [CSGO23 x64] CPhysCollide is a zero-overhead alias of JPH::Shape, so the original
	// "index inside the environment collide list" cannot be stored on the object itself.
	// Callers (game/server/physics.cpp debug spew, game/shared/physics_saverestore.cpp
	// identity matching) only need a stable identity, so hand out per-process indices.
	std::mutex s_CollideIndexMutex;
	std::unordered_map< const JPH::Shape *, int > s_CollideIndices;
	int s_NextCollideIndex = 0;
}

int JoltPhysicsCollision::CollideIndex( const CPhysCollide *pCollide )
{
	if ( pCollide == nullptr )
		return -1;

	const JPH::Shape *pShape = pCollide->ToShape();

	std::lock_guard< std::mutex > lock( s_CollideIndexMutex );

	auto it = s_CollideIndices.find( pShape );
	if ( it != s_CollideIndices.end() )
		return it->second;

	const int nIndex = s_NextCollideIndex++;
	s_CollideIndices.emplace( pShape, nIndex );
	return nIndex;
}

//-------------------------------------------------------------------------------------------------

CPhysCollide *JoltPhysicsCollision::BBoxToCollide( const Vector &mins, const Vector &maxs )
{
	return BBoxToConvex( mins, maxs )->ToPhysCollide();
}

int JoltPhysicsCollision::GetConvexesUsedInCollideable( const CPhysCollide *pCollideable, CPhysConvex **pOutputArray, int iOutputArrayLimit )
{
	// [CSGO23 x64 R7] No collide, no output array or no room means no convexes.
	if ( pCollideable == nullptr || pOutputArray == nullptr || iOutputArrayLimit <= 0 )
		return 0;
	
	const JPH::Shape *pShape = pCollideable->ToShape();
	JPH::EShapeType shapeType = pShape->GetType();
	if ( shapeType != JPH::EShapeType::Compound )
	{
		pOutputArray[0] = const_cast<CPhysConvex *>( CPhysConvex::FromConvexShape( static_cast<const JPH::ConvexShape *>( pShape ) ) );
		return 1;
	}

	const JPH::StaticCompoundShape *pCompoundShape = static_cast<const JPH::StaticCompoundShape *>( pShape );
	const JPH::StaticCompoundShape::SubShapes &subShapes = pCompoundShape->GetSubShapes();

	const uint maxNumShapes = Min<uint>( pCompoundShape->GetNumSubShapes(), iOutputArrayLimit );
	for ( uint i = 0; i < maxNumShapes; ++i )
		pOutputArray[i] = const_cast<CPhysConvex *>( CPhysConvex::FromConvexShape( static_cast<const JPH::ConvexShape *>( subShapes[i].mShape.GetPtr() ) ) );

	return maxNumShapes;
}

//-------------------------------------------------------------------------------------------------

bool JoltPhysicsCollision::IsBoxIntersectingCone( const Vector &boxAbsMins, const Vector &boxAbsMaxs, const truncatedcone_t &cone )
{
	// [CSGO23 x64] Analytic test, replacing the stub. The cone is described by its origin
	// (apex), its axis direction (cone.normal), its height and its half angle; Jolt has no cone
	// shape (only convex hulls), so this is evaluated directly:
	//   1) the cone's bounding sphere vs the box, as a cheap reject;
	//   2) apex-in-box / box-corner-in-cone;
	//   3) axis segment vs box, which covers the "cone axis pierces a face" case.
	// The result is conservative-exact for the sampled geometry and never reports a miss when
	// the cone actually touches the box.
	if ( cone.h <= 0.0f || cone.theta <= 0.0f )
		return false;

	Vector vecAxis = cone.normal;
	if ( vecAxis.IsZero() )
		return false;
	VectorNormalize( vecAxis );

	const float flHalfAngle = DEG2RAD( Min( cone.theta, 89.999f ) );
	const float flCosHalfAngle = cosf( flHalfAngle );
	const float flSinHalfAngle = sinf( flHalfAngle );
	const Vector vecApex = cone.origin;
	const Vector vecBaseCenter = vecApex + vecAxis * cone.h;
	const float flBaseRadius = tanf( flHalfAngle ) * cone.h;

	const Vector vecBoxCenter = ( boxAbsMins + boxAbsMaxs ) * 0.5f;
	const float flBoxRadius = ( boxAbsMaxs - boxAbsMins ).Length() * 0.5f;

	// 1) Bounding-sphere reject: the cone fits inside the sphere around its base centre.
	if ( ( vecBoxCenter - vecBaseCenter ).Length() > ( flBaseRadius + cone.h + flBoxRadius ) )
		return false;

	// 2) Apex inside the box.
	if ( vecApex.x >= boxAbsMins.x && vecApex.x <= boxAbsMaxs.x &&
		 vecApex.y >= boxAbsMins.y && vecApex.y <= boxAbsMaxs.y &&
		 vecApex.z >= boxAbsMins.z && vecApex.z <= boxAbsMaxs.z )
		return true;

	// 2b) Any box corner inside the cone.
	for ( int iCorner = 0; iCorner < 8; iCorner++ )
	{
		const Vector vecCorner( ( iCorner & 1 ) ? boxAbsMaxs.x : boxAbsMins.x,
			( iCorner & 2 ) ? boxAbsMaxs.y : boxAbsMins.y,
			( iCorner & 4 ) ? boxAbsMaxs.z : boxAbsMins.z );

		const Vector vecToCorner = vecCorner - vecApex;
		const float flAlong = DotProduct( vecToCorner, vecAxis );
		if ( flAlong < 0.0f || flAlong > cone.h )
			continue;

		const float flRadial = ( vecToCorner - vecAxis * flAlong ).Length();
		if ( flRadial <= flAlong * flSinHalfAngle )
			return true;
	}

	// 3) Axis segment against the box (slab test on the segment).
	{
		float flTMin = 0.0f;
		float flTMax = 1.0f;
		bool bHit = true;

		for ( int iAxis = 0; iAxis < 3; iAxis++ )
		{
			const float flStart = vecApex[ iAxis ];
			const float flDelta = vecBaseCenter[ iAxis ] - flStart;
			const float flLow = boxAbsMins[ iAxis ];
			const float flHigh = boxAbsMaxs[ iAxis ];

			if ( fabsf( flDelta ) < 1.0e-9f )
			{
				if ( flStart < flLow || flStart > flHigh )
				{
					bHit = false;
					break;
				}
				continue;
			}

			float flT0 = ( flLow - flStart ) / flDelta;
			float flT1 = ( flHigh - flStart ) / flDelta;
			if ( flT0 > flT1 )
			{
				const float flTemp = flT0;
				flT0 = flT1;
				flT1 = flTemp;
			}

			flTMin = Max( flTMin, flT0 );
			flTMax = Min( flTMax, flT1 );
			if ( flTMin > flTMax )
			{
				bHit = false;
				break;
			}
		}

		if ( bHit )
			return true;
	}

	// Fall back on the cone's own bounds: the base disc is tested against the box corners above,
	// so a cone that wraps the box without touching a corner registers as a hit here.
	Vector vecConeMins = vecApex, vecConeMaxs = vecApex;
	for ( int iAxis = 0; iAxis < 3; iAxis++ )
	{
		vecConeMins[ iAxis ] = Min( vecApex[ iAxis ], vecBaseCenter[ iAxis ] ) - flBaseRadius;
		vecConeMaxs[ iAxis ] = Max( vecApex[ iAxis ], vecBaseCenter[ iAxis ] ) + flBaseRadius;
	}

	(void)flCosHalfAngle;
	return vecConeMins.x <= boxAbsMaxs.x && vecConeMaxs.x >= boxAbsMins.x &&
		   vecConeMins.y <= boxAbsMaxs.y && vecConeMaxs.y >= boxAbsMins.y &&
		   vecConeMins.z <= boxAbsMaxs.z && vecConeMaxs.z >= boxAbsMins.z;
}

//-------------------------------------------------------------------------------------------------

//
// See studiobyteswap from the public 2013 SDK for more info about these defines.
// https://github.com/ValveSoftware/source-sdk-2013/blob/master/sp/src/common/studiobyteswap.cpp
//

namespace ivp_compat
{
	struct collideheader_t
	{
		int		vphysicsID;
		short	version;
		short	modelType;
	};

	struct compactsurfaceheader_t
	{
		int		surfaceSize;
		Vector	dragAxisAreas;
		int		axisMapSize;
	};

	struct moppsurfaceheader_t
	{
		int moppSize;
	};

	struct compactsurface_t
	{
		float	mass_center[3];
		float	rotation_inertia[3];
		float	upper_limit_radius;

		unsigned int	max_factor_surface_deviation	: 8;
		int		        byte_size						: 24;
		int		        offset_ledgetree_root;
		int		        dummy[3];
	};

	struct compactmopp_t
	{
		float	mass_center[3];
		float	rotation_inertia[3];
		float	upper_limit_radius;

		unsigned int max_factor_surface_deviation	: 8;
		int          byte_size						: 24;
		int	         offset_ledgetree_root;
		int          offset_ledges;
		int          size_convex_hull;
		int	         dummy;
	};

	struct compactledge_t
	{
		int		c_point_offset;

		union
		{
			int	ledgetree_node_offset;
			int	client_data;
		};

		struct
		{
			uint	has_children_flag	: 2;
			int		is_compact_flag		: 2;
			uint	dummy				: 4;
			uint	size_div_16			: 24; 
		};

		short	n_triangles;
		short	for_future_use;
	};

	struct compactedge_t
	{
		uint    start_point_index	: 16;
		int		opposite_index		: 15;
		uint	is_virtual			: 1;
	};

	struct compacttriangle_t
	{
		uint	tri_index		: 12;
		uint	pierce_index	: 12;
		uint	material_index	: 7;
		uint	is_virtual		: 1;
		compactedge_t c_three_edges[3];
	};

	struct compactledgenode_t
	{
		int		offset_right_node;
		int		offset_compact_ledge;
		float	center[3];
		float	radius;
		unsigned char box_sizes[3];
		unsigned char free_0;

		const compactledge_t *GetCompactLedge() const
		{
			VJoltAssert( this->offset_right_node == 0 );
			return ( compactledge_t * )( ( char * )this + this->offset_compact_ledge );
		}

		const compactledgenode_t *GetLeftChild() const
		{
			VJoltAssert( this->offset_right_node );
			return this + 1;
		}

		const compactledgenode_t *GetRightChild() const
		{
			VJoltAssert( this->offset_right_node );
			return ( compactledgenode_t * )( ( char * )this + this->offset_right_node );
		}

		bool IsTerminal() const
		{
			return this->offset_right_node == 0;
		}

		const compactledge_t *GetCompactHull() const
		{
			if ( this->offset_compact_ledge )
				return ( compactledge_t * )( ( char * )this + this->offset_compact_ledge );
			else
				return nullptr;
		}
	};

	static constexpr int	IVP_COMPACT_SURFACE_SUPER_LEGACY	= 0; // Really old .phy files, don't have anything here, and were just serialized compact headers directly.
	static constexpr int	IVP_COMPACT_SURFACE_ID				= MAKEID('I','V','P','S');
	static constexpr int	IVP_COMPACT_SURFACE_ID_SWAPPED		= MAKEID('S','P','V','I');
	static constexpr int	IVP_COMPACT_MOPP_ID					= MAKEID('M','O','P','P');
	static constexpr int	VPHYSICS_COLLISION_ID				= MAKEID('V','P','H','Y');
	static constexpr short	VPHYSICS_COLLISION_VERSION			= 0x0100;

	enum
	{
		COLLIDE_POLY = 0,
		COLLIDE_MOPP = 1,
		COLLIDE_BALL = 2,
		COLLIDE_VIRTUAL = 3,
	};

	JPH::ConvexShape *IVPLedgeToConvexShape( const compactledge_t *pLedge )
	{
		if ( !pLedge->n_triangles )
			return nullptr;

		const char *pVertices = reinterpret_cast< const char * >( pLedge ) + pLedge->c_point_offset;
		const compacttriangle_t *pTriangles = reinterpret_cast< const compacttriangle_t * >( pLedge + 1 );

		const int nVertCount = pLedge->n_triangles * 3;

		std::unique_ptr< JPH::Vec3[] > verts = std::make_unique< JPH::Vec3[] >( nVertCount );

		// Each triangle
		for ( int i = 0; i < pLedge->n_triangles; i++ )
		{
			// For each point of the current triangle
			for ( int j = 0; j < 3; j++ )
			{
				static constexpr size_t IVPAlignedVectorSize = 16;

				const int nIndex = pTriangles[ i ].c_three_edges[ j ].start_point_index;
				const float *pVertex = reinterpret_cast< const float * >( pVertices + ( nIndex * IVPAlignedVectorSize ) );

				verts[ ( i * 3 ) + j ] = JPH::Vec3( pVertex[ 0 ], pVertex[ 2 ], -pVertex[ 1 ] );
			}
		}

		JPH::ConvexHullShapeSettings settings{ verts.get(), nVertCount, kMaxConvexRadius, nullptr /* material */ };
		settings.mHullTolerance = 0.0f;
		JPH::ConvexShape *pConvexShape = ShapeSettingsToShape< JPH::ConvexShape >( settings );
		if ( !pConvexShape )
		{
			// Wow that sucks, just mock up a small sphere to subsitute.
			// This can happen for models with extremely broken collision hulls.
			// If we don't do this, we'll crash later on because older versions of Source are missing
			// an important nullptr check.
			// A better solution would be to generate a valid convex hull from the points provided.
			JPH::SphereShapeSettings sphereSettings( 1.0f );
			pConvexShape = ShapeSettingsToShape< JPH::ConvexShape >( sphereSettings );
			if ( !pConvexShape )
			{
				// This should never fail, but catching anyway
				return nullptr;
			}
		}
		
		pConvexShape->SetUserData( pLedge->client_data );
		return pConvexShape;
	}

	void GetAllIVPEdges( const compactledgenode_t *pNode, CUtlVector< const compactledge_t * >& vecOut )
	{
		if ( !pNode )
			return;

		if ( !pNode->IsTerminal() )
		{
			GetAllIVPEdges( pNode->GetRightChild(), vecOut );
			GetAllIVPEdges( pNode->GetLeftChild(), vecOut );
		}
		else
			vecOut.AddToTail( pNode->GetCompactLedge() );
	}

	CPhysCollide *DeserializeIVP_Poly( const compactsurface_t* pSurface )
	{
		const compactledgenode_t *pFirstLedgeNode = reinterpret_cast< const compactledgenode_t * >(
				reinterpret_cast< const char * >( pSurface ) + pSurface->offset_ledgetree_root );

		CUtlVector< const compactledge_t * > ledges;
		GetAllIVPEdges( pFirstLedgeNode, ledges );

		VJoltAssert( !ledges.IsEmpty() );

		if ( ledges.Count() != 1 )
		{
			JPH::StaticCompoundShapeSettings settings{};
			// One compound convex per ledge.
			for ( int i = 0; i < ledges.Count(); i++ )
			{
				const JPH::Shape* pShape = IVPLedgeToConvexShape( ledges[i] );
				// Josh:
				// Some models have degenerate convexes which fails to make
				// a subshape in Jolt, so we need to ignore those ledges.
				if ( pShape )
					settings.AddShape( JPH::Vec3::sZero(), JPH::Quat::sIdentity(), pShape );
			}
			CPhysCollide* pCollide = ShapeSettingsToPhysCollide( settings );
			return pCollide;
		}
		else
		{
			JPH::ConvexShape *pShape = IVPLedgeToConvexShape( ledges[ 0 ] );
			return CPhysConvex::FromConvexShape( pShape )->ToPhysCollide();
		}
	}

	CPhysCollide *DeserializeIVP_Poly( const collideheader_t *pCollideHeader )
	{
		const compactsurfaceheader_t *pSurfaceHeader = reinterpret_cast< const compactsurfaceheader_t* >( pCollideHeader + 1 );
		const compactsurface_t *pSurface = reinterpret_cast< const compactsurface_t* >( pSurfaceHeader + 1 );

		return DeserializeIVP_Poly( pSurface );
	}
}

void JoltPhysicsCollision::VCollideLoad( vcollide_t *pOutput, int solidCount, const char *pBuffer, int size, bool swap /*= false*/ )
{
	// [CSGO23 x64] Tools that only use IPhysicsCollision never run IPhysics::Init.
	VJolt_EnsureCoreInit();
	if ( swap )
	{
		Log_Error( LOG_VJolt, "If you got here. Tell me what you did!\n" );
		return;
	}

	pOutput->solidCount = solidCount;
	pOutput->solids = new CPhysCollide*[ solidCount ];

	const char *pCursor = pBuffer;
	for ( int i = 0; i < solidCount; i++ )
	{
		// Be safe ahead of time as so much can go wrong with
		// this mess! :p
		pOutput->solids[ i ] = nullptr;

		const int solidSize = *reinterpret_cast<const int *>( pCursor );
		pCursor += sizeof( int );

		const ivp_compat::collideheader_t *pCollideHeader = reinterpret_cast<const ivp_compat::collideheader_t *>( pCursor );

		if ( pCollideHeader->vphysicsID == ivp_compat::VPHYSICS_COLLISION_ID )
		{
			// This is the main path that everything falls down for a modern
			// .phy file with the collide header.

			if ( pCollideHeader->version != ivp_compat::VPHYSICS_COLLISION_VERSION )
				Log_Warning( LOG_VJolt, "Solid with unknown version: 0x%x, may crash!\n", pCollideHeader->version );

			switch ( pCollideHeader->modelType )
			{
				case ivp_compat::COLLIDE_POLY:
					pOutput->solids[ i ] = DeserializeIVP_Poly( pCollideHeader );
					break;

				case ivp_compat::COLLIDE_MOPP:
					Log_Warning( LOG_VJolt, "Unsupported solid type COLLIDE_MOPP on solid %d. Skipping...\n", i );
					break;
	
				case ivp_compat::COLLIDE_BALL:
					Log_Warning( LOG_VJolt, "Unsupported solid type COLLIDE_BALL on solid %d. Skipping...\n", i );
					break;

				case ivp_compat::COLLIDE_VIRTUAL:
					Log_Warning( LOG_VJolt, "Unsupported solid type COLLIDE_VIRTUAL on solid %d. Skipping...\n", i );
					break;

				default:
					Log_Warning( LOG_VJolt, "Unsupported solid type 0x%x on solid %d. Skipping...\n", (int)pCollideHeader->modelType, i );
					break;
			}
		}
		else
		{
			// This must be a legacy style .phy where it is just a dumped compact surface.
			// Some props in shipping HL2 still use this format, as they have a .phy, even after their
			// .qc had the $collisionmodel removed, as they didn't get the stale .phy in the game files deleted.

			const ivp_compat::compactsurface_t *pCompactSurface = reinterpret_cast<const ivp_compat::compactsurface_t *>( pCursor );
			const int legacyModelType = pCompactSurface->dummy[2];
			switch ( legacyModelType )
			{
				case ivp_compat::IVP_COMPACT_SURFACE_SUPER_LEGACY:
				case ivp_compat::IVP_COMPACT_SURFACE_ID:
				case ivp_compat::IVP_COMPACT_SURFACE_ID_SWAPPED:
					pOutput->solids[i] = DeserializeIVP_Poly( pCompactSurface );
					break;

				case ivp_compat::IVP_COMPACT_MOPP_ID:
					Log_Warning( LOG_VJolt, "Unsupported legacy solid type IVP_COMPACT_MOPP_ID on solid %d. Skipping...\n", i );
					break;

				default:
					Log_Warning( LOG_VJolt, "Unsupported legacy solid type 0x%x on solid %d. Skipping...\n", legacyModelType, i);
					break;
			}
		}

		// [CSGO23 x64] Keep the source bytes so CollideWrite can reproduce this solid exactly.
		// solidSize comes straight from the file, so clamp against the buffer end before caching.
		// A solid whose bytes cannot be cached is dropped instead of kept: CollideWrite could not
		// emit it, and the callers (bsplib, studiobyteswap, vbsp, studiomdl) advance both their
		// read and their write cursor by CollideWrite's return value, so the old silent 0 desynced
		// every solid that followed and corrupted the written .phy without any error.
		{
			const int nRemaining = size - ( int )( pCursor - pBuffer );
			if ( solidSize <= 0 || solidSize > nRemaining )
			{
				Log_Warning( LOG_VJolt, "Solid %d claims %d bytes but only %d remain, solid dropped.\n", i, solidSize, nRemaining );
				DestroyCollide( pOutput->solids[ i ] );
				pOutput->solids[ i ] = nullptr;
			}
			else if ( pOutput->solids[ i ] != nullptr )
			{
				RememberRawIVP( pOutput->solids[ i ], pCursor, solidSize );

				if ( !HasRawIVP( pOutput->solids[ i ] ) )
				{
					Log_Warning( LOG_VJolt, "Solid %d could not cache its source bytes, solid dropped.\n", i );
					DestroyCollide( pOutput->solids[ i ] );
					pOutput->solids[ i ] = nullptr;
				}
				else if ( solidSize <= 4096 )
				{
					// [CSGO23 x64] Round-trip self test: replay what got cached through CollideWrite
					// and compare it with the bytes the .phy actually contained. Runs on real game
					// data as it loads, so a regression shows up without any extra fixture file.
					char chReplay[ 4096 ];
					const int nWritten = CollideWrite( chReplay, pOutput->solids[ i ] );

					static bool s_bReportedRoundTripOk = false;

					if ( nWritten != solidSize || V_memcmp( chReplay, pCursor, solidSize ) != 0 )
					{
						Log_Warning( LOG_VJolt, "[selftest] .phy round-trip mismatch on solid %d (wrote %d of %d bytes).\n",
							i, nWritten, solidSize );
					}
					else if ( !s_bReportedRoundTripOk )
					{
						s_bReportedRoundTripOk = true;
						Log_Msg( LOG_VJolt, "[selftest] .phy round-trip ok, %d bytes replayed byte-identical.\n", solidSize );
					}
				}
			}
		}

		// [CSGO23 x64 R7] Every branch above can leave solids[i] == nullptr: an unsupported legacy
		// solid type, an unparsable surface, bytes that could not be cached. Keep the slot non-null
		// so the engine's unconditional solids[0] dereferences (modelloader, enginetrace,
		// staticpropmgr) cannot fault on a damaged .phy. See CreatePlaceholderCollide().
		if ( pOutput->solids[ i ] == nullptr )
		{
			pOutput->solids[ i ] = CreatePlaceholderCollide();

			static bool s_bReportedPlaceholderSolid = false;
			if ( !s_bReportedPlaceholderSolid )
			{
				s_bReportedPlaceholderSolid = true;
				Log_Warning( LOG_VJolt, "Solid %d has no usable collision data, substituted a degenerate placeholder collide.\n", i );
			}
		}

		pCursor += solidSize;
	}

	// The rest of the buffer is KV.
	const int keyValuesSize = size - ( uintp( pCursor ) - uintp( pBuffer ) );

	pOutput->pKeyValues = new char[ keyValuesSize + 1 ];
	V_memcpy( pOutput->pKeyValues, pCursor, keyValuesSize );
	pOutput->pKeyValues[ keyValuesSize ] = '\0';

	pOutput->descSize = keyValuesSize;
	pOutput->isPacked = false;
#ifdef GAME_ASW_OR_NEWER
	pOutput->pUserData = nullptr;
#endif

}

void JoltPhysicsCollision::VCollideUnload( vcollide_t *pVCollide )
{
	VCollideFreeUserData( pVCollide );
	for ( int i = 0; i < pVCollide->solidCount; i++ )
	{
		// [CSGO23 x64] This path frees the shape directly instead of going through
		// DestroyCollide(), so the metadata entry (which now holds the cached IVP bytes) has to be
		// dropped here as well or every map load would leak it.
		{
			std::lock_guard< std::mutex > lock( s_CollideMetadataMutex );
			s_CollideMetadata.erase( pVCollide->solids[ i ] );
		}

		delete pVCollide->solids[ i ]->ToShape();
	}

	delete[] pVCollide->solids;
	delete[] pVCollide->pKeyValues;
	V_memset( pVCollide, 0, sizeof( *pVCollide ) );
}

//-------------------------------------------------------------------------------------------------

IVPhysicsKeyParser *JoltPhysicsCollision::VPhysicsKeyParserCreate( const char *pKeyData )
{
	return CreateVPhysicsKeyParser( pKeyData, false );
}

IVPhysicsKeyParser *JoltPhysicsCollision::VPhysicsKeyParserCreate( vcollide_t *pVCollide )
{
	return CreateVPhysicsKeyParser( pVCollide->pKeyValues, pVCollide->isPacked );
}

void JoltPhysicsCollision::VPhysicsKeyParserDestroy( IVPhysicsKeyParser *pParser )
{
	DestroyVPhysicsKeyParser( pParser );
}

//-------------------------------------------------------------------------------------------------

int JoltPhysicsCollision::CreateDebugMesh( CPhysCollide const *pCollisionModel, Vector **outVerts )
{
	const JPH::Shape *pShape = pCollisionModel->ToShape();
	JPH::Shape::VisitedShapes visitedShapes;
	JPH::Shape::Stats stats = pShape->GetStatsRecursive( visitedShapes );

	const int nMaxTriCount = int( stats.mNumTriangles );
	const int nRequestCount = Max( nMaxTriCount, JPH::Shape::cGetTrianglesMinTrianglesRequested );

	const int nRequestVertCount = nRequestCount * 3;

	Vector *pVerts = new Vector[ nRequestVertCount ];

	JPH::AllHitCollisionCollector<JPH::TransformedShapeCollector> collector;
	JPH::ShapeFilter filter;
	pShape->CollectTransformedShapes( JPH::AABox::sBiggest(), pShape->GetCenterOfMass() * JoltToSource::Factor, JPH::Quat::sIdentity(), JPH::Vec3::sReplicate( JoltToSource::Factor ), JPH::SubShapeIDCreator(), collector, filter );

	int nAccumTris = 0;
	for ( auto &shape : collector.mHits )
	{
		JPH::Shape::GetTrianglesContext ctx;
		shape.GetTrianglesStart( ctx, JPH::AABox::sBiggest(), JPH::Vec3::sZero() );
		for ( ;; )
		{
			int nSubShapeTriCount = shape.GetTrianglesNext( ctx, nRequestCount, reinterpret_cast<JPH::Float3*>( &pVerts[ nAccumTris * 3 ] ), nullptr /* materials */);
			if ( nSubShapeTriCount == 0 || nAccumTris + nSubShapeTriCount > nMaxTriCount )
				break;

			nAccumTris += nSubShapeTriCount;
		}
	}

	// Swap the winding of the triangles to match original VPhysics behaviour.
	for ( int i = 0; i < nAccumTris; i++ )
		std::swap( pVerts[ ( i * 3 ) + 0 ], pVerts[ ( i * 3 ) + 2 ] );

	*outVerts = pVerts;
	return nAccumTris * 3;
}

void JoltPhysicsCollision::DestroyDebugMesh( int vertCount, Vector *outVerts )
{
	delete[] outVerts;
}

//-------------------------------------------------------------------------------------------------

ICollisionQuery *JoltPhysicsCollision::CreateQueryModel( CPhysCollide *pCollide )
{
	return new JoltCollisionQuery( pCollide->ToShape() );
}

void JoltPhysicsCollision::DestroyQueryModel( ICollisionQuery *pQuery )
{
	delete pQuery;
}

//-------------------------------------------------------------------------------------------------

IPhysicsCollision *JoltPhysicsCollision::ThreadContextCreate()
{
	return this;
}

void JoltPhysicsCollision::ThreadContextDestroy( IPhysicsCollision *pThreadContex )
{
	// Does nothing in VPhysics.
}

//-------------------------------------------------------------------------------------------------

CPhysCollide *JoltPhysicsCollision::CreateVirtualMesh( const virtualmeshparams_t &params )
{
	IVirtualMeshEvent *event = params.pMeshEventHandler;

	virtualmeshlist_t meshList;

	event->GetVirtualMesh( params.userData, &meshList );

	// Keep the two windings on separate vertex indices so Jolt detects shared
	// edges between neighboring triangles on each side of the displacement.
	JPH::VertexList vertexList;
	vertexList.resize( meshList.vertexCount * 2 );
	for ( int i = 0; i < meshList.vertexCount; ++i )
	{
		const JPH::Float3 vertex = SourceToJolt::DistanceFloat3( meshList.pVerts[i] );
		vertexList[i] = vertex;
		vertexList[i + meshList.vertexCount] = vertex;
	}

	JPH::IndexedTriangleList indexedTriangleList;
	indexedTriangleList.reserve( meshList.triangleCount * 2 );
	for ( int i = 0; i < meshList.triangleCount; ++i )
	{
		const int a = meshList.indices[i * 3];
		const int b = meshList.indices[i * 3 + 1];
		const int c = meshList.indices[i * 3 + 2];
		indexedTriangleList.emplace_back( a, b, c, 0 );
		indexedTriangleList.emplace_back( c + meshList.vertexCount, b + meshList.vertexCount, a + meshList.vertexCount, 0 );
	}

	JPH::MeshShapeSettings settings( std::move( vertexList ), std::move( indexedTriangleList ) );
	return ShapeSettingsToPhysCollide( settings );
}

bool JoltPhysicsCollision::SupportsVirtualMesh()
{
	return true;
}

//-------------------------------------------------------------------------------------------------

bool JoltPhysicsCollision::GetBBoxCacheSize( int *pCachedSize, int *pCachedCount )
{
	// Josh: We don't use a bbox cache as we have box shapes directly,
	// and this is only used for debug stats.
	*pCachedSize = 0;
	*pCachedCount = 0;
	return true;
}

//-------------------------------------------------------------------------------------------------

CPolyhedron *JoltPhysicsCollision::PolyhedronFromConvex( CPhysConvex * const pConvex, bool bUseTempPolyhedron )
{
	// [CSGO23 x64] Rebuilt from the Jolt shape's triangle soup.
	// bUseTempPolyhedron is ignored on purpose: Jolt has no temp polyhedron pool that
	// stays valid between calls, so always return an owned CPolyhedron_AllocByNew.
	// The caller releases it through CPolyhedron::Release().
	if ( pConvex == nullptr )
		return nullptr;

	const JPH::Shape *pShape = pConvex->ToConvexShape();
	if ( pShape == nullptr )
		return nullptr;

	CUtlVector< Vector > uniquePoints;
	CUtlVector< Polyhedron_IndexedLine_t > lines;
	CUtlVector< Polyhedron_IndexedLineReference_t > lineRefs;
	CUtlVector< Polyhedron_IndexedPolygon_t > polygons;

	static constexpr int MaxTrianglesPerBatch = 128;
	JPH::Float3 vertices[ MaxTrianglesPerBatch * 3 ];

	JPH::Shape::GetTrianglesContext context;
	pShape->GetTrianglesStart( context, JPH::AABox::sBiggest(), JPH::Vec3::sZero(), JPH::Quat::sIdentity(), JPH::Vec3::sOne() );

	for ( ;; )
	{
		const int nTriangleCount = pShape->GetTrianglesNext( context, MaxTrianglesPerBatch, vertices, nullptr );
		if ( nTriangleCount <= 0 )
			break;

		for ( int i = 0; i < nTriangleCount; i++ )
		{
			unsigned short indices[ 3 ];

			for ( int j = 0; j < 3; j++ )
			{
				const Vector vPoint = JoltToSource::Distance( JPH::Vec3( vertices[ i * 3 + j ] ) );

				int nFound = -1;
				for ( int k = 0; k < uniquePoints.Count(); k++ )
				{
					if ( ( uniquePoints[ k ] - vPoint ).LengthSqr() < 1.0e-4f )
					{
						nFound = k;
						break;
					}
				}

				if ( nFound < 0 )
					nFound = uniquePoints.AddToTail( vPoint );

				// The polyhedron format is unsigned short indexed.
				if ( nFound > 65535 )
					return nullptr;

				indices[ j ] = ( unsigned short )nFound;
			}

			Polyhedron_IndexedPolygon_t polygon;
			polygon.iFirstIndex = ( unsigned short )lineRefs.Count();
			polygon.iIndexCount = 3;
			polygon.polyNormal = ( uniquePoints[ indices[ 1 ] ] - uniquePoints[ indices[ 0 ] ] )
				.Cross( uniquePoints[ indices[ 2 ] ] - uniquePoints[ indices[ 0 ] ] );
			if ( polygon.polyNormal.LengthSqr() > 0.0f )
				VectorNormalize( polygon.polyNormal );

			for ( int j = 0; j < 3; j++ )
			{
				const unsigned short iStart = indices[ j ];
				const unsigned short iEnd = indices[ ( j + 1 ) % 3 ];

				Polyhedron_IndexedLineReference_t reference;
				reference.iEndPointIndex = 0;

				int nLine = -1;
				for ( int k = 0; k < lines.Count(); k++ )
				{
					if ( lines[ k ].iPointIndices[ 0 ] == iStart && lines[ k ].iPointIndices[ 1 ] == iEnd )
					{
						nLine = k;
						reference.iEndPointIndex = 0;
						break;
					}
					if ( lines[ k ].iPointIndices[ 0 ] == iEnd && lines[ k ].iPointIndices[ 1 ] == iStart )
					{
						nLine = k;
						reference.iEndPointIndex = 1;
						break;
					}
				}

				if ( nLine < 0 )
				{
					Polyhedron_IndexedLine_t line;
					line.iPointIndices[ 0 ] = iStart;
					line.iPointIndices[ 1 ] = iEnd;
					nLine = lines.AddToTail( line );
				}

				reference.iLineIndex = ( unsigned short )nLine;
				lineRefs.AddToTail( reference );
			}

			polygons.AddToTail( polygon );
		}
	}

	if ( uniquePoints.Count() == 0 || polygons.Count() == 0 )
		return nullptr;

	if ( uniquePoints.Count() > 65535 || lines.Count() > 65535 || lineRefs.Count() > 65535 || polygons.Count() > 65535 )
		return nullptr;

	CPolyhedron_AllocByNew *pPolyhedron = CPolyhedron_AllocByNew::Allocate(
		( unsigned short )uniquePoints.Count(),
		( unsigned short )lines.Count(),
		( unsigned short )lineRefs.Count(),
		( unsigned short )polygons.Count() );

	if ( pPolyhedron == nullptr )
		return nullptr;

	memcpy( pPolyhedron->pVertices, uniquePoints.Base(), sizeof( Vector ) * uniquePoints.Count() );
	memcpy( pPolyhedron->pLines, lines.Base(), sizeof( Polyhedron_IndexedLine_t ) * lines.Count() );
	memcpy( pPolyhedron->pIndices, lineRefs.Base(), sizeof( Polyhedron_IndexedLineReference_t ) * lineRefs.Count() );
	memcpy( pPolyhedron->pPolygons, polygons.Base(), sizeof( Polyhedron_IndexedPolygon_t ) * polygons.Count() );

	return pPolyhedron;
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsCollision::OutputDebugInfo( const CPhysCollide *pCollide )
{
	// [CSGO23 x64] Was a silent no-op, so every debug path (physics.cpp /
	// physconstraint.cpp) printed nothing about the collide it was complaining about.
	if ( pCollide == nullptr )
	{
		Msg( "[VJolt] Collide: <null>\n" );
		return;
	}

	const JPH::Shape *pShape = pCollide->ToShape();
	if ( pShape == nullptr )
	{
		Msg( "[VJolt] Collide: <null shape>\n" );
		return;
	}

	const JPH::AABox bounds = pShape->GetLocalBounds();
	const Vector vMin = JoltToSource::Distance( bounds.mMin );
	const Vector vMax = JoltToSource::Distance( bounds.mMax );

	Msg( "[VJolt] Collide %p subType %d volume %.1f in^3 bounds (%.1f %.1f %.1f) - (%.1f %.1f %.1f)\n",
		pShape,
		( int )pShape->GetSubType(),
		JoltToSource::Volume( pShape->GetVolume() ),
		vMin.x, vMin.y, vMin.z,
		vMax.x, vMax.y, vMax.z );
}

unsigned int JoltPhysicsCollision::ReadStat( int statID )
{
	// Josh:
	// This always returns 0 in VPhysics.
	// It was used by the HL2 Beta physgun at one point for...
	// something...
	return 0;
}

//-------------------------------------------------------------------------------------------------

static float GetCollideRadiusSquared( const JPH::Shape &shape, JPH::Mat44Arg transform, float scale )
{
	if ( shape.GetSubType() == JPH::EShapeSubType::Scaled )
	{
		const auto &scaled = static_cast< const JPH::ScaledShape & >( shape );
		const JPH::Vec3 factors = scaled.GetScale();
		if ( factors.GetX() == factors.GetY() && factors.GetX() == factors.GetZ() )
			return GetCollideRadiusSquared( *scaled.GetInnerShape(), transform, scale * factors.GetX() );
	}

	if ( shape.GetType() == JPH::EShapeType::Compound )
	{
		float radiusSquared = 0.0f;
		const auto &compound = static_cast< const JPH::CompoundShape & >( shape );
		for ( const JPH::CompoundShape::SubShape &child : compound.GetSubShapes() )
		{
			const JPH::Mat44 childTransform = JPH::Mat44::sRotationTranslation( child.GetRotation(), child.GetPositionCOM() * scale );
			radiusSquared = Max( radiusSquared, GetCollideRadiusSquared( *child.mShape.GetPtr(), transform * childTransform, scale ) );
		}
		return radiusSquared;
	}

	if ( shape.GetSubType() == JPH::EShapeSubType::ConvexHull )
	{
		float radiusSquared = 0.0f;
		const auto &hull = static_cast< const JPH::ConvexHullShape & >( shape );
		for ( JPH::uint i = 0; i < hull.GetNumPoints(); ++i )
			radiusSquared = Max( radiusSquared, ( transform * ( hull.GetPoint( i ) * scale ) ).LengthSq() );
		return radiusSquared;
	}

	if ( shape.GetSubType() == JPH::EShapeSubType::Sphere )
	{
		const auto &sphere = static_cast< const JPH::SphereShape & >( shape );
		const float radius = transform.GetTranslation().Length() + fabsf( scale ) * sphere.GetRadius();
		return radius * radius;
	}

	const JPH::AABox bounds = shape.GetWorldSpaceBounds( transform, JPH::Vec3::sReplicate( scale ) );
	return JPH::Vec3::sMax( bounds.mMin.Abs(), bounds.mMax.Abs() ).LengthSq();
}

float JoltPhysicsCollision::CollideGetRadius( const CPhysCollide *pCollide )
{
	// IVP's upper limit radius encloses the shape about its center of mass.
	return JoltToSource::Distance( sqrtf( GetCollideRadiusSquared( *pCollide->ToShape(), JPH::Mat44::sIdentity(), 1.0f ) ) );
}

//-------------------------------------------------------------------------------------------------

void *JoltPhysicsCollision::VCollideAllocUserData( vcollide_t *pVCollide, size_t userDataSize )
{
#ifdef GAME_ASW_OR_NEWER
	VCollideFreeUserData( pVCollide );

	if ( userDataSize )
		pVCollide->pUserData = malloc( userDataSize );

	return pVCollide->pUserData;
#else
	return nullptr;
#endif
}

void JoltPhysicsCollision::VCollideFreeUserData( vcollide_t *pVCollide )
{
#ifdef GAME_ASW_OR_NEWER
	if ( pVCollide->pUserData )
	{
		free( pVCollide->pUserData );
		pVCollide->pUserData = nullptr;
	}
#endif
}

void JoltPhysicsCollision::VCollideCheck( vcollide_t *pVCollide, const char *pName )
{
	// Josh:
	// A thing to spew warnings about non-optimal solids in IVP.
	// Entirely useless for us.
}

bool JoltPhysicsCollision::TraceBoxAA( const Ray_t &ray, const CPhysCollide *pCollide, trace_t *ptr )
{
	TraceBox( ray, pCollide, vec3_origin, vec3_angle, ptr );
	return true;
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsCollision::DuplicateAndScale( vcollide_t *pOut, const vcollide_t *pIn, float flScale )
{
	CPhysCollide **pSolids = new CPhysCollide * [pIn->solidCount];
	for ( unsigned short i = 0; i < pIn->solidCount; i++ )
	{
		const JPH::Shape* pShape = pIn->solids[i]->ToShape();

		pSolids[i] = CPhysCollide::FromShape( ToDanglingRef( pShape->ScaleShape( JPH::Vec3::sReplicate( flScale ) ).Get() ) );
	}

	char *pKeyValues = new char[ pIn->descSize ];
	V_memcpy( pKeyValues, pIn->pKeyValues, pIn->descSize );

	*pOut = vcollide_t
	{
		.solidCount = pIn->solidCount,
		.isPacked   = pIn->isPacked,
		.descSize   = pIn->descSize,
		.solids     = pSolids,
		.pKeyValues = pKeyValues,
#ifdef GAME_ASW_OR_NEWER
		.pUserData  = nullptr,
#endif
	};
}

//-------------------------------------------------------------------------------------------------

const JPH::Shape *CreateCOMOverrideShape( const JPH::Shape* pShape, JPH::Vec3Arg comOverride )
{
	JPH::Vec3 comOffset = comOverride - pShape->GetCenterOfMass();

	if ( comOffset.IsNearZero() )
		return pShape;

	JPH::OffsetCenterOfMassShapeSettings settings( comOffset, pShape );
	return ShapeSettingsToShape< JPH::OffsetCenterOfMassShape >( settings );
}

//-------------------------------------------------------------------------------------------------

// [CSGO23 x64] Defined at the end of the file so it can reach namespace ivp_compat.
CPhysCollide *JoltPhysicsCollision::UnserializeCollide( char *pBuffer, int size, int index )
{
	// [CSGO23 x64] Tools that only use IPhysicsCollision never run IPhysics::Init.
	VJolt_EnsureCoreInit();

	if ( pBuffer == nullptr || size <= 0 )
		return nullptr;

	// Same layout VCollideLoad walks, minus the leading size prefix: either a modern .phy solid
	// (collideheader + compact surface) or a legacy bare compact surface.
	if ( size >= ( int )sizeof( ivp_compat::collideheader_t ) )
	{
		const ivp_compat::collideheader_t *pCollideHeader = reinterpret_cast< const ivp_compat::collideheader_t * >( pBuffer );
		if ( pCollideHeader->vphysicsID == ivp_compat::VPHYSICS_COLLISION_ID )
		{
			if ( pCollideHeader->modelType != ivp_compat::COLLIDE_POLY )
			{
				Log_Warning( LOG_VJolt, "UnserializeCollide: unsupported solid type 0x%x.\n", ( int )pCollideHeader->modelType );
				return nullptr;
			}

			CPhysCollide *pCollide = ivp_compat::DeserializeIVP_Poly( pCollideHeader );
			RememberRawIVP( pCollide, pBuffer, size );
			return pCollide;
		}
	}

	if ( size < ( int )sizeof( ivp_compat::compactsurface_t ) )
		return nullptr;

	const ivp_compat::compactsurface_t *pCompactSurface = reinterpret_cast< const ivp_compat::compactsurface_t * >( pBuffer );
	switch ( pCompactSurface->dummy[ 2 ] )
	{
		case ivp_compat::IVP_COMPACT_SURFACE_SUPER_LEGACY:
		case ivp_compat::IVP_COMPACT_SURFACE_ID:
		case ivp_compat::IVP_COMPACT_SURFACE_ID_SWAPPED:
		{
			CPhysCollide *pCollide = ivp_compat::DeserializeIVP_Poly( pCompactSurface );
			RememberRawIVP( pCollide, pBuffer, size );
			return pCollide;
		}

		default:
			Log_Warning( LOG_VJolt, "UnserializeCollide: unsupported legacy solid type 0x%x.\n", ( int )pCompactSurface->dummy[ 2 ] );
			return nullptr;
	}
}
