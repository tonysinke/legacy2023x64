
#pragma once

class JoltCollisionQuery final : public ICollisionQuery
{
public:
	JoltCollisionQuery( JPH::Shape *pShape );

	int				ConvexCount() override;
	int				TriangleCount( int convexIndex ) override;

	unsigned int	GetGameData( int convexIndex ) override;

	void			GetTriangleVerts( int convexIndex, int triangleIndex, Vector *verts ) override;
	void			SetTriangleVerts( int convexIndex, int triangleIndex, const Vector *verts ) override;
	
	int				GetTriangleMaterialIndex( int convexIndex, int triangleIndex ) override;
	void			SetTriangleMaterialIndex( int convexIndex, int triangleIndex, int index7bits ) override;

private:

	// [CSGO23 x64] Jolt shapes do not carry per-triangle user data, so the 7-bit material
	// indices live in a side table owned by the query, laid out convex-by-convex in the same
	// order GetTriangleVerts() reports triangles. Grown lazily on the first write.
	int				MaterialIndexTableOffset( int convexIndex ) const;
	CUtlVector<int>	m_TriangleMaterialIndices;

	JPH::Ref<JPH::Shape> m_pShape;
};
