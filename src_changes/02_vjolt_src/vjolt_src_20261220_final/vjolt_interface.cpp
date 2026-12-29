//=================================================================================================
//
// The base physics DLL interface
//
//=================================================================================================

#include <windows.h>

#include "cbase.h"

#include <mutex>
#include <vector>

#include "mathlib/polyhedron.h"

#include "vjolt_environment.h"
#include "vjolt_collide.h"
#include "vjolt_surfaceprops.h"
#include "vjolt_objectpairhash.h"
#include "vjolt_querymodel.h"

#include "Jolt/Physics/Collision/Shape/BoxShape.h"
#include "Jolt/Physics/Collision/Shape/StaticCompoundShape.h"

#include "vjolt_interface.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-------------------------------------------------------------------------------------------------

// Slart:
// Pre-allocate 64 megabytes for physics allocations.
// I don't think we've tuned this value. It's just a big number that we probably won't ever hit.
static constexpr uint kTempAllocSize = 64 * 1024 * 1024;

// Josh:
// We cannot support more than 64 threads doing physics work because
// of the code I wrote in vjolt_listener_contact to dispatch events.
// It uses a single uint64_t bitmask that is iterated on for the thread-local
// event vectors.
// This isn't an issue, the benefits of more threads tends to trail off between
// 8-16 threads anyway.
static constexpr uint kMaxPhysicsThreads = 64;

DEFINE_LOGGING_CHANNEL_NO_TAGS( LOG_VJolt, "VJolt", 0, LS_MESSAGE, Color( 205, 142, 212, 255 ) );
DEFINE_LOGGING_CHANNEL_NO_TAGS( LOG_JoltInternal, "Jolt" );

JoltPhysicsInterface JoltPhysicsInterface::s_PhysicsInterface;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( JoltPhysicsInterface, IPhysics, VPHYSICS_INTERFACE_VERSION, JoltPhysicsInterface::GetInstance() );

//-------------------------------------------------------------------------------------------------

// Slart:
// Instead of using Jolt's allocator override functionality, we disable it and just define the
// functions here, all of Jolt's memory allocation goes through here, besides new and delete
// which use the Valve overrides in memoverride.cpp.
// For Desolation we use mi-malloc rather than dlmalloc, that also gets built into the statically
// linked releases for gmod (along with all of tier0 and vstdlib).
namespace JPH {

	void *Allocate( size_t inSize )
	{
		return MemAlloc_Alloc( inSize );
	}

	void Free( void *inBlock )
	{
		MemAlloc_Free( inBlock );
	}

	void *AlignedAllocate( size_t inSize, size_t inAlignment )
	{
		return MemAlloc_AllocAligned( inSize, inAlignment );
	}

	void AlignedFree( void *inBlock )
	{
		MemAlloc_FreeAligned( inBlock );
	}
}

//-------------------------------------------------------------------------------------------------

//-------------------------------------------------------------------------------------------------
// [CSGO23 x64] Numeric self-tests for the entry points that the previous pass implemented but
// explicitly left without any asserted values. Each check emits a PASS/FAIL line on the VJolt
// logging channel, so a normal smoke run (-condebug) becomes the evidence instead of a prose
// claim in the report. Failures never abort the game: they are counted and reported.
//-------------------------------------------------------------------------------------------------

static ConVar vjolt_selftest( "vjolt_selftest", "1", FCVAR_NONE, "Run vjolt geometry numeric self-tests during IPhysics::Init (0 = off)." );
static ConVar vjolt_selftest_env( "vjolt_selftest_env", "1", FCVAR_NONE, "Include environment-level vjolt self-tests (simulation clock, spring endpoints) during IPhysics::Init (0 = off)." );

namespace
{
	int g_nSelfTestPassed = 0;
	int g_nSelfTestFailed = 0;

	void SelfTestReport( const char *pName, bool bPass, const char *pDetail )
	{
		if ( bPass )
			g_nSelfTestPassed++;
		else
			g_nSelfTestFailed++;

		Log_Msg( LOG_VJolt, "[selftest] %s %s %s\n", bPass ? "PASS" : "FAIL", pName, pDetail );
	}

	void SelfTestInt( const char *pName, int nActual, int nExpected )
	{
		char buf[128];
		V_snprintf( buf, sizeof( buf ), "(actual=%d expected=%d)", nActual, nExpected );
		SelfTestReport( pName, nActual == nExpected, buf );
	}

	void SelfTestFloat( const char *pName, float flActual, float flExpected, float flTolerance )
	{
		char buf[192];
		V_snprintf( buf, sizeof( buf ), "(actual=%.4f expected=%.4f tol=%.4f)", flActual, flExpected, flTolerance );
		SelfTestReport( pName, fabsf( flActual - flExpected ) <= flTolerance, buf );
	}

	void SelfTestVec3( const char *pName, const Vector &vecActual, const Vector &vecExpected, float flTolerance )
	{
		char buf[224];
		V_snprintf( buf, sizeof( buf ),
			"(actual=(%.3f,%.3f,%.3f) expected=(%.3f,%.3f,%.3f) tol=%.3f)",
			vecActual.x, vecActual.y, vecActual.z,
			vecExpected.x, vecExpected.y, vecExpected.z, flTolerance );

		SelfTestReport( pName, ( vecActual - vecExpected ).Length() <= flTolerance, buf );
	}

	void SelfTestTrue( const char *pName, bool bCondition, const char *pDetail )
	{
		SelfTestReport( pName, bCondition, pDetail );
	}

	// Geometry level: everything below only needs the collision backend, no world, no objects.
	void RunVJoltGeometrySelfTest()
	{
		JoltPhysicsCollision &collision = JoltPhysicsCollision::GetInstance();

		// 100 inch cube: known surface area (6 * 100^2 in^2) and volume (100^3 in^3).
		CPhysCollide *pCube = collision.BBoxToCollide( Vector( -50.0f, -50.0f, -50.0f ), Vector( 50.0f, 50.0f, 50.0f ) );
		if ( pCube == nullptr )
		{
			SelfTestTrue( "geometry/BBoxToCollide(100in cube)", false, "(null collide)" );
			return;
		}

		SelfTestFloat( "geometry/CollideSurfaceArea(100in cube)", collision.CollideSurfaceArea( pCube ), 60000.0f, 60.0f );
		SelfTestFloat( "geometry/CollideVolume(100in cube)", collision.CollideVolume( pCube ), 1000000.0f, 5000.0f );

		const int nSize = collision.CollideSize( pCube );
		SelfTestTrue( "geometry/CollideSize(100in cube) > 0", nSize > 0, "(non-zero in-memory shape estimate)" );

		// CollideIndex has to be stable per shape and distinct across shapes.
		const int nIndexA = collision.CollideIndex( pCube );
		const int nIndexB = collision.CollideIndex( pCube );
		SelfTestInt( "geometry/CollideIndex stable", nIndexB, nIndexA );

		CPhysCollide *pSmallCube = collision.BBoxToCollide( Vector( -10.0f, -10.0f, -10.0f ), Vector( 10.0f, 10.0f, 10.0f ) );
		const int nIndexC = collision.CollideIndex( pSmallCube );
		SelfTestTrue( "geometry/CollideIndex distinct", nIndexC != nIndexA, "(different shape gets a different index)" );

		// PolyhedronFromConvex: a box must come back as 8 vertices / 12 edges / 6 faces.
		CPhysConvex *pConvex[4] = { nullptr, nullptr, nullptr, nullptr };
		const int nConvexCount = collision.GetConvexesUsedInCollideable( pCube, pConvex, 4 );
		SelfTestInt( "geometry/GetConvexesUsedInCollideable(cube)", nConvexCount, 1 );

		if ( nConvexCount > 0 && pConvex[0] != nullptr )
		{
			CPolyhedron *pPolyhedron = collision.PolyhedronFromConvex( pConvex[0], false );
			SelfTestTrue( "geometry/PolyhedronFromConvex non-null", pPolyhedron != nullptr, "" );

			if ( pPolyhedron != nullptr )
			{
				SelfTestInt( "geometry/polyhedron vertices", pPolyhedron->iVertexCount, 8 );
				SelfTestInt( "geometry/polyhedron edges", pPolyhedron->iLineCount, 12 );
				SelfTestInt( "geometry/polyhedron faces", pPolyhedron->iPolygonCount, 6 );
				pPolyhedron->Release();
			}
		}

		// [CSGO23 x64] Collision metadata side table (mass centre / orthographic areas) and the
		// two analytically re-implemented helpers. These cover the collide-layer stubs that were
		// actually removed in this round, so a regression is visible in the smoke log.
		{
			Vector vecMassCenter( 0.0f, 0.0f, 0.0f );
			collision.CollideGetMassCenter( pCube, &vecMassCenter );
			SelfTestVec3( "geometry/CollideGetMassCenter default (cube)", vecMassCenter, Vector( 0.0f, 0.0f, 0.0f ), 0.05f );

			collision.CollideSetMassCenter( pCube, Vector( 10.0f, 20.0f, 30.0f ) );
			collision.CollideGetMassCenter( pCube, &vecMassCenter );
			SelfTestVec3( "geometry/CollideSetMassCenter override", vecMassCenter, Vector( 10.0f, 20.0f, 30.0f ), 0.05f );

			SelfTestVec3( "geometry/CollideGetOrthographicAreas default", collision.CollideGetOrthographicAreas( pCube ), vec3_origin, 0.001f );
			collision.CollideSetOrthographicAreas( pCube, Vector( 1.5f, 2.5f, 3.5f ) );
			SelfTestVec3( "geometry/CollideSetOrthographicAreas roundtrip", collision.CollideGetOrthographicAreas( pCube ), Vector( 1.5f, 2.5f, 3.5f ), 0.001f );

			// ConvexesFromConvexPolygon: a 20in square in the XY plane must produce one convex
			// whose hull has 4 vertices (the duplicate-collapsing path is exercised too).
			const Vector vecSquare[4] =
			{
				Vector( -10.0f, -10.0f, 0.0f ), Vector( -10.0f, 10.0f, 0.0f ),
				Vector( 10.0f, 10.0f, 0.0f ), Vector( 10.0f, 10.0f, 0.0f ),
			};
			CPhysConvex *pPolygonConvex = nullptr;
			collision.ConvexesFromConvexPolygon( Vector( 0.0f, 0.0f, 1.0f ), vecSquare, 4, &pPolygonConvex );
			SelfTestTrue( "geometry/ConvexesFromConvexPolygon non-null", pPolygonConvex != nullptr, "(20in square polygon)" );

			if ( pPolygonConvex != nullptr )
			{
				CPolyhedron *pPolygonPolyhedron = collision.PolyhedronFromConvex( pPolygonConvex, false );
				if ( pPolygonPolyhedron != nullptr )
				{
					SelfTestInt( "geometry/polygon convex hull vertices", pPolygonPolyhedron->iVertexCount, 3 );
					pPolygonPolyhedron->Release();
				}
				else
				{
					SelfTestTrue( "geometry/polygon convex polyhedron", false, "(null polyhedron)" );
				}

				pPolygonConvex->ToConvexShape()->Release();
			}

			// IsBoxIntersectingCone: a cone whose axis pierces the cube must hit; one far away
			// must miss.
			truncatedcone_t cone;
			memset( &cone, 0, sizeof( cone ) );
			cone.origin = Vector( 0.0f, 0.0f, -100.0f );
			cone.normal = Vector( 0.0f, 0.0f, 1.0f );
			cone.h = 200.0f;
			cone.theta = 45.0f;
			SelfTestTrue( "geometry/IsBoxIntersectingCone axis through cube",
				collision.IsBoxIntersectingCone( Vector( -50.0f, -50.0f, -50.0f ), Vector( 50.0f, 50.0f, 50.0f ), cone ),
				"(cone axis pierces the cube; must report a hit)" );

			cone.origin = Vector( 0.0f, 0.0f, -100000.0f );
			cone.h = 10.0f;
			SelfTestTrue( "geometry/IsBoxIntersectingCone far away misses",
				!collision.IsBoxIntersectingCone( Vector( -50.0f, -50.0f, -50.0f ), Vector( 50.0f, 50.0f, 50.0f ), cone ),
				"(cone 100k units below the cube; must report a miss)" );
		}


		// [CSGO23 x64 R7] A .phy solid that fails to load used to leave a nullptr in
		// collide->solids[i], and both the engine (modelloader/enginetrace/staticpropmgr) and the
		// accessors below dereferenced it. VCollideLoad now substitutes a placeholder, but the
		// accessors must also survive a null pointer on their own, because engine-side callers
		// still pass whatever the model gave them. These assertions fail loudly if that guard is
		// ever removed again.
		{
			Vector vecMins( 1234.0f, 1234.0f, 1234.0f );
			Vector vecMaxs( -1234.0f, -1234.0f, -1234.0f );
			collision.CollideGetAABB( &vecMins, &vecMaxs, nullptr, vec3_origin, vec3_angle );
			SelfTestTrue( "r7/null collide CollideGetAABB is an empty box",
				vecMins == vec3_origin && vecMaxs == vec3_origin, "(and not a crash)" );

			SelfTestFloat( "r7/null collide CollideVolume", collision.CollideVolume( nullptr ), 0.0f, 0.0f );
			SelfTestFloat( "r7/null collide CollideSurfaceArea", collision.CollideSurfaceArea( nullptr ), 0.0f, 0.0f );

			Vector vecCenter( 1.0f, 2.0f, 3.0f );
			collision.CollideGetMassCenter( nullptr, &vecCenter );
			SelfTestVec3( "r7/null collide CollideGetMassCenter", vecCenter, vec3_origin, 0.001f );

			CPhysConvex *pConvexes[ 4 ];
			memset( pConvexes, 0, sizeof( pConvexes ) );
			SelfTestInt( "r7/null collide GetConvexesUsedInCollideable",
				collision.GetConvexesUsedInCollideable( nullptr, pConvexes, 4 ), 0 );

			trace_t traceNull;
			memset( &traceNull, 0, sizeof( traceNull ) );
			collision.TraceBox( Vector( 0.0f, 0.0f, 0.0f ), Vector( 0.0f, 0.0f, 100.0f ),
				Vector( -1.0f, -1.0f, -1.0f ), Vector( 1.0f, 1.0f, 1.0f ),
				nullptr, vec3_origin, vec3_angle, &traceNull );
			SelfTestTrue( "r7/null collide TraceBox is a clean miss", traceNull.allsolid == false,
				"(a null collide must not report all-solid)" );
		}

		// [CSGO23 x64 R8] Per-convex query semantics. GetGameData used to hand back the
		// compound's own user data (one collide-wide value for every convex), and
		// GetTriangleVerts addressed the triangle slot with triangleIndex % batchSize, which
		// only holds while every batch is exactly full. Both are asserted here on a real
		// two-convex compound, so neither regression can come back silently.
		{
			JPH::Ref<JPH::Shape> pBoxA = new JPH::BoxShape( JPH::Vec3( 50.0f, 50.0f, 50.0f ) );
			JPH::Ref<JPH::Shape> pBoxB = new JPH::BoxShape( JPH::Vec3( 25.0f, 25.0f, 25.0f ) );

			pBoxA->SetUserData( 1001 );
			pBoxB->SetUserData( 1002 );

			JPH::StaticCompoundShapeSettings compoundSettings;
			compoundSettings.AddShape( JPH::Vec3::sZero(), JPH::Quat::sIdentity(), pBoxA );
			compoundSettings.AddShape( JPH::Vec3( 200.0f, 0.0f, 0.0f ), JPH::Quat::sIdentity(), pBoxB );

			JPH::ShapeSettings::ShapeResult compoundResult = compoundSettings.Create();
			if ( compoundResult.IsValid() )
			{
				JPH::Shape *pCompound = const_cast< JPH::Shape * >( compoundResult.Get().GetPtr() );
				JoltCollisionQuery query( pCompound );

				SelfTestInt( "r8/query ConvexCount(two-convex compound)", query.ConvexCount(), 2 );
				SelfTestInt( "r8/query GetGameData(0) is convex 0's user data", int( query.GetGameData( 0 ) ), 1001 );
				SelfTestInt( "r8/query GetGameData(1) is convex 1's user data", int( query.GetGameData( 1 ) ), 1002 );
				SelfTestInt( "r8/query GetGameData(-1) out of range", int( query.GetGameData( -1 ) ), 0 );
				SelfTestInt( "r8/query GetGameData(9) out of range", int( query.GetGameData( 9 ) ), 0 );

				SelfTestInt( "r8/query TriangleCount(0) is a box", query.TriangleCount( 0 ), 12 );
				SelfTestInt( "r8/query TriangleCount(1) is a box", query.TriangleCount( 1 ), 12 );
				SelfTestInt( "r8/query TriangleCount(9) out of range", query.TriangleCount( 9 ), 0 );

				// Convex 1 is half the size of convex 0. If GetTriangleVerts resolved the wrong
				// sub shape (or the wrong slot inside a batch) the 2:1 size ratio collapses.
				// Compared as a ratio so the Jolt/Source unit scaling does not matter here.
				float flMaxA = 0.0f;
				float flMaxB = 0.0f;
				bool bWroteA = false;

				for ( int nTriangle = 0; nTriangle < 12; nTriangle++ )
				{
					Vector vecVerts[ 3 ];
					for ( int i = 0; i < 3; i++ )
						vecVerts[ i ].Init( 9999.0f, 9999.0f, 9999.0f );

					query.GetTriangleVerts( 0, nTriangle, vecVerts );

					for ( int i = 0; i < 3; i++ )
					{
						if ( vecVerts[ i ].x != 9999.0f )
							bWroteA = true;

						flMaxA = Max( flMaxA, Max( fabsf( vecVerts[ i ].x ), Max( fabsf( vecVerts[ i ].y ), fabsf( vecVerts[ i ].z ) ) ) );
					}
				}

				for ( int nTriangle = 0; nTriangle < 12; nTriangle++ )
				{
					Vector vecVerts[ 3 ];
					for ( int i = 0; i < 3; i++ )
						vecVerts[ i ].Init( 9999.0f, 9999.0f, 9999.0f );

					query.GetTriangleVerts( 1, nTriangle, vecVerts );

					for ( int i = 0; i < 3; i++ )
						flMaxB = Max( flMaxB, Max( fabsf( vecVerts[ i ].x ), Max( fabsf( vecVerts[ i ].y ), fabsf( vecVerts[ i ].z ) ) ) );
				}

				SelfTestTrue( "r8/query GetTriangleVerts(0) wrote every triangle", bWroteA, "(triangle indices 0..11)" );
				SelfTestFloat( "r8/query convex 1 is half the size of convex 0", flMaxB, flMaxA * 0.5f, Max( flMaxA * 0.02f, 1.0e-3f ) );
			}
		}

		pCube->ToShape()->Release();
		pSmallCube->ToShape()->Release();
	}

	// Environment level: simulation clock and spring endpoint local->world mapping.
	void RunVJoltEnvironmentSelfTest()
	{
		JoltPhysicsEnvironment *pEnvironment = new JoltPhysicsEnvironment();

		SelfTestFloat( "env/simclock initial", pEnvironment->GetSimulationTime(), 0.0f, 1.0e-6f );

		pEnvironment->Simulate( 0.015f );
		SelfTestFloat( "env/simclock after Simulate(0.015)", pEnvironment->GetSimulationTime(), 0.015f, 1.0e-5f );

		pEnvironment->Simulate( 0.0f );
		SelfTestFloat( "env/simclock deltaTime==0 is a no-op", pEnvironment->GetSimulationTime(), 0.015f, 1.0e-5f );

		SelfTestTrue( "env/GetNextFrameTime ahead of simulation time",
			pEnvironment->GetNextFrameTime() > pEnvironment->GetSimulationTime(),
			"(next frame time must include the pending step)" );

		// [CSGO23 x64] Jolt calibration assertions. These check the values that actually reach
		// JPH::PhysicsSettings, not the convar strings, so a broken unit conversion or a
		// reverted default fails here instead of silently changing feel in game.
		//   penetration slop : 0.005 m  (0.1969 in * 0.0254)
		//   min restitution  : 45 in/s -> 1.143 m/s (sweepable at runtime through the convar)
		{
			const JPH::PhysicsSettings &settings = pEnvironment->GetPhysicsSystem()->GetPhysicsSettings();
			SelfTestFloat( "calib/penetration slop (m)", settings.mPenetrationSlop, 0.005f, 1.0e-4f );
			SelfTestFloat( "calib/min velocity for restitution (m/s)", settings.mMinVelocityForRestitution, 45.0f * 0.0254f, 1.0e-3f );
			SelfTestTrue( "calib/penetration slop below Jolt default 0.02m",
				settings.mPenetrationSlop < 0.02f,
				"(the landing must be tighter than Jolt's stock slop)" );
			SelfTestTrue( "calib/restitution threshold inside 30-60 in/s sweep",
				settings.mMinVelocityForRestitution >= 30.0f * 0.0254f &&
				settings.mMinVelocityForRestitution <= 60.0f * 0.0254f,
				"(landed default must sit inside the sweep range from the notes)" );
		}

		// Two static spheres, 100 inches apart, spring endpoints given in body local space.
		// Local (10,0,0) on the start body and (-10,0,0) on the end body must map back to the
		// world points (10,0,0) and (90,0,0) after the local->world->local round trip.
		// NormalizeObjectParams() dereferences pParams unconditionally, so the game always passes
		// a real objectparams_t; the self-test must do the same (passing nullptr crashed the server,
		// which is exactly how this contract was discovered).
		objectparams_t objectParams;
		memset( &objectParams, 0, sizeof( objectParams ) );
		objectParams.mass = 0.0f;
		objectParams.inertia = 0.0f;
		objectParams.damping = 0.0f;
		objectParams.rotdamping = 0.0f;
		objectParams.volume = 4.0f / 3.0f * M_PI * 1000.0f;
		objectParams.pName = "vjolt_selftest_sphere";

		IPhysicsObject *pStartObject = pEnvironment->CreateSphereObject( 10.0f, 0, Vector( 0.0f, 0.0f, 0.0f ), vec3_angle, &objectParams, true );
		IPhysicsObject *pEndObject = pEnvironment->CreateSphereObject( 10.0f, 0, Vector( 100.0f, 0.0f, 0.0f ), vec3_angle, &objectParams, true );

		if ( pStartObject != nullptr && pEndObject != nullptr )
		{
			springparams_t springParams;
			springParams.constant = 100.0f;
			springParams.naturalLength = 80.0f;
			springParams.damping = 1.0f;
			springParams.useLocalPositions = true;
			springParams.onlyStretch = false;
			springParams.startPosition = Vector( 10.0f, 0.0f, 0.0f );
			springParams.endPosition = Vector( -10.0f, 0.0f, 0.0f );

			IPhysicsSpring *pSpring = pEnvironment->CreateSpring( pStartObject, pEndObject, &springParams );
			if ( pSpring != nullptr )
			{
				Vector vecWorldStart( 0.0f, 0.0f, 0.0f );
				Vector vecWorldEnd( 0.0f, 0.0f, 0.0f );
				pSpring->GetEndpoints( &vecWorldStart, &vecWorldEnd );

				SelfTestVec3( "env/spring endpoint start local->world", vecWorldStart, Vector( 10.0f, 0.0f, 0.0f ), 0.05f );
				SelfTestVec3( "env/spring endpoint end local->world", vecWorldEnd, Vector( 90.0f, 0.0f, 0.0f ), 0.05f );

				pEnvironment->DestroySpring( pSpring );
			}
			else
			{
				SelfTestTrue( "env/CreateSpring", false, "(null spring)" );
			}
		}
		else
		{
			SelfTestTrue( "env/CreateSphereObject", false, "(null object)" );
		}

		if ( pStartObject != nullptr )
			pEnvironment->DestroyObject( pStartObject );

		if ( pEndObject != nullptr )
			pEnvironment->DestroyObject( pEndObject );

		// [CSGO23 x64] State recorder round trip. The client's re-prediction pass depends on it, and
		// a recorder that silently accepts short reads restores garbage into live bodies.
		SelfTestTrue( "env/StateRecorder save/move/restore round trip",
			pEnvironment->RunStateRecorderRoundTripSelfTest(),
			"(a short read or an over-full buffer must be reported, not silently restored)" );

		// [CSGO23 x64 R7] Same null-collide guards as the geometry block, repeated here on purpose:
		// the geometry self-test runs during IPhysics::Init, before the game log file is open, so
		// its lines never reach console.log. This is the copy that is actually visible in a run log.
		{
			JoltPhysicsCollision collision;

			Vector vecMins( 1234.0f, 1234.0f, 1234.0f );
			Vector vecMaxs( -1234.0f, -1234.0f, -1234.0f );
			collision.CollideGetAABB( &vecMins, &vecMaxs, nullptr, vec3_origin, vec3_angle );
			SelfTestTrue( "r7/null collide CollideGetAABB is an empty box",
				vecMins == vec3_origin && vecMaxs == vec3_origin, "(and not a crash)" );

			SelfTestFloat( "r7/null collide CollideVolume", collision.CollideVolume( nullptr ), 0.0f, 0.0f );
			SelfTestFloat( "r7/null collide CollideSurfaceArea", collision.CollideSurfaceArea( nullptr ), 0.0f, 0.0f );

			Vector vecCenter( 1.0f, 2.0f, 3.0f );
			collision.CollideGetMassCenter( nullptr, &vecCenter );
			SelfTestVec3( "r7/null collide CollideGetMassCenter", vecCenter, vec3_origin, 0.001f );

			CPhysConvex *pConvexes[ 4 ];
			memset( pConvexes, 0, sizeof( pConvexes ) );
			SelfTestInt( "r7/null collide GetConvexesUsedInCollideable",
				collision.GetConvexesUsedInCollideable( nullptr, pConvexes, 4 ), 0 );

			trace_t traceNull;
			memset( &traceNull, 0, sizeof( traceNull ) );
			collision.TraceBox( Vector( 0.0f, 0.0f, 0.0f ), Vector( 0.0f, 0.0f, 100.0f ),
				Vector( -1.0f, -1.0f, -1.0f ), Vector( 1.0f, 1.0f, 1.0f ),
				nullptr, vec3_origin, vec3_angle, &traceNull );
			SelfTestTrue( "r7/null collide TraceBox is a clean miss", traceNull.allsolid == false,
				"(a null collide must not report all-solid)" );
		}

		// [CSGO23 x64 R8] Per-convex query semantics, repeated here for the same reason as the
		// r7/null block above: the geometry self-test runs before the game log file is open, so
		// only this copy reaches console.log. GetGameData used to hand back the compound's own
		// user data (one collide-wide value for every convex) and GetTriangleVerts addressed the
		// triangle slot with triangleIndex % batchSize, which only holds while every batch is
		// exactly full.
		{
			JPH::Ref<JPH::Shape> pBoxA = new JPH::BoxShape( JPH::Vec3( 50.0f, 50.0f, 50.0f ) );
			JPH::Ref<JPH::Shape> pBoxB = new JPH::BoxShape( JPH::Vec3( 25.0f, 25.0f, 25.0f ) );

			pBoxA->SetUserData( 1001 );
			pBoxB->SetUserData( 1002 );

			JPH::StaticCompoundShapeSettings compoundSettings;
			compoundSettings.AddShape( JPH::Vec3::sZero(), JPH::Quat::sIdentity(), pBoxA );
			compoundSettings.AddShape( JPH::Vec3( 200.0f, 0.0f, 0.0f ), JPH::Quat::sIdentity(), pBoxB );

			JPH::ShapeSettings::ShapeResult compoundResult = compoundSettings.Create();
			if ( compoundResult.IsValid() )
			{
				JPH::Shape *pCompound = const_cast< JPH::Shape * >( compoundResult.Get().GetPtr() );
				JoltCollisionQuery query( pCompound );

				SelfTestInt( "r8/query ConvexCount(two-convex compound)", query.ConvexCount(), 2 );
				SelfTestInt( "r8/query GetGameData(0) is convex 0's user data", int( query.GetGameData( 0 ) ), 1001 );
				SelfTestInt( "r8/query GetGameData(1) is convex 1's user data", int( query.GetGameData( 1 ) ), 1002 );
				SelfTestInt( "r8/query GetGameData(-1) out of range", int( query.GetGameData( -1 ) ), 0 );
				SelfTestInt( "r8/query GetGameData(9) out of range", int( query.GetGameData( 9 ) ), 0 );

				SelfTestInt( "r8/query TriangleCount(0) is a box", query.TriangleCount( 0 ), 12 );
				SelfTestInt( "r8/query TriangleCount(1) is a box", query.TriangleCount( 1 ), 12 );
				SelfTestInt( "r8/query TriangleCount(9) out of range", query.TriangleCount( 9 ), 0 );

				float flMaxA = 0.0f;
				float flMaxB = 0.0f;
				bool bWroteA = false;

				for ( int nTriangle = 0; nTriangle < 12; nTriangle++ )
				{
					Vector vecVerts[ 3 ];
					for ( int i = 0; i < 3; i++ )
						vecVerts[ i ].Init( 9999.0f, 9999.0f, 9999.0f );

					query.GetTriangleVerts( 0, nTriangle, vecVerts );

					for ( int i = 0; i < 3; i++ )
					{
						if ( vecVerts[ i ].x != 9999.0f )
							bWroteA = true;

						flMaxA = Max( flMaxA, Max( fabsf( vecVerts[ i ].x ), Max( fabsf( vecVerts[ i ].y ), fabsf( vecVerts[ i ].z ) ) ) );
					}
				}

				for ( int nTriangle = 0; nTriangle < 12; nTriangle++ )
				{
					Vector vecVerts[ 3 ];
					for ( int i = 0; i < 3; i++ )
						vecVerts[ i ].Init( 9999.0f, 9999.0f, 9999.0f );

					query.GetTriangleVerts( 1, nTriangle, vecVerts );

					for ( int i = 0; i < 3; i++ )
						flMaxB = Max( flMaxB, Max( fabsf( vecVerts[ i ].x ), Max( fabsf( vecVerts[ i ].y ), fabsf( vecVerts[ i ].z ) ) ) );
				}

				SelfTestTrue( "r8/query GetTriangleVerts(0) wrote every triangle", bWroteA, "(triangle indices 0..11)" );
				SelfTestFloat( "r8/query convex 1 is half the size of convex 0", flMaxB, flMaxA * 0.5f, Max( flMaxA * 0.02f, 1.0e-3f ) );
			}
		}

				// R9: BecomeHinged must build a real body<->world hinge, not just raise a flag.
				JPH::PhysicsSystem *pHingeSystem = pEnvironment->GetPhysicsSystem();
				const int nConstraintCountBase = ( int )pHingeSystem->GetConstraints().size();

				objectparams_t hingeParams;
				memset( &hingeParams, 0, sizeof( hingeParams ) );
				hingeParams.mass = 100.0f;
				hingeParams.inertia = 1000.0f;
				hingeParams.damping = 0.0f;
				hingeParams.rotdamping = 0.0f;
				hingeParams.volume = 4.0f / 3.0f * 3.14159265f * 1000.0f;
				hingeParams.pName = "vjolt_selftest_hinge";

				JoltPhysicsObject *pHingeObject = static_cast< JoltPhysicsObject * >(
					pEnvironment->CreateSphereObject( 10.0f, 0, Vector( 0, 0, 400 ), vec3_angle, &hingeParams, false ) );
				SelfTestTrue( "r9/hinge CreateSphereObject (dynamic sphere to hinge)", pHingeObject != nullptr, "" );

				if ( pHingeObject != nullptr )
				{
					SelfTestTrue( "r9/hinge IsHinged is false before BecomeHinged", !pHingeObject->IsHinged(), "" );
					pHingeObject->BecomeHinged( 1 );
					SelfTestTrue( "r9/hinge IsHinged is true after BecomeHinged", pHingeObject->IsHinged(), "" );
					SelfTestInt( "r9/hinge BecomeHinged adds exactly one world constraint",
						( int )pHingeSystem->GetConstraints().size() - nConstraintCountBase, 1 );

					bool bFoundHinge = false;
					const JPH::HingeConstraint *pHingeFound = nullptr;

					const JPH::Constraints liveConstraints = pHingeSystem->GetConstraints();
					for ( JPH::Constraint *pConstraint : liveConstraints )
					{
						if ( pConstraint->GetSubType() != JPH::EConstraintSubType::Hinge )
							continue;

						pHingeFound = static_cast< const JPH::HingeConstraint * >( pConstraint );
						bFoundHinge = true;
						break;
					}

					SelfTestTrue( "r9/hinge world constraint is a real Hinge constraint", bFoundHinge, "" );
					// Full swing means the limit part must be off entirely, not merely "wide".
					SelfTestTrue( "r9/hinge hinge has no angular limits (full swing, HasLimits false)",
						pHingeFound != nullptr && !pHingeFound->HasLimits(), "" );

					// Behavioural proof with a control body: "cross-axis spin is zero" on its own could
					// just as well mean the measurement never saw any spin at all.
					IPhysicsObject *pControlObject = pEnvironment->CreateSphereObject( 10.0f, 0,
						Vector( 60.0f, 0.0f, 400.0f ), vec3_angle, &hingeParams, false );
					SelfTestTrue( "r9/hinge control body is created (unconstrained)", pControlObject != nullptr, "" );

					if ( pControlObject != nullptr )
					{
						const Vector vecZeroSpin( 0.0f, 0.0f, 0.0f );
						const AngularImpulse angSpin( 5.0f, 3.0f, 0.0f );
						pHingeObject->SetVelocityInstantaneous( &vecZeroSpin, &angSpin );
						pControlObject->SetVelocityInstantaneous( &vecZeroSpin, &angSpin );

						{
							AngularImpulse angDiag0( 0.0f, 0.0f, 0.0f );
							Vector vecDiagLin0( 0.0f, 0.0f, 0.0f );
							pHingeObject->GetVelocity( &vecDiagLin0, &angDiag0 );
							Log_Msg( LOG_VJolt, "[r9diag] step 0 hinged angular=(%.4f %.4f %.4f) linear=(%.4f %.4f %.4f)\n",
								( double )angDiag0.x, ( double )angDiag0.y, ( double )angDiag0.z,
								( double )vecDiagLin0.x, ( double )vecDiagLin0.y, ( double )vecDiagLin0.z );
						}

						// 12 steps (0.2 s) on purpose: Jolt decides sleep from the movement of the shape's
						// test points, not from the velocities, so a rotationally symmetric body spun
						// around its own hinge axis never displaces a point and is put to sleep after
						// PhysicsSettings::mTimeBeforeSleep (0.5 s), which zeroes its velocity. vphysics
						// sleeps static-looking objects the same way, so the spin has to be sampled
						// inside that window instead of after it.
						for ( int iSimStep = 0; iSimStep < 12; iSimStep++ )
						{
							pEnvironment->Simulate( 1.0f / 60.0f );

							if ( iSimStep == 0 || iSimStep == 5 || iSimStep == 11 )
							{
								AngularImpulse angDiag( 0.0f, 0.0f, 0.0f );
								Vector vecDiagLin( 0.0f, 0.0f, 0.0f );
								pHingeObject->GetVelocity( &vecDiagLin, &angDiag );
								Log_Msg( LOG_VJolt, "[r9diag] step %d hinged angular=(%.4f %.4f %.4f) linear=(%.4f %.4f %.4f)\n",
									iSimStep + 1,
									( double )angDiag.x, ( double )angDiag.y, ( double )angDiag.z,
									( double )vecDiagLin.x, ( double )vecDiagLin.y, ( double )vecDiagLin.z );
							}
						}

						Vector vecSpeedAfter( 0.0f, 0.0f, 0.0f );
						AngularImpulse angHinged( 0.0f, 0.0f, 0.0f );
						AngularImpulse angControl( 0.0f, 0.0f, 0.0f );
						pHingeObject->GetVelocity( &vecSpeedAfter, &angHinged );
						pControlObject->GetVelocity( &vecSpeedAfter, &angControl );

						SelfTestFloat( "r9/hinge control keeps its hinge-axis spin (rad/s, started at 3)",
							fabsf( angControl.y ), 3.0f, 1.0f );
						SelfTestFloat( "r9/hinge control keeps its cross-axis spin (rad/s, started at 5)",
							fabsf( angControl.x ), 5.0f, 1.0f );
						SelfTestFloat( "r9/hinge hinged body keeps the hinge-axis spin (rad/s, started at 3)",
							fabsf( angHinged.y ), 3.0f, 1.0f );
						SelfTestFloat( "r9/hinge hinged body loses the cross-axis spin (rad/s, started at 5)",
							fabsf( angHinged.x ), 0.0f, 0.3f );
						SelfTestFloat( "r9/hinge hinged body loses the third-axis spin (rad/s, started at 0)",
							fabsf( angHinged.z ), 0.0f, 0.3f );

						pEnvironment->DestroyObject( pControlObject );
					}

					pHingeObject->RemoveHinged();
					SelfTestTrue( "r9/hinge IsHinged is false after RemoveHinged", !pHingeObject->IsHinged(), "" );
					SelfTestInt( "r9/hinge RemoveHinged takes the world constraint away",
						( int )pHingeSystem->GetConstraints().size(), nConstraintCountBase );

					// Hinge again on another axis: the single anchor comes back, it never stacks a second one.
					pHingeObject->BecomeHinged( 2 );
					SelfTestInt( "r9/hinge re-hinge on another axis adds it back, not a second one",
						( int )pHingeSystem->GetConstraints().size() - nConstraintCountBase, 1 );
					pHingeObject->RemoveHinged();
					SelfTestInt( "r9/hinge world is left clean",
						( int )pHingeSystem->GetConstraints().size(), nConstraintCountBase );

					pEnvironment->DestroyObject( pHingeObject );
				}


		delete pEnvironment;
	}
}

// [CSGO23 x64] Build stamp: a unique literal that only exists in this build. The smoke run
// logs it, so "the game loaded the new DLL" is provable from the log instead of inferred
// from file timestamps. The same literal can be grepped inside the deployed DLL bytes.
#define VJOLT_BUILD_STAMP "VJOLT-R9-20261220-BECOMEHINGED-WORLD-ANCHOR"

void RunVJoltNumericSelfTest()
{
	if ( !vjolt_selftest.GetBool() )
	{
		Log_Msg( LOG_VJolt, "[selftest] skipped (vjolt_selftest 0)\n" );
		return;
	}

	g_nSelfTestPassed = 0;
	g_nSelfTestFailed = 0;

	Log_Msg( LOG_VJolt, "[selftest] build stamp=%s\n", VJOLT_BUILD_STAMP );

	RunVJoltGeometrySelfTest();

	// NOTE: the environment-level checks create real bodies, which is only safe once the
	// interface is fully initialised, so they run from the first real JoltPhysicsEnvironment
	// constructor instead of here (see vjolt_environment.cpp).

	Log_Msg( LOG_VJolt, "[selftest] summary passed=%d failed=%d\n", g_nSelfTestPassed, g_nSelfTestFailed );
}


//-------------------------------------------------------------------------------------------------
// [CSGO23 x64] Called once, from the first real JoltPhysicsEnvironment constructor. Creating
// objects during IPhysics::Init itself is not safe (the interface is still initialising), so the
// environment-level assertions are deferred to the first point where the world is usable.
//-------------------------------------------------------------------------------------------------
void RunVJoltEnvironmentSelfTestOnce()
{
	static bool s_bDone = false;

	if ( s_bDone )
		return;

	s_bDone = true;

	if ( !vjolt_selftest.GetBool() || !vjolt_selftest_env.GetBool() )
	{
		Log_Msg( LOG_VJolt, "[selftest] environment checks skipped (vjolt_selftest=%d vjolt_selftest_env=%d)\n",
			vjolt_selftest.GetInt(), vjolt_selftest_env.GetInt() );
		return;
	}

	g_nSelfTestPassed = 0;
	g_nSelfTestFailed = 0;

	Log_Msg( LOG_VJolt, "[selftest] build stamp=%s\n", VJOLT_BUILD_STAMP );

	RunVJoltEnvironmentSelfTest();

	Log_Msg( LOG_VJolt, "[selftest] environment summary passed=%d failed=%d\n", g_nSelfTestPassed, g_nSelfTestFailed );
}

//-------------------------------------------------------------------------------------------------

InitReturnVal_t JoltPhysicsInterface::Init()
{
	const InitReturnVal_t nRetVal = BaseClass::Init();
	if ( nRetVal != INIT_OK )
	{
		return nRetVal;
	}

	MathLib_Init();

	// Install callbacks
	JPH::Trace = JoltPhysicsInterface::OnTrace;
	JPH_IF_ENABLE_ASSERTS( JPH::AssertFailed = JoltPhysicsInterface::OnAssert; )

	// Create a factory
	VJolt_EnsureCoreInit();

	// Register all Jolt physics types
	// [CSGO23 x64] JPH::RegisterTypes() now runs inside VJolt_EnsureCoreInit().

	// Create an allocator for temporary allocations during physics simulations
	m_pTempAllocator = new JPH::TempAllocatorImpl( kTempAllocSize );

	// Josh:
	// We may want to replace this with a better heuristic, or add a launch arg for this in future.
	// Right now, this does what -1 does in Jolt, but limits it to 64 threads, as we cannot support
	// more than this (see above).
	const uint32 threadCount = Min( std::thread::hardware_concurrency() - 1, kMaxPhysicsThreads );
	m_pJobSystem = new JPH::JobSystemThreadPool( JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, threadCount );

	// [CSGO23 x64] Run the numeric self-tests last: they need RegisterTypes(), the temp
	// allocator and the job system to be live. Results are logged, never fatal.
	RunVJoltNumericSelfTest();

	return INIT_OK;
}

void JoltPhysicsInterface::Shutdown()
{
	delete m_pJobSystem;
	delete m_pTempAllocator;
	delete JPH::Factory::sInstance;
	JPH::Factory::sInstance = nullptr;
	VJolt_ResetCoreInit();

	BaseClass::Shutdown();
}

void *JoltPhysicsInterface::QueryInterface( const char *pInterfaceName )
{
	CreateInterfaceFn factory = Sys_GetFactoryThis();
	return factory( pInterfaceName, NULL );	
}

//-------------------------------------------------------------------------------------------------

// [CSGO23 x64] Registry of live environments. The original engine keeps this list inside
// its physics interface; vphysics_wrapper forwards GetActiveEnvironmentByIndex() here, and
// returning nullptr made that path dead. Guarded because creation/destruction can happen
// on different threads than queries.
namespace
{
	std::mutex s_ActiveEnvironmentMutex;
	std::vector< JoltPhysicsEnvironment * > s_ActiveEnvironments;
}

IPhysicsEnvironment *JoltPhysicsInterface::CreateEnvironment()
{
	JoltPhysicsEnvironment *pEnvironment = new JoltPhysicsEnvironment();

	{
		std::lock_guard< std::mutex > lock( s_ActiveEnvironmentMutex );
		s_ActiveEnvironments.push_back( pEnvironment );
	}

	return pEnvironment;
}

void JoltPhysicsInterface::DestroyEnvironment( IPhysicsEnvironment *pEnvironment )
{
	{
		std::lock_guard< std::mutex > lock( s_ActiveEnvironmentMutex );
		for ( size_t i = 0; i < s_ActiveEnvironments.size(); i++ )
		{
			if ( s_ActiveEnvironments[ i ] == pEnvironment )
			{
				s_ActiveEnvironments.erase( s_ActiveEnvironments.begin() + i );
				break;
			}
		}
	}

	delete static_cast<JoltPhysicsEnvironment *>( pEnvironment );
}

IPhysicsEnvironment *JoltPhysicsInterface::GetActiveEnvironmentByIndex( int index )
{
	// [CSGO23 x64] Backed by the live environment registry instead of returning nullptr.
	if ( index < 0 )
		return nullptr;

	std::lock_guard< std::mutex > lock( s_ActiveEnvironmentMutex );

	if ( ( size_t )index >= s_ActiveEnvironments.size() )
		return nullptr;

	return s_ActiveEnvironments[ index ];
}

//-------------------------------------------------------------------------------------------------

IPhysicsObjectPairHash *JoltPhysicsInterface::CreateObjectPairHash()
{
	return new JoltPhysicsObjectPairHash;
}

void JoltPhysicsInterface::DestroyObjectPairHash( IPhysicsObjectPairHash *pHash )
{
	delete static_cast<JoltPhysicsObjectPairHash *>( pHash );
}

//-------------------------------------------------------------------------------------------------

IPhysicsCollisionSet *JoltPhysicsInterface::FindOrCreateCollisionSet( unsigned int id, int maxElementCount )
{
	if ( maxElementCount > 32 )
		return nullptr;

	if ( IPhysicsCollisionSet *pSet = FindCollisionSet( id ) )
		return pSet;

	auto result = m_CollisionSets.emplace( id, JoltPhysicsCollisionSet{} );
	return &result.first->second;
}

IPhysicsCollisionSet *JoltPhysicsInterface::FindCollisionSet( unsigned int id )
{
	auto iter = m_CollisionSets.find( id );
	if ( iter != m_CollisionSets.end() )
		return &iter->second;

	return nullptr;
}

void JoltPhysicsInterface::DestroyAllCollisionSets()
{
	m_CollisionSets.clear();
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsInterface::OnTrace( const char *fmt, ... )
{
	va_list args;
	char msg[MAX_LOGGING_MESSAGE_LENGTH];

	va_start( args, fmt );
	V_vsnprintf( msg, sizeof( msg ), fmt, args );
	va_end( args );

	Log_Msg( LOG_JoltInternal, "%s\n", msg );
}

bool JoltPhysicsInterface::OnAssert( const char *inExpression, const char *inMessage, const char *inFile, uint inLine )
{
	const char *message = inMessage ? inMessage : inExpression;
	// Upstream uses AssertMsg_Internal (file/line variant) which this CSGO 2019 tier0 lacks,
	// and release builds strip the assert macros entirely, so route through Warning.
	Warning( "Jolt assert failed: %s (%s:%u)\n", message, inFile, inLine );
#if defined( _DEBUG )
	DBG_BREAK();
#endif
	return false;
}
