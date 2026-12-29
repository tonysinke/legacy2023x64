
#include "cbase.h"

#include "vjolt_querymodel.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-------------------------------------------------------------------------------------------------

JoltCollisionQuery::JoltCollisionQuery( JPH::Shape *pShape )
	: m_pShape ( pShape )
{
}

//-------------------------------------------------------------------------------------------------

int JoltCollisionQuery::ConvexCount()
{
	const JPH::StaticCompoundShape *pCompoundShape = GetCompoundShape( m_pShape );
	if ( pCompoundShape )
		return int( pCompoundShape->GetNumSubShapes() );

	// If we aren't a compound shape, then we have one.
	return 1;
}

int JoltCollisionQuery::TriangleCount( int convexIndex )
{
	return ActOnSubShape<int, JPH::Shape>( m_pShape, convexIndex, []( const JPH::Shape* pShape ) -> int
	{
		JPH::Shape::Stats stats = pShape->GetStats();
		return stats.mNumTriangles;
	} );
}

//-------------------------------------------------------------------------------------------------

unsigned int JoltCollisionQuery::GetGameData( int convexIndex )
{
	// [CSGO23 x64] Raw IVP stored the client data per convex; Jolt stores it on the sub
	// shape's user data (set through SetConvexGameData). Reading the compound's own user data
	// here returned one collide-wide value for every convex, so resolve the requested convex
	// first. Out-of-range convexes come back as 0 from ActOnSubShape.
	return ActOnSubShape<unsigned int, JPH::Shape>( m_pShape, convexIndex, []( const JPH::Shape* pShape ) -> unsigned int
	{
		return static_cast< unsigned int >( pShape->GetUserData() );
	} );
}

//-------------------------------------------------------------------------------------------------

void JoltCollisionQuery::GetTriangleVerts( int convexIndex, int triangleIndex, Vector *verts )
{
	ActOnSubShape<int, JPH::Shape>( m_pShape, convexIndex, [&]( const JPH::Shape* pShape ) -> int
	{
		static constexpr int kRequestedTriangles = 2048;

		JPH::Shape::GetTrianglesContext ctx;
		pShape->GetTrianglesStart( ctx, JPH::AABox::sBiggest(), JPH::Vec3::sZero(), JPH::Quat::sIdentity(), JPH::Vec3( 1.0f, 1.0f, 1.0f ) );
		int i = 0;
		for ( ;; )
		{
			JPH::Float3 vertices[ kRequestedTriangles * 3 ];
			int count = pShape->GetTrianglesNext( ctx, kRequestedTriangles, vertices, nullptr /* materials */ );
			if ( count == 0 )
				break;

			if ( triangleIndex >= i && triangleIndex < i + count )
			{
				// [CSGO23 x64] The triangle's slot inside this batch is (triangleIndex - i), not
				// triangleIndex % kRequestedTriangles: Jolt is free to return a short batch, and
				// a short batch would have shifted every later triangle's vertex lookup.
				const int nLocalTriangle = triangleIndex - i;
				verts[ 0 ] = JoltToSource::Distance( vertices[ nLocalTriangle * 3 + 0 ] );
				verts[ 1 ] = JoltToSource::Distance( vertices[ nLocalTriangle * 3 + 1 ] );
				verts[ 2 ] = JoltToSource::Distance( vertices[ nLocalTriangle * 3 + 2 ] );
				return 0;
			}

			// Advance by the number of triangles actually produced, for the same reason.
			i += count;
		}

		return 1;
	} );

}

// [CSGO23 x64] Jolt shapes are immutable and carry no per-triangle payload, so the
// ICollisionQuery material mapping is kept in a side table owned by the query object.
// The table is laid out convex-by-convex, matching the triangle numbering that
// GetTriangleVerts()/TriangleCount() expose, and is grown lazily on the first write.
int JoltCollisionQuery::MaterialIndexTableOffset( int convexIndex ) const
{
	JoltCollisionQuery *pThis = const_cast< JoltCollisionQuery * >( this );

	if ( convexIndex < 0 || convexIndex >= pThis->ConvexCount() )
		return -1;

	int nOffset = 0;
	for ( int i = 0; i < convexIndex; i++ )
		nOffset += pThis->TriangleCount( i );

	return nOffset;
}

void JoltCollisionQuery::SetTriangleVerts( int convexIndex, int triangleIndex, const Vector *verts )
{
	// [CSGO23 x64] Writing triangle vertices would require rebuilding the Jolt shape, which
	// every caller of this interface (studiomdl-side vertex welding) does not expect, and the
	// shape is shared with every collideable built from it. Kept as an explicit, logged no-op
	// instead of a silent one. The triangle data itself stays readable via GetTriangleVerts().
	Log_Msg( LOG_VJolt, "[vjolt] SetTriangleVerts(convex=%d tri=%d) ignored: Jolt shapes are immutable\n",
		convexIndex, triangleIndex );
}

//-------------------------------------------------------------------------------------------------

int JoltCollisionQuery::GetTriangleMaterialIndex( int convexIndex, int triangleIndex )
{
	if ( triangleIndex < 0 || triangleIndex >= TriangleCount( convexIndex ) )
		return 0;

	const int nOffset = MaterialIndexTableOffset( convexIndex );
	if ( nOffset < 0 )
		return 0;

	const int nIndex = nOffset + triangleIndex;
	if ( nIndex >= m_TriangleMaterialIndices.Count() )
		return 0; // Never written: Source treats 0 as the default material.

	return m_TriangleMaterialIndices[ nIndex ];
}

void JoltCollisionQuery::SetTriangleMaterialIndex( int convexIndex, int triangleIndex, int index7bits )
{
	if ( triangleIndex < 0 || triangleIndex >= TriangleCount( convexIndex ) )
		return;

	const int nOffset = MaterialIndexTableOffset( convexIndex );
	if ( nOffset < 0 )
		return;

	const int nIndex = nOffset + triangleIndex;
	if ( nIndex >= m_TriangleMaterialIndices.Count() )
		m_TriangleMaterialIndices.InsertMultipleBefore( m_TriangleMaterialIndices.Count(), nIndex + 1 - m_TriangleMaterialIndices.Count(), 0 );

	m_TriangleMaterialIndices[ nIndex ] = index7bits & 0x7f;
}

//-------------------------------------------------------------------------------------------------
