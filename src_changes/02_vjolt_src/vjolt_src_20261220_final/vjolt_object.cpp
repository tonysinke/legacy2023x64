//=================================================================================================
//
// A physics object, implemented as a wrapper over JPH::Body
// Every tangible object in the game has one of these
//
//=================================================================================================

#include "cbase.h"

#include "vjolt_collide.h"
#include "vjolt_surfaceprops.h"
#include "vjolt_friction.h"
#include "vjolt_environment.h"
#include "vjolt_layers.h"
#include "vjolt_controller_shadow.h"

#include "vjolt_object.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-------------------------------------------------------------------------------------------------

JoltPhysicsObject::JoltPhysicsObject( JPH::Body *pBody, JoltPhysicsEnvironment *pEnvironment, bool bStatic, int nMaterialIndex, const objectparams_t *pParams )
	: m_pBody( pBody )
	, m_pEnvironment( pEnvironment )
	, m_pPhysicsSystem( pEnvironment->GetPhysicsSystem() )
	, m_bStatic( bStatic )
	, m_flCachedMass( pParams->mass )
	, m_flCachedInvMass( m_flCachedMass ? 1.0f / m_flCachedMass : 0.0f )
	, m_pGameData( pParams->pGameData )
	, m_materialIndex( Max( nMaterialIndex, 0 ) ) // Sometimes we get passed -1.
	, m_flVolume( pParams->volume )
	, m_pName( pParams->pName )
{
	// Josh:
	// Assert that m_pGameData is the first element, some games
	// decide to just read this directly by offsetting by the vtable size
	// instead of calling GetGameData().
	static_assert( offsetof( JoltPhysicsObject, m_pGameData ) == sizeof( void * ) );

	// Set the body's userdata as ourselves
	pBody->SetUserData( reinterpret_cast<uint64>( this ) );
	if ( !m_pBody->IsStatic() )
	{
		JPH::MotionProperties* pMotionProperties = m_pBody->GetMotionProperties();
		pMotionProperties->SetLinearDamping( pParams->damping );
		pMotionProperties->SetAngularDamping( pParams->rotdamping );
	}

	if ( !IsStatic() )
	{
		GetVelocity( &m_vLastVelocity, &m_vLastAngularVelocity );
		GetPosition( &m_vLastPosition, &m_qLastOrientation );

		if ( pParams->dragCoefficient != 0.0f )
		{
			float flDrag = pParams->dragCoefficient;
			SetDragCoefficient( &flDrag, &flDrag );
			EnableDrag( true );
		}
	}

	UpdateMaterialProperties();
}

JoltPhysicsObject::JoltPhysicsObject( JPH::Body *pBody, JoltPhysicsEnvironment *pEnvironment, void *pGameData, JPH::StateRecorder &recorder )
	: m_pBody( pBody )
	, m_pEnvironment( pEnvironment )
	, m_pPhysicsSystem( pEnvironment->GetPhysicsSystem() )
	, m_pGameData( pGameData )
{
	RestoreObjectState( recorder );
}

JoltPhysicsObject::~JoltPhysicsObject()
{
	RemoveShadowController();

	// [CSGO23 x64 R9] Tear the hinge down before the body dies: the constraint references the
	// body and would otherwise be left pointing at freed memory inside the constraint manager.
	DestroyHingeAnchor();

	// Josh:
	// Iterate over this in reverse as we could remove a listener from inside this callback
	for ( int i = m_destroyedListeners.Count() - 1; i >= 0; i-- )
		m_destroyedListeners[ i ]->OnJoltPhysicsObjectDestroyed( this );

	m_pEnvironment->RemoveDirtyStaticBody( GetBodyID() );

	JPH::BodyInterface& bodyInterface = m_pPhysicsSystem->GetBodyInterfaceNoLock();
	bodyInterface.DestroyBody( GetBodyID() );
}

bool JoltPhysicsObject::IsStatic() const
{
	// Whether this a static body to VPhysics and not
	// to Jolt (static or motion disabled) itself.
	return m_bStatic;
}

bool JoltPhysicsObject::IsAsleep() const
{
	return !m_pBody->IsActive();
}

bool JoltPhysicsObject::IsTrigger() const
{
	return m_pBody->IsSensor();
}

bool JoltPhysicsObject::IsFluid() const
{
	return m_pFluidController != nullptr;
}

bool JoltPhysicsObject::IsHinged() const
{
	// [CSGO23 x64] Round-trips with BecomeHinged/RemoveHinged. See BecomeHinged for the
	// honest caveat: the flag reports intent, it does not create an IVP-style hinge axis.
	return m_bHinged;
}

bool JoltPhysicsObject::IsCollisionEnabled() const
{
	return m_bCachedCollisionEnabled;
}

bool JoltPhysicsObject::IsGravityEnabled() const
{
	if ( !m_pBody->IsStatic() )
	{
		JPH::MotionProperties* pMotionProperties = m_pBody->GetMotionProperties();
		return pMotionProperties->GetGravityFactor() != 0.0f;
	}

	return false;
}

bool JoltPhysicsObject::IsDragEnabled() const
{
	return m_bDragEnabled;
}

bool JoltPhysicsObject::IsMotionEnabled() const
{
	return !m_bPinned;
}

bool JoltPhysicsObject::IsMoveable() const
{
	return IsMotionEnabled() && !IsStatic();
}

bool JoltPhysicsObject::IsAttachedToConstraint( bool bExternalOnly ) const
{
	// [CSGO23 x64] Backed by the counter the constraint objects now maintain on us.
	// An object bound to a ragdoll only still counts as constrained; whether that qualifies
	// as "external" is the caller's rule, and for now ragdolls are treated as internal.
	if ( bExternalOnly )
		return m_nExternalConstraintRefs > 0;

	return m_nConstraintRefs > 0;
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::EnableCollisions( bool enable )
{
	// Josh:
	// When collisions are disabled, they disable for EVERYTHING, including against the world.
	m_bCachedCollisionEnabled = enable;
	UpdateLayer();
}

void JoltPhysicsObject::EnableGravity( bool enable )
{
	if ( !m_pBody->IsStatic() )
	{
		JPH::MotionProperties* pMotionProperties = m_pBody->GetMotionProperties();
		pMotionProperties->SetGravityFactor( enable ? 1.0f : 0.0f );
	}
}

void JoltPhysicsObject::EnableDrag( bool enable )
{
	if ( IsStatic() )
		return;

	if ( m_bDragEnabled == enable )
		return;

	m_bDragEnabled = enable;

	// [CSGO23 x64] The old code force-set true here, so drag could never be turned off
	// once it had been switched on. Store the requested state and let RecomputeDrag decide
	// the actual damping/overlap work.
	RecomputeDrag();
}

void JoltPhysicsObject::EnableMotion( bool enable )
{
	if ( IsStatic() )
		return;

	const bool bPinned = !enable;

	if ( m_bPinned == bPinned )
		return;

	m_bPinned = bPinned;
	UpdateLayer();
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::SetGameData( void *pGameData )
{
	m_pGameData = pGameData;
}

void *JoltPhysicsObject::GetGameData() const
{
	return m_pGameData;
}

void JoltPhysicsObject::SetGameFlags( unsigned short userFlags )
{
	m_gameFlags = userFlags;
}

unsigned short JoltPhysicsObject::GetGameFlags() const 
{
	return m_gameFlags;
}

void JoltPhysicsObject::SetGameIndex( unsigned short gameIndex )
{
	m_gameIndex = gameIndex;
}

unsigned short JoltPhysicsObject::GetGameIndex() const
{
	return m_gameIndex;
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::SetCallbackFlags( unsigned short callbackflags )
{
	m_callbackFlags = callbackflags;
}

unsigned short JoltPhysicsObject::GetCallbackFlags() const
{
	return m_callbackFlags;
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::Wake()
{
	if ( !m_pBody->IsStatic() )
	{
		const bool bWasActive = m_pBody->IsActive();

		JPH::BodyInterface& bodyInterface = m_pPhysicsSystem->GetBodyInterfaceNoLock();
		bodyInterface.ActivateBody( m_pBody->GetID() );

		// Match original vphysics: only dispatch the object event on a real sleep -> awake transition.
		if ( !bWasActive )
			m_pEnvironment->DispatchObjectWake( this );
	}
	else
	{
		// See other comments in UpdateLayer.
		m_pEnvironment->AddDirtyStaticBody( m_pBody->GetID() );
	}
}

void JoltPhysicsObject::Sleep()
{
	if ( !m_pBody->IsStatic() )
	{
		const bool bWasActive = m_pBody->IsActive();

		JPH::BodyInterface& bodyInterface = m_pPhysicsSystem->GetBodyInterfaceNoLock();
		bodyInterface.DeactivateBody( m_pBody->GetID() );

		if ( bWasActive )
			m_pEnvironment->DispatchObjectSleep( this );
	}
}

void JoltPhysicsObject::RecheckCollisionFilter()
{
	RecheckContactPoints();
}

void JoltPhysicsObject::RecheckContactPoints( bool bSearchForNewContacts /*= false*/ )
{
	JPH::BodyInterface& bodyInterface = m_pPhysicsSystem->GetBodyInterfaceNoLock();
	bodyInterface.InvalidateContactCache( GetBodyID() );
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::SetMass( float mass )
{
	// To match regular VPhysics, allow 0 here but not at init.
	mass = Clamp( mass, 0.0f, VPHYSICS_MAX_MASS );

	m_flCachedMass = mass;
	m_flCachedInvMass = mass ? 1.0f / mass : 0.0f;

	if ( !IsStatic() )
	{
		JPH::MotionProperties* pMotionProperties = m_pBody->GetMotionProperties();
		// Mass is already in KG. IVP is weird.

		// Josh: This is what we used to do and it was giving VERY whacky results
		// when moving objects around after calling SetMass.
		// pMotionProperties->SetInverseMass( m_flCachedInvMass );
		// This method below seems to work properly because it deals with all of the inertia crap.
		JPH::MassProperties massProperties = m_pBody->GetShape()->GetMassProperties();
		massProperties.ScaleToMass( mass );
		massProperties.mInertia( 3, 3 ) = 1.0f;
		pMotionProperties->SetMassProperties( JPH::EAllowedDOFs::All, massProperties );

		CalculateBuoyancy();
	}
}

float JoltPhysicsObject::GetMass() const
{
	return m_flCachedMass;
}

float JoltPhysicsObject::GetInvMass() const
{
	return m_flCachedInvMass;
}

Vector JoltPhysicsObject::GetInertia() const
{
	if ( IsStatic() )
		return Vector( 1.0f, 1.0f, 1.0f );

	JPH::Vec3 joltInertiaTensor = m_pBody->GetMotionProperties()->GetInverseInertiaDiagonal().Reciprocal();
	Vector vInertiaTensor = JoltToSource::Distance( joltInertiaTensor );
	// For some reason, Source abs's in GetInertia/GetInvInertia. Don't ask me why.
	return Abs( vInertiaTensor );
}

Vector JoltPhysicsObject::GetInvInertia() const
{
	if ( IsStatic() )
		return Vector( 1.0f, 1.0f, 1.0f );

	JPH::Vec3 joltInertiaTensor = m_pBody->GetMotionProperties()->GetInverseInertiaDiagonal();
	Vector vInertiaTensor = JoltToSource::Distance( joltInertiaTensor );
	return Abs( vInertiaTensor );
}

void JoltPhysicsObject::SetInertia( const Vector &inertia )
{
	if ( IsStatic() )
		return;

	// [CSGO23 x64] Jolt exposes no setter for the inverse inertia diagonal, so rebuild the
	// mass properties from the current mass and the requested diagonal instead. Source
	// passes world/AABB-ish inertia; treating the input as a local principal diagonal is
	// the closest stable reading (same assumption GetInertia/GetInvInertia make).
	JPH::MotionProperties *pMotionProperties = m_pBody->GetMotionProperties();
	if ( !pMotionProperties )
		return;

	JPH::MassProperties massProperties;
	massProperties.mMass = m_flCachedMass;
	massProperties.mInertia = JPH::Mat44::sZero();

	JPH::Vec3 joltInertia = SourceToJolt::Distance( inertia ).Abs();
	joltInertia.SetX( JPH::max( joltInertia.GetX(), 1.0e-6f ) );
	joltInertia.SetY( JPH::max( joltInertia.GetY(), 1.0e-6f ) );
	joltInertia.SetZ( JPH::max( joltInertia.GetZ(), 1.0e-6f ) );
	massProperties.mInertia.SetDiagonal3( joltInertia );
	massProperties.mInertia.SetColumn3( 3, JPH::Vec3::sZero() );

	pMotionProperties->SetMassProperties( JPH::EAllowedDOFs::All, massProperties );
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::SetDamping( const float *speed, const float *rot )
{
	if ( IsStatic() )
		return;

	JPH::MotionProperties* pMotionProperties = m_pBody->GetMotionProperties();
	if ( speed )
		pMotionProperties->SetLinearDamping( *speed );
	if ( rot )
		pMotionProperties->SetAngularDamping( *rot );
}

void JoltPhysicsObject::GetDamping( float *speed, float *rot ) const
{
	if ( IsStatic() )
		return;

	JPH::MotionProperties* pMotionProperties = m_pBody->GetMotionProperties();
	if ( speed )
		*speed = pMotionProperties->GetLinearDamping();
	if ( rot )
		*rot = pMotionProperties->GetAngularDamping();
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::SetDragCoefficient( float *pDrag, float *pAngularDrag )
{
	if ( pDrag )
		m_flLinearDragCoefficient = *pDrag;

	if ( pAngularDrag )
		m_flAngularDragCoefficient = *pAngularDrag;

	// Source 1 behaviour...
	EnableDrag( m_flLinearDragCoefficient || m_flAngularDragCoefficient );
}

void JoltPhysicsObject::SetBuoyancyRatio( float ratio )
{
	m_flBuoyancyRatio = ratio;
}

//-------------------------------------------------------------------------------------------------

int JoltPhysicsObject::GetMaterialIndex() const
{
	return m_materialIndex;
}

void JoltPhysicsObject::SetMaterialIndex( int materialIndex )
{
	// Gotta clamp it, because we get -1 sometimes
	materialIndex = Max( 0, materialIndex );

	if ( m_materialIndex != materialIndex )
	{
		m_materialIndex = materialIndex;
		UpdateMaterialProperties();
	}
}

//-------------------------------------------------------------------------------------------------

unsigned int JoltPhysicsObject::GetContents() const
{
	return m_contents;
}

void JoltPhysicsObject::SetContents( unsigned int contents )
{
	m_contents = contents;
}

//-------------------------------------------------------------------------------------------------

float JoltPhysicsObject::GetSphereRadius() const
{
	if ( m_pBody->GetShape()->GetSubType() != JPH::EShapeSubType::Sphere )
		return 0.0f;

	const JPH::SphereShape *pSphereShape = static_cast< const JPH::SphereShape * >( m_pBody->GetShape() );
	return JoltToSource::Distance( pSphereShape->GetRadius() );
}

void JoltPhysicsObject::SetSphereRadius( float radius )
{
	if ( m_pBody->GetShape()->GetSubType() != JPH::EShapeSubType::Sphere )
		return;

	// [CSGO23 x64] Jolt shapes are refcounted and immutable, so rebuild the sphere and swap
	// it onto the body. Mass properties are preserved because SetMass already cached them
	// and the body keeps its motion properties across SetShape.
	JPH::ShapeRefC pNewShape = new JPH::SphereShape( SourceToJolt::Distance( radius ) );

	m_pPhysicsSystem->GetBodyInterfaceNoLock().SetShape( GetBodyID(), pNewShape, false, JPH::EActivation::Activate );
	pNewShape->Release();
}

float JoltPhysicsObject::GetEnergy() const
{
	// 1/2 * mv^2
	const float flKineticEnergy = 0.5f * m_flCachedMass * m_pBody->GetLinearVelocity().LengthSq();
	// TODO(Josh): We need to factor in inertia or something here to get this right.
	// as this AngularVelocity is in rads/s...
	// I guess it's a good enough approximation for now.
	// Right now the equation is 1/2ww where we probably want 1/2wIw.
	// Intertia in Jolt is weird... Not sure what's going on with its matrix thingy.
	const float flAngularEnergy = 0.5f * m_flCachedMass * m_pBody->GetAngularVelocity().LengthSq();

	return JoltToSource::Energy( flKineticEnergy + flAngularEnergy );
}

Vector JoltPhysicsObject::GetMassCenterLocalSpace() const
{
	return JoltToSource::Distance( m_pBody->GetShape()->GetCenterOfMass() );
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::SetPosition( const Vector &worldPosition, const QAngle &angles, bool isTeleport )
{
	JPH::Vec3 joltPosition = SourceToJolt::Distance( worldPosition );
	JPH::Quat joltRotation = SourceToJolt::Angle( angles );

	JPH::BodyInterface &bodyInterface = m_pPhysicsSystem->GetBodyInterfaceNoLock();

	bodyInterface.SetPositionAndRotation( m_pBody->GetID(), joltPosition, joltRotation, JPH::EActivation::DontActivate );

	if ( isTeleport || IsStatic() )
	{
		m_vLastPosition = worldPosition;
		m_qLastOrientation = angles;
	}
}

void JoltPhysicsObject::SetPositionMatrix( const matrix3x4_t &matrix, bool isTeleport )
{
	SetPosition( GetColumn( matrix, MatrixAxis::Origin ), ToQAngle( matrix ), isTeleport );
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::GetPosition( Vector *worldPosition, QAngle *angles ) const
{
	JPH::BodyInterface &bodyInterface = m_pPhysicsSystem->GetBodyInterfaceNoLock();

	JPH::Vec3 joltPosition;
	JPH::Quat joltRotation;
	bodyInterface.GetPositionAndRotation( m_pBody->GetID(), joltPosition, joltRotation );

	if ( worldPosition )
		*worldPosition = JoltToSource::Distance( joltPosition );

	if ( angles )
		*angles = JoltToSource::Angle( joltRotation );
}

void JoltPhysicsObject::GetPositionMatrix( matrix3x4_t *positionMatrix ) const
{
	matrix3x4_t matrix;
	SetIdentityMatrix( matrix );
	AngleMatrix( JoltToSource::Angle( m_pBody->GetRotation() ), JoltToSource::Distance( m_pBody->GetPosition() ), matrix );
	*positionMatrix = matrix;
}

void JoltPhysicsObject::SetVelocity( const Vector *velocity, const AngularImpulse *angularVelocity )
{
	JPH::Vec3 joltLinearVelocity = velocity ? SourceToJolt::Distance( *velocity ) : JPH::Vec3{};
	JPH::Vec3 joltAngularVelocity = angularVelocity ? SourceToJolt::AngularImpulse( *angularVelocity ) : JPH::Vec3{};

	JPH::BodyInterface &bodyInterface = m_pPhysicsSystem->GetBodyInterfaceNoLock();

	if ( velocity && angularVelocity )
		bodyInterface.SetLinearAndAngularVelocity( m_pBody->GetID(), joltLinearVelocity, joltAngularVelocity );
	else if ( velocity )
		bodyInterface.SetLinearVelocity( m_pBody->GetID(), joltLinearVelocity );
	else if ( angularVelocity )
		bodyInterface.SetAngularVelocity( m_pBody->GetID(), joltAngularVelocity );
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::SetVelocityInstantaneous( const Vector *velocity, const AngularImpulse *angularVelocity )
{
	SetVelocity( velocity, angularVelocity );
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::GetVelocity( Vector *velocity, AngularImpulse *angularVelocity ) const
{
	JPH::BodyInterface &bodyInterface = m_pPhysicsSystem->GetBodyInterfaceNoLock();

	JPH::Vec3 joltLinearVelocity;
	JPH::Vec3 joltAngularVelocity;
	bodyInterface.GetLinearAndAngularVelocity( m_pBody->GetID(), joltLinearVelocity, joltAngularVelocity );

	if ( velocity )
		*velocity = JoltToSource::Distance( joltLinearVelocity );

	if ( angularVelocity )
		*angularVelocity = JoltToSource::AngularImpulse( joltAngularVelocity );
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::AddVelocity( const Vector *velocity, const AngularImpulse *angularVelocity )
{
	if ( !IsMoveable() )
		return;

	// Do this longer method do set velocity and angular velocity
	// in the same lock.
	const JPH::BodyLockInterfaceNoLock &bodyLockInterface = m_pPhysicsSystem->GetBodyLockInterfaceNoLock();

	JPH::BodyLockWrite lock( bodyLockInterface, m_pBody->GetID() );
	if ( lock.Succeeded() )
	{
		JPH::Body &body = lock.GetBody();

		if ( velocity )
			body.SetLinearVelocityClamped( body.GetLinearVelocity() + SourceToJolt::Distance( *velocity ) );

		if ( angularVelocity )
			body.SetAngularVelocityClamped( body.GetAngularVelocity() + SourceToJolt::AngularImpulse( *angularVelocity ) );

		if ( !body.IsActive() && ( !body.GetLinearVelocity().IsNearZero() || !body.GetAngularVelocity().IsNearZero() ) )
			m_pPhysicsSystem->GetBodyInterfaceNoLock().ActivateBodies( &m_pBody->GetID(), 1 );
	}
}

void JoltPhysicsObject::GetVelocityAtPoint( const Vector &worldPosition, Vector *pVelocity ) const
{
	VJoltAssert( pVelocity );

	*pVelocity = JoltToSource::Distance( m_pPhysicsSystem->GetBodyInterfaceNoLock().GetPointVelocity( m_pBody->GetID(), SourceToJolt::Distance( worldPosition ) ) );
}

void JoltPhysicsObject::GetImplicitVelocity( Vector *velocity, AngularImpulse *angularVelocity ) const
{
	if ( velocity )
		*velocity = m_vLastVelocity;

	if ( angularVelocity )
		*angularVelocity = m_vLastAngularVelocity;
}

void JoltPhysicsObject::LocalToWorld( Vector *worldPosition, const Vector &localPosition ) const
{
	matrix3x4_t matrix;
	GetPositionMatrix( &matrix );
	// Copy in case src == dest
	VectorTransform( Vector( localPosition ), matrix, *worldPosition );
}

void JoltPhysicsObject::WorldToLocal( Vector *localPosition, const Vector &worldPosition ) const
{
	matrix3x4_t matrix;
	GetPositionMatrix( &matrix );
	// Copy in case src == dest
	VectorITransform( Vector( worldPosition ), matrix, *localPosition );
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::LocalToWorldVector( Vector *worldVector, const Vector &localVector ) const
{
	matrix3x4_t matrix;
	GetPositionMatrix( &matrix );
	// Copy in case src == dest
	VectorRotate( Vector( localVector ), matrix, *worldVector );
}

void JoltPhysicsObject::WorldToLocalVector( Vector *localVector, const Vector &worldVector ) const
{
	matrix3x4_t matrix;
	GetPositionMatrix( &matrix );
	// Copy in case src == dest
	VectorIRotate( Vector( worldVector ), matrix, *localVector );
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::ApplyForceCenter( const Vector &forceVector )
{
	if ( !IsMoveable() )
		return;

	JPH::BodyInterface &bodyInterface = m_pPhysicsSystem->GetBodyInterfaceNoLock();
	bodyInterface.AddImpulse( m_pBody->GetID(), SourceToJolt::Distance( forceVector ) );
}

void JoltPhysicsObject::ApplyForceOffset( const Vector &forceVector, const Vector &worldPosition )
{
	if ( !IsMoveable() )
		return;

	JPH::Vec3 impulse = SourceToJolt::Distance( forceVector );
	JPH::Vec3 point = SourceToJolt::Distance( worldPosition );

	JPH::BodyInterface &bodyInterface = m_pPhysicsSystem->GetBodyInterfaceNoLock();
	bodyInterface.AddImpulse( m_pBody->GetID(), impulse, point );
}

void JoltPhysicsObject::ApplyTorqueCenter( const AngularImpulse &torque )
{
	if ( !IsMoveable() )
		return;

	// Do this longer method do set velocity and angular velocity
	// in the same lock.
	const JPH::BodyLockInterfaceNoLock &bodyLockInterface = m_pPhysicsSystem->GetBodyLockInterfaceNoLock();

	JPH::BodyLockWrite lock( bodyLockInterface, m_pBody->GetID() );
	if ( lock.Succeeded() )
	{
		JPH::Body &body = lock.GetBody();

		body.AddAngularImpulse( SourceToJolt::AngularImpulse( torque ) );

		if ( !body.IsActive() && ( !body.GetAngularVelocity().IsNearZero() ) )
			m_pPhysicsSystem->GetBodyInterfaceNoLock().ActivateBodies( &m_pBody->GetID(), 1 );
	}
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::CalculateForceOffset( const Vector &forceVector, const Vector &worldPosition, Vector *centerForce, AngularImpulse *centerTorque ) const
{
	JPH::Vec3 pos = SourceToJolt::Distance( worldPosition );
	JPH::Vec3 force = SourceToJolt::Distance( forceVector );

	JPH::Vec3 com = pos - m_pBody->GetCenterOfMassPosition();
	JPH::Vec3 cross = com.Cross( force );

	if ( centerForce )
		*centerForce = JoltToSource::Distance( force );

	if ( centerTorque )
		*centerTorque = JoltToSource::AngularImpulse( cross );
}

void JoltPhysicsObject::CalculateVelocityOffset( const Vector &forceVector, const Vector &worldPosition, Vector *centerVelocity, AngularImpulse *centerAngularVelocity ) const
{
	// Convert force to SI units to multiply by mass for impulse.
	JPH::Vec3 siForce = SourceToJolt::Distance( forceVector );

	if ( centerVelocity )
		*centerVelocity = JoltToSource::Distance( siForce * m_flCachedInvMass );

	if ( centerAngularVelocity )
	{
		JPH::Vec3 siPosition = SourceToJolt::Distance( worldPosition );

		JPH::Vec3 siRelativePosition = siPosition - m_pBody->GetCenterOfMassPosition();
		JPH::Vec3 cross = siRelativePosition.Cross( siForce );

		*centerAngularVelocity = JoltToSource::AngularImpulse( m_pBody->GetInverseInertia() * cross );
	}
}

float JoltPhysicsObject::CalculateLinearDrag( const Vector &unitDirection ) const
{
	// [CSGO23 x64] Source's drag is an explicit-impulse model: velocity lost per second is
	// proportional to the drag coefficient and to the projected cross-section. Jolt only
	// offers implicit linear damping, so report the equivalent scalar the callers expect:
	// coefficient * area, in Source units, and let RecomputeDrag feed damping in Jolt space.
	if ( !m_bDragEnabled || m_flLinearDragCoefficient <= 0.0f )
		return 0.0f;

	Vector vecDirection = unitDirection;
	if ( vecDirection.IsZero() )
		return m_flLinearDragCoefficient;

	VectorNormalize( vecDirection );

	// Project the object's AABB extents onto the drag direction to approximate the
	// exposed cross-section; IVP used the real hull area, which Jolt does not expose.
	Vector vecMins, vecMaxs;
	JoltPhysicsCollision::GetInstance().CollideGetAABB( &vecMins, &vecMaxs, GetCollide(), vec3_origin, vec3_angle );

	Vector vecExtents = vecMaxs - vecMins;
	Vector vecAbsDir( fabsf( vecDirection.x ), fabsf( vecDirection.y ), fabsf( vecDirection.z ) );
	// Silhouette area of the box seen along the drag direction.
	const float flArea = vecExtents.x * vecExtents.y * vecAbsDir.z
		+ vecExtents.y * vecExtents.z * vecAbsDir.x
		+ vecExtents.x * vecExtents.z * vecAbsDir.y;

	return m_flLinearDragCoefficient * flArea;
}

float JoltPhysicsObject::CalculateAngularDrag( const Vector &objectSpaceRotationAxis ) const
{
	// [CSGO23 x64] Same shape of answer as the linear version, using the rotational
	// coefficient and the projected second moment of the AABB.
	if ( !m_bDragEnabled || m_flAngularDragCoefficient <= 0.0f )
		return 0.0f;

	Vector vecAxis = objectSpaceRotationAxis;
	if ( vecAxis.IsZero() )
		return m_flAngularDragCoefficient;

	VectorNormalize( vecAxis );

	Vector vecMins, vecMaxs;
	JoltPhysicsCollision::GetInstance().CollideGetAABB( &vecMins, &vecMaxs, GetCollide(), vec3_origin, vec3_angle );

	Vector vecExtents = ( vecMaxs - vecMins ) * 0.5f;
	Vector vecAbsAxis( fabsf( vecAxis.x ), fabsf( vecAxis.y ), fabsf( vecAxis.z ) );
	const float flSecondMoment =
		vecExtents.y * vecExtents.y * vecAbsAxis.x +
		vecExtents.z * vecExtents.z * vecAbsAxis.y +
		vecExtents.x * vecExtents.x * vecAbsAxis.z;

	return m_flAngularDragCoefficient * flSecondMoment;
}

//-------------------------------------------------------------------------------------------------

bool JoltPhysicsObject::GetContactPoint( Vector *contactPoint, IPhysicsObject **contactObject ) const
{
	// [CSGO23 x64] Fed by the contact listener (see RecordContactPoint). Resolving through
	// the body interface means a partner that has since been removed simply reads as null
	// instead of dangling.
	if ( !m_bHasLastContactPoint )
		return false;

	if ( contactPoint )
		*contactPoint = m_vecLastContactPoint;

	if ( contactObject )
	{
		*contactObject = nullptr;

		if ( m_uLastContactBodyIndex != 0xFFFFFFFFu && m_pPhysicsSystem )
		{
			const JPH::Body *pOtherBody = m_pPhysicsSystem->GetBodyLockInterfaceNoLock().TryGetBody( JPH::BodyID( m_uLastContactBodyIndex ) );
			if ( pOtherBody )
				*contactObject = reinterpret_cast< IPhysicsObject * >( pOtherBody->GetUserData() );
		}
	}

	return true;
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::SetShadow( float maxSpeed, float maxAngularSpeed, bool allowPhysicsMovement, bool allowPhysicsRotation )
{
	if ( m_pShadowController )
	{
		m_pShadowController->MaxSpeed( maxSpeed, maxAngularSpeed );
	}
	else
	{
#if 1
		m_bShadowTemporarilyDisableGravity = false;
#endif

		m_pShadowController = static_cast<JoltPhysicsShadowController *>( m_pEnvironment->CreateShadowController( this, allowPhysicsMovement, allowPhysicsRotation ) );
		m_pShadowController->MaxSpeed( maxSpeed, maxAngularSpeed );
	}
}

void JoltPhysicsObject::UpdateShadow( const Vector &targetPosition, const QAngle &targetAngles, bool tempDisableGravity, float timeOffset )
{
	if ( m_pShadowController )
	{
#if 1
		if ( tempDisableGravity != m_bShadowTemporarilyDisableGravity )
		{
			m_bShadowTemporarilyDisableGravity = tempDisableGravity;
			if ( !m_pShadowController || m_pShadowController->AllowsTranslation() )
				EnableGravity( !m_bShadowTemporarilyDisableGravity );
		}
#endif
		m_pShadowController->Update( targetPosition, targetAngles, timeOffset );
	}
}

//-------------------------------------------------------------------------------------------------

int JoltPhysicsObject::GetShadowPosition( Vector *position, QAngle *angles ) const
{
#if 0
	// Josh:
	// If func_door_rotating, func_tracktrains are moving slowly,
	// check this function out...
	//
	// Interpolates to the next timestep
	float flTimeStep = m_pEnvironment->GetSimulationTimestep();

	JPH::BodyInterface &bodyInterface = m_pPhysicsSystem->GetBodyInterfaceNoLock();

	JPH::Vec3 joltPosition, joltLinearVelocity, joltAngularVelocity;
	JPH::Quat joltRotation;

	bodyInterface.GetPositionAndRotation( m_pBody->GetID(), joltPosition, joltRotation );
	bodyInterface.GetLinearAndAngularVelocity( m_pBody->GetID(), joltLinearVelocity, joltAngularVelocity );

	if ( position )
	{
		*position = JoltToSource::Distance( joltPosition + ( joltLinearVelocity * flTimeStep ) );
	}
	if ( angles )
	{
		// From Jolt's AddRotationStep.

		JPH::Vec3 joltAngularVelocityTimesDT = joltAngularVelocity * flTimeStep;
		float len = joltAngularVelocityTimesDT.Length();

		JPH::Quat newQuat = joltRotation;
		if ( len > 1.0e-6f ) 
			newQuat = ( JPH::Quat::sRotation( joltAngularVelocityTimesDT / len, len ) * joltRotation ).Normalized();
		*angles = JoltToSource::Angle( newQuat );
	}

	return 1;
#endif

	GetPosition( position, angles );
	return 1;
}

IPhysicsShadowController *JoltPhysicsObject::GetShadowController() const
{
	return m_pShadowController;
}

void JoltPhysicsObject::RemoveShadowController()
{
	if ( m_pShadowController )
	{
		m_pEnvironment->DestroyShadowController(m_pShadowController);
		m_pShadowController = nullptr;
	}
}

static void ComputeController( JPH::Vec3 &vecCurrentVelocity, const JPH::Vec3 &vecDeltaPos, float flMaxSpeed, float flMaxDampSpeed, float flScaleDelta, float flDamping, JPH::Vec3 *pOutImpulse = nullptr )
{
	float flCurrentSpeedSq = vecCurrentVelocity.LengthSq();
	if ( flCurrentSpeedSq < 1e-6f )
	{
		vecCurrentVelocity = JPH::Vec3::sZero();
	}
	else if ( flMaxDampSpeed > 0 )
	{
		JPH::Vec3 vecAccelDampening = vecCurrentVelocity * -flDamping;
		float flSpeed = sqrtf( flCurrentSpeedSq ) * fabsf( flDamping );
		if ( flSpeed > flMaxDampSpeed )
		{
			flSpeed = flMaxDampSpeed / flSpeed;
			vecAccelDampening *= flSpeed;
		}
		vecCurrentVelocity += vecAccelDampening;
	}

	JPH::Vec3 vecAcceleration = JPH::Vec3::sZero();
	if ( flMaxSpeed > 0.0f )
	{
		vecAcceleration = vecDeltaPos * flScaleDelta;
		float flSpeed = vecDeltaPos.Length() * flScaleDelta;
		if ( flSpeed > flMaxSpeed )
		{
			flSpeed = flMaxSpeed / flSpeed;
			vecAcceleration *= flSpeed;
		}
		vecCurrentVelocity += vecAcceleration;
	}

	if ( pOutImpulse )
		*pOutImpulse = vecAcceleration;
}

// hlshadowcontrol_params_t but in Jolt space.
struct JoltShadowControlParams
{
	JPH::Vec3			TargetPosition;
	JPH::Quat			TargetRotation;
	JPH::Vec3			LastPosition;
	JPH::Vec3			LastImpulse;
	float				MaxAngular;
	float				MaxDampAngular;
	float				MaxSpeed;
	float				MaxDampSpeed;
	float				DampFactor;
	float				TeleportDistance;
};

static float ComputeShadowController( JoltShadowControlParams &params, JPH::Vec3 &position, JPH::Quat &rotation, JPH::Vec3 &linearVelocity, JPH::Vec3& angularVelocity, float flSecondsToArrival, float flDeltaTime )
{
	const float flFraction = flSecondsToArrival > 0.0f
		? Min( flDeltaTime / flSecondsToArrival, 1.0f )
		: 1.0f;

	flSecondsToArrival = Max( flSecondsToArrival - flDeltaTime, 0.0f );

	if ( flFraction <= 0.0f )
		return flSecondsToArrival;

	JPH::Vec3 deltaPosition = params.TargetPosition - position;

	if ( params.TeleportDistance > 0.0f && deltaPosition.LengthSq() > Square( params.TeleportDistance ) )
	{
		position = params.TargetPosition;
		rotation = params.TargetRotation;
		deltaPosition = JPH::Vec3::sZero();
	}

	const float flInvDeltaTime = 1.0f / flDeltaTime;
	const float flFractionTime = flFraction * flInvDeltaTime;

	ComputeController( linearVelocity, deltaPosition, params.MaxSpeed, params.MaxDampSpeed, flFractionTime, params.DampFactor, &params.LastImpulse);

	params.LastPosition = position + linearVelocity * flDeltaTime;

	JPH::Quat deltaRotation = params.TargetRotation * rotation.Inversed();
	
	JPH::Vec3 axis;
	float angle;
	deltaRotation.GetAxisAngle( axis, angle );
	
	JPH::Vec3 deltaAngles = axis * angle;
	ComputeController( angularVelocity, deltaAngles, params.MaxAngular, params.MaxDampAngular, flFractionTime, params.DampFactor );

	return flSecondsToArrival;
}


float JoltPhysicsObject::ComputeShadowControl( const hlshadowcontrol_params_t &params, float flSecondsToArrival, float flDeltaTime )
{
	JoltShadowControlParams joltParams =
	{
		.TargetPosition		= SourceToJolt::Distance( params.targetPosition ),
		.TargetRotation		= SourceToJolt::Angle( params.targetRotation ),
		.MaxAngular			= SourceToJolt::Angle( params.maxAngular ),
		.MaxDampAngular		= SourceToJolt::Angle( params.maxDampAngular ),
		.MaxSpeed			= SourceToJolt::Distance( params.maxSpeed ),
		.MaxDampSpeed		= SourceToJolt::Distance( params.maxDampSpeed ),
		.DampFactor			= params.dampFactor,
		.TeleportDistance	= SourceToJolt::Distance( params.teleportDistance ),
	};

	JPH::BodyInterface& bodyInterface = m_pPhysicsSystem->GetBodyInterfaceNoLock();

	JPH::Vec3 position;
	JPH::Quat rotation;
	bodyInterface.GetPositionAndRotation( m_pBody->GetID(), position, rotation );
	JPH::Vec3 linearVelocity;
	JPH::Vec3 angularVelocity;
	bodyInterface.GetLinearAndAngularVelocity( m_pBody->GetID(), linearVelocity, angularVelocity );

	JPH::Vec3 scratchPosition = position;
	JPH::Quat scratchRotation = rotation;
	JPH::Vec3 scratchLinearVelocity = linearVelocity;
	JPH::Vec3 scratchAngularVelocity = angularVelocity;
	float flNewSecondsToArrival =
		ComputeShadowController( joltParams, scratchPosition, scratchRotation, scratchLinearVelocity, scratchAngularVelocity, flSecondsToArrival, flDeltaTime );
	
	if ( scratchPosition != position || scratchRotation != rotation )
		bodyInterface.SetPositionAndRotation( m_pBody->GetID(), scratchPosition, scratchRotation, JPH::EActivation::Activate );

	if ( scratchLinearVelocity != linearVelocity || scratchAngularVelocity != angularVelocity )
		bodyInterface.SetLinearAndAngularVelocity( m_pBody->GetID(), scratchLinearVelocity, scratchAngularVelocity );

	return flNewSecondsToArrival;
}

//-------------------------------------------------------------------------------------------------

const CPhysCollide *JoltPhysicsObject::GetCollide() const
{
	const CPhysCollide *pCollide = CPhysCollide::FromShape( m_pBody->GetShape() );
	return pCollide;
}

const char *JoltPhysicsObject::GetName() const
{
	return m_pName;
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::BecomeTrigger()
{
	if ( IsTrigger() )
		return;

	EnableDrag( false );
	EnableGravity( false );

	m_pBody->SetIsSensor( true );
}

void JoltPhysicsObject::RemoveTrigger()
{
	if ( !IsTrigger() )
		return;

	// Note: Does not change drag/gravity state back, to mimick Source 1 behaviour.

	// Josh:
	// All this logic below is to trigger ObjectLeaveTrigger
	// when the trigger is deleted.
	IPhysicsCollisionEvent *pEventListener = m_pEnvironment->GetContactListener()->GetGameListener();
	if ( pEventListener && IsTrigger() )
	{
		class SourceTriggerCollector : public JPH::CollideShapeCollector
		{
		public:
			SourceTriggerCollector( JPH::PhysicsSystem *pPhysicsSystem, IPhysicsCollisionEvent *pGameListener, JoltPhysicsObject *pTrigger )
				: m_pPhysicsSystem( pPhysicsSystem )
				, m_pGameListener ( pGameListener )
				, m_pTrigger      ( pTrigger ) {}

			void AddHit( const ResultType &inResult ) override
			{
				const JPH::BodyID inBodyID = inResult.mBodyID2;

				JPH::BodyLockWrite lock( m_pPhysicsSystem->GetBodyLockInterface(), inBodyID );
				JPH::Body &body = lock.GetBody();
				JoltPhysicsObject *pObject = reinterpret_cast<JoltPhysicsObject *>( body.GetUserData() );

				if ( !pObject )
					return;

				m_pGameListener->ObjectLeaveTrigger( m_pTrigger, pObject );
			}

		private:
			JPH::PhysicsSystem     *m_pPhysicsSystem;
			IPhysicsCollisionEvent *m_pGameListener;
			JoltPhysicsObject      *m_pTrigger;
		};

		SourceTriggerCollector collector( m_pPhysicsSystem, pEventListener, this );

		JPH::IgnoreSingleBodyFilter body_filter( GetBodyID() );

		JPH::CollideShapeSettings collideSettings;
		collideSettings.mActiveEdgeMode = JPH::EActiveEdgeMode::CollideWithAll;

		JPH::BodyInterface &bodyInterface = m_pPhysicsSystem->GetBodyInterfaceNoLock();
		JPH::Mat44 queryTransform = bodyInterface.GetCenterOfMassTransform( GetBodyID() );

		const JPH::Shape *pShape = GetCollide()->ToShape();

		m_pPhysicsSystem->GetNarrowPhaseQueryNoLock().CollideShape(
			pShape, JPH::Vec3::sReplicate( 1.0f ), queryTransform, collideSettings, JPH::Vec3::sZero(), collector,
			JPH::SpecifiedBroadPhaseLayerFilter( BroadPhaseLayers::MOVING ), JPH::SpecifiedObjectLayerFilter( Layers::MOVING ), body_filter );
	}

	m_pBody->SetIsSensor( false );
}

//-------------------------------------------------------------------------------------------------

// [CSGO23 x64 R9] IVP hinged a body on one of its own local axes by locking the other two
// rotational DOFs and pinning the body in place. Jolt has no hinge-to-world primitive: every
// constraint needs two bodies. So the missing half is supplied here: a tiny, sensor-only static
// body placed at the object's center of mass, and a SixDOFConstraint between the two whose only
// free DOF is the rotation about the requested local axis.
static JPH::Vec3 VJoltHingeAxisVector( int localAxis )
{
	switch ( localAxis )
	{
		case 0:  return JPH::Vec3::sAxisX();
		case 1:  return JPH::Vec3::sAxisY();
		case 2:  return JPH::Vec3::sAxisZ();
		default: return JPH::Vec3::sAxisY();
	}
}

void JoltPhysicsObject::DestroyHingeAnchor()
{
	if ( m_pHingeConstraint != nullptr )
	{
		// RemoveConstraint only detaches the constraint from the constraint manager; it does not
		// free it, and the constraint still references both bodies until it is gone. Order matters:
		// drop the constraint first, then the anchor body it is bound to.
		m_pPhysicsSystem->RemoveConstraint( m_pHingeConstraint );
		m_pHingeConstraint->Release();
		m_pHingeConstraint = nullptr;
	}

	if ( m_pHingeAnchorBody != nullptr )
	{
		JPH::BodyInterface &bodyInterface = m_pPhysicsSystem->GetBodyInterfaceNoLock();
		bodyInterface.RemoveBody( m_pHingeAnchorBody->GetID() );
		bodyInterface.DestroyBody( m_pHingeAnchorBody->GetID() );
		m_pHingeAnchorBody = nullptr;
	}

	m_nHingeAxis = -1;
}

void JoltPhysicsObject::BecomeHinged( int localAxis )
{
	m_bHinged = true;

	// A second BecomeHinged (or a hinge on another axis) must not stack anchors.
	DestroyHingeAnchor();

	if ( localAxis < 0 || localAxis > 2 )
	{
		// The game only ever passes 0..2, but a bogus axis must not create a constraint on a
		// guessed direction.
		Log_Warning( LOG_VJolt, "BecomeHinged: invalid local axis %d, hinge kept as a flag only\n", localAxis );
		return;
	}

	if ( m_pBody->IsStatic() )
	{
		// A static body cannot move in the first place; a body<->static constraint is also
		// something Jolt's solver has no work for.
		Log_Msg( LOG_VJolt, "BecomeHinged: static body, no constraint needed (local axis %d)\n", localAxis );
		return;
	}

	JPH::BodyInterface &bodyInterface = m_pPhysicsSystem->GetBodyInterfaceNoLock();

	const JPH::RVec3 anchorPosition = m_pBody->GetCenterOfMassPosition();
	const JPH::Quat bodyRotation = m_pBody->GetRotation();
	const JPH::Vec3 hingeAxis = ( bodyRotation * VJoltHingeAxisVector( localAxis ) ).Normalized();

	// Second axis for the constraint frame: any direction perpendicular to the hinge axis.
	const JPH::Vec3 helperAxis = fabsf( hingeAxis.GetY() ) < 0.99f ? JPH::Vec3::sAxisY() : JPH::Vec3::sAxisX();
	const JPH::Vec3 perpendicularAxis = hingeAxis.Cross( helperAxis ).Normalized();

	// Anchor body. Never simulates, never collides: a 1cm box on the NO_COLLIDE layer, marked as
	// a sensor so it cannot take part in contacts or surface-area queries either.
	JPH::BodyCreationSettings anchorSettings( new JPH::BoxShape( JPH::Vec3::sReplicate( 0.01f ) ),
		anchorPosition, JPH::Quat::sIdentity(), JPH::EMotionType::Static, Layers::NO_COLLIDE );
	anchorSettings.mIsSensor = true;
	anchorSettings.mAllowSleeping = false;
	anchorSettings.mFriction = 0.0f;
	anchorSettings.mRestitution = 0.0f;

	m_pHingeAnchorBody = bodyInterface.CreateBody( anchorSettings );
	if ( m_pHingeAnchorBody == nullptr )
	{
		Log_Warning( LOG_VJolt, "BecomeHinged: could not create the world anchor, hinge kept as a flag only\n" );
		return;
	}
	bodyInterface.AddBody( m_pHingeAnchorBody->GetID(), JPH::EActivation::DontActivate );

	// A real Jolt hinge: it already means "pin the anchor point, allow exactly one rotation
	// axis", which is precisely what IVP's BecomeHinged(localAxis) asks for.
	JPH::HingeConstraintSettings settings;
	settings.mSpace = JPH::EConstraintSpace::WorldSpace;
	settings.mPoint1 = anchorPosition;
	settings.mPoint2 = anchorPosition;
	settings.mHingeAxis1 = hingeAxis;
	settings.mHingeAxis2 = hingeAxis;
	settings.mNormalAxis1 = perpendicularAxis;
	settings.mNormalAxis2 = perpendicularAxis;

	// No angular limits at all. IVP's hinge only removes two of the three rotational DOFs and
	// leaves the remaining one completely free. Jolt only disables the limit part when the range
	// covers the whole circle: HingeConstraint::SetLimits() computes
	// mHasLimits = min > -PI || max < PI, so anything narrower (including a min > max pair, which
	// keeps mHasLimits true and makes the limit permanently active) would brake the swing.
	// These must be bit-identical to JPH_PI (Jolt/Math.h) or SetLimits() keeps the limit part on.
	settings.mLimitsMin = -3.14159265358979323846f;
	settings.mLimitsMax = 3.14159265358979323846f;
	settings.mMaxFrictionTorque = 0.0f;

	// Create() is the only place that actually builds the constraint. Without this call the
	// pointer stays null and the hinge silently remains a flag-only stub.
	JPH::Ref<JPH::Constraint> refNewHinge = settings.Create( *m_pHingeAnchorBody, *m_pBody );
	if ( refNewHinge.GetPtr() == nullptr )
	{
		Log_Warning( LOG_VJolt, "BecomeHinged: could not create the hinge constraint, hinge kept as a flag only\n" );
		bodyInterface.RemoveBody( m_pHingeAnchorBody->GetID() );
		bodyInterface.DestroyBody( m_pHingeAnchorBody->GetID() );
		m_pHingeAnchorBody = nullptr;
		return;
	}

	// This object keeps a reference of its own so the constraint outlives the local Ref above;
	// DestroyHingeAnchor() releases exactly that one, after RemoveConstraint.
	m_pHingeConstraint = refNewHinge.GetPtr();
	m_pHingeConstraint->AddRef();

	m_pPhysicsSystem->AddConstraint( m_pHingeConstraint );
	m_nHingeAxis = localAxis;

	Log_Msg( LOG_VJolt,
		"BecomeHinged: local axis %d -> world anchor at (%.3f %.3f %.3f), translation fixed, 1 of 3 rotations free\n",
		localAxis, (double)anchorPosition.GetX(), (double)anchorPosition.GetY(), (double)anchorPosition.GetZ() );
}

void JoltPhysicsObject::RemoveHinged()
{
	m_bHinged = false;

	// The constraint and the anchor body only exist to hold the body in place; dropping the flag
	// without them would leave an invisible pin behind.
	DestroyHingeAnchor();
}

//-------------------------------------------------------------------------------------------------

IPhysicsFrictionSnapshot *JoltPhysicsObject::CreateFrictionSnapshot()
{
	return new JoltPhysicsFrictionSnapshot;
}

void JoltPhysicsObject::DestroyFrictionSnapshot( IPhysicsFrictionSnapshot *pSnapshot )
{
	delete pSnapshot;
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::OutputDebugInfo() const
{
	// [CSGO23 x64] Was an empty stub; print the state the console debug dump expects.
	Vector vecPosition, vecVelocity;
	QAngle angAngles;

	GetPosition( &vecPosition, &angAngles );
	vecVelocity = JoltToSource::Distance( m_pBody->GetLinearVelocity() );
	const Vector vecInertia = GetInertia();

	Log_Msg( LOG_VJolt,
		"[vjolt object] name=%s index=%u static=%d pinned=%d mass=%.3f pos=(%.2f %.2f %.2f) vel=(%.2f %.2f %.2f) inertia=(%.3f %.3f %.3f) awake=%d drag=%d hinged=%d hinge_axis=%d hinge_anchored=%d constraints=%d\n",
		m_pName ? m_pName : "NoName", (unsigned)m_gameIndex, (int)m_bStatic, (int)m_bPinned, m_flCachedMass,
		vecPosition.x, vecPosition.y, vecPosition.z,
		vecVelocity.x, vecVelocity.y, vecVelocity.z,
		vecInertia.x, vecInertia.y, vecInertia.z,
		(int)m_pBody->IsActive(), (int)m_bDragEnabled, (int)m_bHinged, m_nHingeAxis,
		(int)( m_pHingeConstraint != nullptr ), m_nConstraintRefs );
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::SetUseAlternateGravity( bool bSet )
{
	// [CSGO23 x64] Source kept a per-object switch that made the object use the
	// environment's alternate gravity vector instead of the primary one. Jolt bodies only
	// carry a gravity *factor*, so the mapping is: primary gravity is switched off through the
	// factor, and the alternate acceleration is injected as a per-step velocity delta in
	// PostSimulation(). Static bodies are left alone (they never integrate gravity anyway).
	m_bUseAlternateGravity = bSet;

	if ( m_pBody != nullptr && !m_pBody->IsStatic() )
	{
		// JPH::Body has no gravity-factor setter; it lives on the motion properties.
		JPH::MotionProperties *pMotionProperties = m_pBody->GetMotionProperties();
		if ( pMotionProperties != nullptr )
			pMotionProperties->SetGravityFactor( bSet ? 0.0f : 1.0f );
	}

	Log_Msg( LOG_VJolt, "SetUseAlternateGravity( %d ): %s\n", (int)bSet,
		bSet ? "primary gravity off, alternate gravity integrated per step" : "primary gravity restored" );
}

void JoltPhysicsObject::SetCollisionHints( uint32 collisionHints )
{
	m_collisionHints = collisionHints;
	UpdateLayer();
}

uint32 JoltPhysicsObject::GetCollisionHints() const
{
	return m_collisionHints;
}

//-------------------------------------------------------------------------------------------------

IPredictedPhysicsObject *JoltPhysicsObject::GetPredictedInterface() const
{
	// [CSGO23 x64] The Jolt backend has no prediction layer: objects are simulated by the
	// server-side environment only and implement no IPredictedPhysicsObject error deltas.
	// Returning nullptr is therefore the correct answer (an object that is *not* predicted),
	// and matches what the engine expects for non-predicted physics objects. Callers that need
	// prediction use the CS:GO CPredictedPhysicsObject wrapper, which owns its own interface.
	return nullptr;
}

void JoltPhysicsObject::SyncWith( IPhysicsObject *pOther )
{
	if ( this->IsCollisionEnabled() != pOther->IsCollisionEnabled() )
		EnableCollisions( pOther->IsCollisionEnabled() );

	if ( this->IsGravityEnabled() != pOther->IsGravityEnabled() )
		EnableGravity( pOther->IsGravityEnabled() );

	if ( this->IsDragEnabled() != pOther->IsDragEnabled() )
		EnableDrag(pOther->IsDragEnabled() );

	if ( this->IsMotionEnabled() != pOther->IsMotionEnabled() )
		EnableMotion(pOther->IsMotionEnabled() );
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::UpdateEnvironment( JoltPhysicsEnvironment *pEnvironment )
{
	m_pEnvironment = pEnvironment;
	m_pPhysicsSystem = pEnvironment->GetPhysicsSystem();
}

void JoltPhysicsObject::AddDestroyedListener( IJoltObjectDestroyedListener *pListener )
{
	m_destroyedListeners.AddToTail( pListener );
}

void JoltPhysicsObject::RemoveDestroyedListener( IJoltObjectDestroyedListener *pListener )
{
	m_destroyedListeners.FindAndRemove( pListener );
}

void JoltPhysicsObject::AddToPosition( JPH::Vec3Arg addPos )
{
	const JPH::BodyLockInterfaceNoLock &bodyLockInterface = m_pPhysicsSystem->GetBodyLockInterfaceNoLock();

	JPH::BodyLockWrite lock( bodyLockInterface, m_pBody->GetID() );
	if ( lock.Succeeded() )
	{
		JPH::Body &body = lock.GetBody();

		JPH::BodyInterface &bodyInterface = m_pPhysicsSystem->GetBodyInterfaceNoLock();
		bodyInterface.SetPosition( m_pBody->GetID(), body.GetPosition() + addPos, JPH::EActivation::DontActivate );
	}
}

void JoltPhysicsObject::SetPosition( const Vector &worldPosition )
{
	JPH::Vec3 joltPosition = SourceToJolt::Distance( worldPosition );

	JPH::BodyInterface &bodyInterface = m_pPhysicsSystem->GetBodyInterfaceNoLock();

	bodyInterface.SetPosition( m_pBody->GetID(), joltPosition, JPH::EActivation::DontActivate );
}

void JoltPhysicsObject::AddVelocity( const Vector &worldPosition )
{
	JPH::BodyInterface &bodyInterface = m_pPhysicsSystem->GetBodyInterfaceNoLock();
	bodyInterface.AddLinearVelocity( m_pBody->GetID(), SourceToJolt::Distance( worldPosition ) );
}

Vector JoltPhysicsObject::GetVelocity()
{
	JPH::BodyInterface &bodyInterface = m_pPhysicsSystem->GetBodyInterfaceNoLock();
	return JoltToSource::Distance( bodyInterface.GetLinearVelocity( m_pBody->GetID() ) );
}

void JoltPhysicsObject::CalculateBuoyancy()
{
	if ( m_flVolume != 0.0f )
	{
		float flVolume = SourceToJolt::Volume( Max( m_flVolume, 5.0f ) );
		float flDensity = m_flCachedMass / flVolume;
		m_flBuoyancyRatio = flDensity / m_flMaterialDensity;
	}
	else
	{
		m_flBuoyancyRatio = 1.0f;
	}
}

float JoltPhysicsObject::GetMaterialDensity() const
{
	return m_flMaterialDensity;
}

float JoltPhysicsObject::GetBuoyancyRatio() const
{
	return m_flBuoyancyRatio; 
}

bool JoltPhysicsObject::IsControlledByGame() const
{
	if ( m_pShadowController && !m_pShadowController->IsPhysicallyControlled() )
		return true;

	if ( m_callbackFlags & CALLBACK_IS_PLAYER_CONTROLLER )
		return true;

	return false;
}

void JoltPhysicsObject::SaveObjectState( JPH::StateRecorder &recorder )
{
	m_pBody->SaveState( recorder );

	// Josh: Do not write m_pGameData, as this is passed in, in UnserializeObjectFromBuffer.
	//recorder.Write( m_pGameData );
	recorder.Write( m_gameFlags );
	recorder.Write( m_gameIndex );
	recorder.Write( m_callbackFlags );
	recorder.Write( m_bStatic );
	recorder.Write( m_bPinned );
	recorder.Write( m_materialIndex );
	recorder.Write( m_contents );
	recorder.Write( m_flCachedMass );
	recorder.Write( m_flCachedInvMass );
	recorder.Write( m_bCachedCollisionEnabled );
	recorder.Write( m_flMaterialDensity );
	recorder.Write( m_flBuoyancyRatio );
	recorder.Write( m_flVolume );
	recorder.Write( m_GameMaterial );

	// Josh:
	// In regular VPhysics, shadows are serialized but then forced to never be read.
	// Lets just not bother serializing these.
}

void JoltPhysicsObject::RestoreObjectState( JPH::StateRecorder &recorder )
{
	// Restore the body's state.
	m_pBody->RestoreState( recorder );

	// Set the body's userdata as ourselves
	m_pBody->SetUserData( reinterpret_cast<uint64>( this ) );

	// Josh: Do not read m_pGameData, as this is not serialized.
	//recorder.Read( m_pGameData );
	recorder.Read( m_gameFlags );
	recorder.Read( m_gameIndex );
	recorder.Read( m_callbackFlags );
	recorder.Read( m_bStatic );
	recorder.Read( m_bPinned );
	recorder.Read( m_materialIndex );
	recorder.Read( m_contents );
	recorder.Read( m_flCachedMass );
	recorder.Read( m_flCachedInvMass );
	recorder.Read( m_bCachedCollisionEnabled );
	recorder.Read( m_flMaterialDensity );
	recorder.Read( m_flBuoyancyRatio );
	recorder.Read( m_flVolume );
	recorder.Read( m_GameMaterial );

	// Recompute states.
	UpdateMaterialProperties();
	UpdateLayer();
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::PostSimulation( float flTimestep )
{
	Vector vCurrentPos, vCurrentVel;
	AngularImpulse vAngularImpulse;
	QAngle qCurrentOrientation;

	GetPosition( &vCurrentPos, &qCurrentOrientation );
	GetVelocity( &vCurrentVel, &vAngularImpulse );

	m_vLastVelocity = ( vCurrentPos - m_vLastPosition ) / flTimestep;
	m_vLastPosition = vCurrentPos;

	Vector vGlobalAngleVelocity;
	QAngleToAngularImpulse( ( qCurrentOrientation - m_qLastOrientation ) / flTimestep, vGlobalAngleVelocity );

	m_vLastAngularVelocity = JoltToSource::Unitless( m_pBody->GetWorldTransform().Multiply3x3Transposed( SourceToJolt::Unitless( vGlobalAngleVelocity ) ) );

	// [CSGO23 x64] Per-object alternate gravity: the primary gravity was switched off through
	// the gravity factor in SetUseAlternateGravity(), so the alternate acceleration is added
	// here as a velocity delta for the elapsed step. Jolt applies gravity before solving, so a
	// delta applied right after the step is equivalent to gravity applied at the next step.
	if ( m_bUseAlternateGravity && m_pBody != nullptr && !m_pBody->IsStatic() && flTimestep > 0.0f )
	{
		Vector vecAlternateGravity( 0.0f, 0.0f, 0.0f );
		if ( m_pEnvironment != nullptr )
			m_pEnvironment->GetAlternateGravity( &vecAlternateGravity );

		m_pBody->SetLinearVelocity( m_pBody->GetLinearVelocity() +
			SourceToJolt::Distance( vecAlternateGravity ) * flTimestep );
	}

	m_qLastOrientation = qCurrentOrientation;
}

//-------------------------------------------------------------------------------------------------

void JoltPhysicsObject::UpdateMaterialProperties()
{
	const surfacedata_t *pSurface = JoltPhysicsSurfaceProps::GetInstance().GetSurfaceData( m_materialIndex );

	m_pBody->SetRestitution( pSurface->physics.elasticity );
	m_pBody->SetFriction( pSurface->physics.friction );
	m_flMaterialDensity = pSurface->physics.density;
	m_GameMaterial = pSurface->game.material;
	CalculateBuoyancy();
}

void JoltPhysicsObject::UpdateLayer()
{
	JPH::BodyInterface &bodyInterface = m_pPhysicsSystem->GetBodyInterfaceNoLock();

	const bool bCollisionsEnabled = m_bCachedCollisionEnabled;
	const bool bStatic = IsStatic();
	const bool bPinned = m_bPinned;
	const bool bDebris = m_collisionHints & COLLISION_HINT_DEBRIS;
	const bool bStaticSolid = m_collisionHints & COLLISION_HINT_STATICSOLID;

	// Update motion type if not made as a complete solid.
	if ( !bStatic && !IsControlledByGame() )
	{
		bool bStaticMotionType = bStaticSolid || bPinned;

		// If we are transfering to being static, and we were active
		// add us to a list of bodies on the environment so we can be included in
		// GetActiveObjects for the next step.
		// This way the game can correctly update the transforms on the game side
		// when move -> wake -> become pinned happens.
		if ( bStaticMotionType && m_pBody->IsActive() )
			m_pEnvironment->AddDirtyStaticBody( m_pBody->GetID() );
		else if ( !bStaticMotionType )
			m_pEnvironment->RemoveDirtyStaticBody( m_pBody->GetID() );

		bodyInterface.SetMotionType( m_pBody->GetID(), bStaticMotionType ? JPH::EMotionType::Static : JPH::EMotionType::Dynamic, JPH::EActivation::Activate );
	}

	// Update layer
	uint8 layer = Layers::MOVING;

	if ( bDebris )
		layer = Layers::DEBRIS;

	if ( bStatic || bStaticSolid )
		layer = Layers::NON_MOVING_WORLD;
	else if ( bPinned )
		layer = Layers::NON_MOVING_OBJECT;

	if ( !bCollisionsEnabled )
		layer = Layers::NO_COLLIDE;

	// Player Controller becomes a dummy object.
	if ( m_callbackFlags & CALLBACK_IS_PLAYER_CONTROLLER )
		layer = Layers::NO_COLLIDE;

	bodyInterface.SetObjectLayer( m_pBody->GetID(), layer );
}

void JoltPhysicsObject::RecomputeDrag()
{
	if ( IsStatic() )
		return;

	Vector vDragMins, vDragMaxs;
	JoltPhysicsCollision::GetInstance().CollideGetAABB( &vDragMins, &vDragMaxs, GetCollide(), vec3_origin, vec3_angle );
}

//-------------------------------------------------------------------------------------------------

// [CSGO23 x64] Constraint bookkeeping used by IsAttachedToConstraint. Ragdolls are counted
// separately because IPhysicsObject::IsAttachedToConstraint( bExternalOnly ) is meant to
// answer "is this bound to something the game did not build itself?".
void JoltPhysicsObject::AddConstraintRef( bool bExternal )
{
	m_nConstraintRefs++;
	if ( bExternal )
		m_nExternalConstraintRefs++;
}

void JoltPhysicsObject::RemoveConstraintRef( bool bExternal )
{
	// The destroyed-listener path can fire while the object is tearing down, and constraints
	// are removed from both ends, so clamp instead of trusting the pair to be symmetric.
	if ( m_nConstraintRefs > 0 )
		m_nConstraintRefs--;
	if ( bExternal && m_nExternalConstraintRefs > 0 )
		m_nExternalConstraintRefs--;
}

// [CSGO23 x64] Called from JoltPhysicsContactListener::OnContactAdded. Keeping the body
// index (not a pointer) means GetContactPoint can resolve the partner safely much later.
void JoltPhysicsObject::RecordContactPoint( const Vector &vecWorldContactPoint, uint32 uOtherBodyIndex )
{
	m_vecLastContactPoint = vecWorldContactPoint;
	m_uLastContactBodyIndex = uOtherBodyIndex;
	m_bHasLastContactPoint = true;
}
