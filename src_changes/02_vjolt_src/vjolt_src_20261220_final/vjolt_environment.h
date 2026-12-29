//=================================================================================================
//
// Interface to a physics scene
//
//=================================================================================================

#pragma once

#include "vjolt_interface.h"
#include "vjolt_object.h"
#include "vjolt_constraints.h"
#include "vjolt_listener_contact.h"

class JoltBroadPhaseLayerInterface;
class JoltObjectVsBroadPhaseLayerFilter;
class JoltObjectLayerPairFilter;

// StateRecorder implementation that saves to a fixed buffer
class VJoltStateRecorder final : public JPH::StateRecorder, public CUtlBuffer
{
public:
	using CUtlBuffer::CUtlBuffer;

	// StreamIn
	void ReadBytes( void* outData, size_t inNumBytes ) override
	{
		// [CSGO23 x64] Once a read failed, hand out zeroed memory instead of the caller's stale
		// stack contents so a rejected restore cannot inject garbage into a body state.
		if ( m_bFailed )
		{
			V_memset( outData, 0, inNumBytes );
			return;
		}

		const int nBefore = TellGet();
		Get( outData, static_cast<int>( inNumBytes ) );

		if ( TellGet() - nBefore != static_cast<int>( inNumBytes ) )
			m_bFailed = true;
	}

	// [CSGO23 x64] Jolt stops reading once this reports EOF, so a short or truncated snapshot is
	// detected instead of silently reading past the end of the buffer.
	bool IsEOF() const override { return m_bFailed || GetBytesRemaining() <= 0; }

	// StreamOut
	void WriteBytes( const void* inData, size_t inNumBytes )
	{
		// [CSGO23 x64] A fixed buffer either takes the whole write or none of it; CUtlBuffer does
		// not flag that itself, so the cursor movement is what tells us the state was truncated.
		if ( m_bFailed )
			return;

		const int nBefore = TellPut();
		Put( inData, static_cast<int>( inNumBytes ) );

		if ( TellPut() - nBefore != static_cast<int>( inNumBytes ) )
			m_bFailed = true;
	}

	// Both
	// [CSGO23 x64] Was hardcoded false, which bypassed CUtlBuffer::IsValid() and let Jolt restore
	// state from a buffer that never held it (the client's predicted-state replay path).
	bool IsFailed() const override { return m_bFailed || !IsValid(); }

private:
	bool m_bFailed = false;
};

class JoltPhysicsEnvironment final : public IPhysicsEnvironment
{
public:
	JoltPhysicsEnvironment();
	~JoltPhysicsEnvironment() override;

	void SetDebugOverlay( CreateInterfaceFn debugOverlayFactory ) override;
	IVPhysicsDebugOverlay* GetDebugOverlay( void ) override;

	void SetGravity( const Vector& gravityVector ) override;
	void GetGravity( Vector* pGravityVector ) const override;

	void SetAirDensity( float density ) override;
	float GetAirDensity() const override;

	IPhysicsObject* CreatePolyObject( const CPhysCollide* pCollisionModel, int materialIndex, const Vector& position, const QAngle& angles, objectparams_t* pParams ) override;
	IPhysicsObject* CreatePolyObjectStatic( const CPhysCollide* pCollisionModel, int materialIndex, const Vector& position, const QAngle& angles, objectparams_t* pParams ) override;
	IPhysicsObject* CreateSphereObject( float radius, int materialIndex, const Vector& position, const QAngle& angles, objectparams_t* pParams, bool isStatic ) override;
	void DestroyObject( IPhysicsObject* ) override;

	IPhysicsFluidController* CreateFluidController( IPhysicsObject* pFluidObject, fluidparams_t* pParams ) override;
	void DestroyFluidController( IPhysicsFluidController* ) override;

	IPhysicsSpring* CreateSpring( IPhysicsObject* pObjectStart, IPhysicsObject* pObjectEnd, springparams_t* pParams ) override;
	void DestroySpring( IPhysicsSpring* ) override;

	IPhysicsConstraint* CreateRagdollConstraint( IPhysicsObject* pReferenceObject, IPhysicsObject* pAttachedObject, IPhysicsConstraintGroup* pGroup, const constraint_ragdollparams_t& ragdoll ) override;
	IPhysicsConstraint* CreateHingeConstraint( IPhysicsObject* pReferenceObject, IPhysicsObject* pAttachedObject, IPhysicsConstraintGroup* pGroup, const constraint_hingeparams_t& hinge ) override;
	IPhysicsConstraint* CreateFixedConstraint( IPhysicsObject* pReferenceObject, IPhysicsObject* pAttachedObject, IPhysicsConstraintGroup* pGroup, const constraint_fixedparams_t& fixed ) override;
	IPhysicsConstraint* CreateSlidingConstraint( IPhysicsObject* pReferenceObject, IPhysicsObject* pAttachedObject, IPhysicsConstraintGroup* pGroup, const constraint_slidingparams_t& sliding ) override;
	IPhysicsConstraint* CreateBallsocketConstraint( IPhysicsObject* pReferenceObject, IPhysicsObject* pAttachedObject, IPhysicsConstraintGroup* pGroup, const constraint_ballsocketparams_t& ballsocket ) override;
	IPhysicsConstraint* CreatePulleyConstraint( IPhysicsObject* pReferenceObject, IPhysicsObject* pAttachedObject, IPhysicsConstraintGroup* pGroup, const constraint_pulleyparams_t& pulley ) override;
	IPhysicsConstraint* CreateLengthConstraint( IPhysicsObject* pReferenceObject, IPhysicsObject* pAttachedObject, IPhysicsConstraintGroup* pGroup, const constraint_lengthparams_t& length ) override;

	void DestroyConstraint( IPhysicsConstraint* ) override;

	IPhysicsConstraintGroup* CreateConstraintGroup( const constraint_groupparams_t& groupParams ) override;
	void DestroyConstraintGroup( IPhysicsConstraintGroup* pGroup ) override;

	IPhysicsShadowController* CreateShadowController( IPhysicsObject* pObject, bool allowTranslation, bool allowRotation ) override;
	void DestroyShadowController( IPhysicsShadowController* ) override;

	IPhysicsPlayerController* CreatePlayerController( IPhysicsObject* pObject ) override;
	void DestroyPlayerController( IPhysicsPlayerController* ) override;

	IPhysicsMotionController* CreateMotionController( IMotionEvent* pHandler ) override;
	void DestroyMotionController( IPhysicsMotionController* pController ) override;

	IPhysicsVehicleController* CreateVehicleController( IPhysicsObject* pVehicleBodyObject, const vehicleparams_t& params, unsigned int nVehicleType, IPhysicsGameTrace* pGameTrace ) override;
	void DestroyVehicleController( IPhysicsVehicleController* ) override;

	void SetCollisionSolver( IPhysicsCollisionSolver* pSolver ) override;

	void Simulate( float deltaTime ) override;
	bool IsInSimulation() const override;

	float GetSimulationTimestep() const override;
	void SetSimulationTimestep( float timestep ) override;

	float GetSimulationTime() const override;
	void ResetSimulationClock() override;
	float GetNextFrameTime() const override;

	void SetCollisionEventHandler( IPhysicsCollisionEvent* pCollisionEvents ) override;
	void SetObjectEventHandler( IPhysicsObjectEvent* pObjectEvents ) override;
	virtual void SetConstraintEventHandler( IPhysicsConstraintEvent* pConstraintEvents ) override;

	void SetQuickDelete( bool bQuick ) override;

	int GetActiveObjectCount() const override;
	void GetActiveObjects( IPhysicsObject** pOutputObjectList ) const override;
	const IPhysicsObject** GetObjectList( int* pOutputObjectCount ) const override;
	bool TransferObject( IPhysicsObject* pObject, IPhysicsEnvironment* pDestinationEnvironment ) override;

	void CleanupDeleteList() override;
	void EnableDeleteQueue( bool enable ) override;

	bool Save( const physsaveparams_t& params ) override;
	void PreRestore( const physprerestoreparams_t& params ) override;
	bool Restore( const physrestoreparams_t& params ) override;
	void PostRestore() override;

	bool IsCollisionModelUsed( CPhysCollide* pCollide ) const override;

	void TraceRay( const Ray_t& ray, unsigned int fMask, IPhysicsTraceFilter* pTraceFilter, trace_t* pTrace ) override;
	void SweepCollideable( const CPhysCollide* pCollide, const Vector& vecAbsStart, const Vector& vecAbsEnd,
		const QAngle& vecAngles, unsigned int fMask, IPhysicsTraceFilter* pTraceFilter, trace_t* pTrace ) override;

	void GetPerformanceSettings( physics_performanceparams_t* pOutput ) const override;
	void SetPerformanceSettings( const physics_performanceparams_t* pSettings ) override;

	void ReadStats( physics_stats_t* pOutput ) override;
	void ClearStats() override;

	unsigned int GetObjectSerializeSize( IPhysicsObject* pObject ) const override;
	void SerializeObjectToBuffer( IPhysicsObject* pObject, unsigned char* pBuffer, unsigned int bufferSize ) override;
	IPhysicsObject* UnserializeObjectFromBuffer( void* pGameData, unsigned char* pBuffer, unsigned int bufferSize, bool enableCollisions ) override;

	void EnableConstraintNotify( bool bEnable ) override;
	void DebugCheckContacts() override;

	void SetAlternateGravity( const Vector& gravityVector ) override_asw;
	void GetAlternateGravity( Vector* pGravityVector ) const override_asw;

	float GetDeltaFrameTime( int maxTicks ) const override_asw;
	void ForceObjectsToSleep( IPhysicsObject** pList, int listCount ) override_asw;

	void SetPredicted( bool bPredicted ) override_portal2;
	bool IsPredicted() override_portal2;
	void SetPredictionCommandNum( int iCommandNum ) override_portal2;
	int GetPredictionCommandNum() override_portal2;
	void DoneReferencingPreviousCommands( int iCommandNum ) override_portal2;
	void RestorePredictedSimulation() override_portal2;

	void DestroyCollideOnDeadObjectFlush( CPhysCollide* ) override_portal2;

public:
	JPH::PhysicsSystem* GetPhysicsSystem() { return &m_PhysicsSystem; }

	void ObjectTransferHandOver( JoltPhysicsObject* pObject );

	JoltPhysicsContactListener* GetContactListener() { return &m_ContactListener; }
	uint64 GetSimulationUpdateIndex() const { return m_nSimulationUpdateIndex; }
	// Used by JoltPhysicsObject to dispatch IPhysicsObjectEvent on sleep state changes.
	void DispatchObjectWake( JoltPhysicsObject *pObject );
	void DispatchObjectSleep( JoltPhysicsObject *pObject );


	IPhysicsConstraintEvent* GetConstraintEvents() { return m_pConstraintListener; }

	// [CSGO23 x64] Self test: save a body state, move the body, restore, and the position must
	// come back to the recorded one. Called from the environment self test when vjolt_selftest
	// is nonzero, so a broken StateRecorder (silent short read/write) fails visibly instead of
	// leaving prediction replay writing over live bodies. Returns true on success and logs each
	// assertion result itself.
	bool RunStateRecorderRoundTripSelfTest();

	void NotifyConstraintDisabled( JoltPhysicsConstraint* pConstraint );

	void AddDirtyStaticBody( const JPH::BodyID &id );
	void RemoveDirtyStaticBody( const JPH::BodyID &id );

private:

	void RemoveBodyAndDeleteObject( JoltPhysicsObject* pObject );
	void DeleteDeadObjects();

	template <typename T>
	void AddPhysicsSaveRestorePointer( uintp oldPtr, T* newPtr );

	template <typename T>
	T* LookupPhysicsSaveRestorePointer( uintp oldPtr );

	void HandleDebugDumpingEnvironment( void* pReturnAddress );

	// [CSGO23 x64] Prediction snapshots. The client re-runs the same prediction command several
	// times per tick and expects RestorePredictedSimulation to replay the result of the first
	// pass. Jolt can record and restore the whole PhysicsSystem state, so the snapshot is a
	// recorded state blob taken right after the first simulation pass of a command number.
	void SavePredictedSnapshot();

	bool m_bSimulating = false;
	bool m_bEnableDeleteQueue = false;
	bool m_bWakeObjectsOnConstraintDeletion = false;
	bool m_bOptimizedBroadPhase = false;
	bool m_bUseLinearCast = true;
	bool m_bSelfTestFramePas = false;
	bool m_bUseEnhancedEdgeDetection = true;
	float m_flStepTime = 1.0f / 60.0f;
	uint64 m_nSimulationUpdateIndex = 0;
	float m_flAirDensity = 2.0f;
	float m_flSimulationTime = 0.0f;
	Vector m_vecAlternateGravity = { 0.0f, 0.0f, 0.0f };
	bool m_bHasAlternateGravity = false;
	IPhysicsObjectEvent *m_pObjectEvents = nullptr;
	bool m_bPredicted = false;
	int m_iPredictionCommandNum = 0;
	int m_iMinReferencedCommandNum = 0;

	// [CSGO23 x64] Recorded PhysicsSystem state for the prediction command above.
	CUtlBuffer m_PredictedSnapshot;
	int m_iSnapshotCommandNum = -1;
	bool m_bHasPredictedSnapshot = false;


	static JoltBroadPhaseLayerInterface s_BroadPhaseLayerInterface;
	static JoltObjectVsBroadPhaseLayerFilter s_BroadPhaseFilter;
	static JoltObjectLayerPairFilter s_LayerPairFilter;

	// For GetObjectList
	mutable JPH::BodyIDVector m_CachedBodies;
	mutable std::vector< const IPhysicsObject * > m_CachedObjects;

	// For GetActiveObjectCount and GetActiveObjects
	mutable JPH::BodyIDVector m_CachedActiveBodies;

	JPH::PhysicsSystem m_PhysicsSystem;

	// A vector of objects that were awake, and changed their
	// motion type from Dynamic -> Static, so that they can be
	// retrieved in GetActiveObjects, and have their visuals updated.
	// If we don't do this, objects that get moved, woken, and their
	// movement type changed to static will not get their transforms
	// updated on the game side.
	mutable JPH::BodyIDVector m_DirtyStaticBodies;

	std::vector< JoltPhysicsObject * > m_pDeadObjects;
	std::vector< JoltPhysicsConstraint * > m_pDeadConstraints;
	std::vector< CPhysCollide * > m_pDeadObjectCollides;

	std::vector< IJoltPhysicsController * > m_pPhysicsControllers;

	std::unordered_map< uintp, void * > m_SaveRestorePointerMap;

	// The physics system that simulates the world
	// The debug overlay to render with (if it was ever passed to us)
	IVJoltDebugOverlay *m_pDebugOverlay = nullptr;

	JoltPhysicsContactListener m_ContactListener;
	IPhysicsConstraintEvent *m_pConstraintListener = nullptr;

	bool m_EnableConstraintNotify = false;

	mutable bool m_bActiveObjectCountFirst = true;

	physics_performanceparams_t m_PerformanceParams;
};
