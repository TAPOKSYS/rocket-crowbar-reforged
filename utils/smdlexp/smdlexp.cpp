/***
 *
 *	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
 *
 ****/

#include "MAX.H"
#include "DECOMP.H"
#include "STDMAT.H"
#include "ANIMTBL.H"
#include "istdplug.h"
#include "phyexp.h"
#include "smexprc.h"
#include "smedefs.h"

int GetIndexOfINode( INode *pnode, BOOL fAssertPropExists = TRUE );
void SetIndexOfINode( INode *pnode, int inode );
BOOL FUndesirableNode( INode *pnode );
BOOL FNodeMarkedToSkip( INode *pnode );
float FlReduceRotation( float fl );


static HINSTANCE hInstance;

static SmdExportClassDesc SmdExportCD;

static char st_szDBG[300];

static int g_inmMac = 0;


static int AssertFailedFunc( char *sz )
{
	MessageBox( GetActiveWindow(), sz, "Assert failure", MB_OK );
	int Set_Your_Breakpoint_Here = 1;
	return 1;
}
#define ASSERT_MBOX( f, sz ) ( ( f ) ? 1 : AssertFailedFunc( sz ) )

BOOL WINAPI DllMain( HINSTANCE hinstDLL, ULONG fdwReason, LPVOID lpvReserved )
{
	static int fFirstTimeHere = TRUE;
	if ( fFirstTimeHere )
	{
		fFirstTimeHere = FALSE;
		hInstance      = hinstDLL;
	}
	return TRUE;
}

EXPORT_THIS int LibNumberClasses( void )
{
	return 1;
}

EXPORT_THIS ClassDesc *LibClassDesc( int iWhichClass )
{
	switch ( iWhichClass )
	{
	case 0:
		return &SmdExportCD;
	default:
		return 0;
	}
}

EXPORT_THIS const TCHAR *LibDescription()
{
	return _T("Valve SMD Plug-in.");
}

EXPORT_THIS ULONG LibVersion()
{
	return VERSION_3DSMAX;
}


CONSTRUCTOR SmdExportClass::SmdExportClass( void )
{
	m_rgmaxnode = NULL;
}

DESTRUCTOR SmdExportClass::~SmdExportClass( void )
{
	if ( m_rgmaxnode )
		delete[] m_rgmaxnode;
}

int SmdExportClass::DoExport( const TCHAR *name, ExpInterface *ei, Interface *i, BOOL suppressPrompts, DWORD options )
{
	ExpInterface *pexpiface = ei;
	Interface *piface       = i;

	g_inmMac = 0;

	if ( hasStringPropertyValue( "referenceFrame", "YES", i ) )
	{
		m_fReferenceFrame = TRUE;
		suppressPrompts   = TRUE;
	}
	else if ( hasStringPropertyValue( "referenceFrame", "NO", i ) )
	{
		m_fReferenceFrame = FALSE;
		suppressPrompts   = TRUE;
	}

	if ( !suppressPrompts )
	{
		if ( DialogBoxParam( hInstance, MAKEINTRESOURCE( IDD_EXPORTOPTIONS ), GetActiveWindow(), ExportOptionsDlgProc, (LPARAM)this ) <= 0 )
			return 0;
	}

	TSTR strPath, strFile, strExt;
	TCHAR szFile[MAX_PATH];
	SplitFilename( TSTR( name ), &strPath, &strFile, &strExt );
	sprintf( szFile, "%s\\%s.%s", (char *)strPath, (char *)strFile, DEFAULT_EXT );





	FILE *pFile;
	if ( ( pFile = fopen( szFile, "w" ) ) == NULL )
		return FALSE ;

	fprintf( pFile, "version %d\n", 1 );

	m_intervalOfAnimation = piface->GetAnimRange();
	m_tvStart             = m_intervalOfAnimation.Start();
	m_tvEnd               = m_intervalOfAnimation.End();
	m_tpf                 = ::GetTicksPerFrame();

	if ( !CollectNodes( pexpiface ) )
		return 0;

	if ( !DumpBones( pFile, pexpiface ) )
	{
		fclose( pFile );
		return 0;
	}

	DumpRotations( pFile, pexpiface );

	if ( m_fReferenceFrame )
	{
		DumpModel( pFile, pexpiface );
	}

	if ( !suppressPrompts )
	{
		char szExportComplete[300];
		sprintf( szExportComplete, "Exported %s.", szFile );
		MessageBox( GetActiveWindow(), szExportComplete, "Status", MB_OK );
	}

	fclose( pFile );

	return 1 ;
}

BOOL SmdExportClass::CollectNodes( ExpInterface *pexpiface )
{
	CountNodesTEP procCountNodes;
	procCountNodes.m_cNodes = 0;
	(void)pexpiface->theScene->EnumTree( &procCountNodes );
	ASSERT_MBOX( procCountNodes.m_cNodes > 0, "No nodes!" );

	m_imaxnodeMac = procCountNodes.m_cNodes;
	m_rgmaxnode   = new MaxNode[m_imaxnodeMac];
	ASSERT_MBOX( m_rgmaxnode != NULL, "new failed" );

	CollectNodesTEP procCollectNodes;
	procCollectNodes.m_phec = this;
	(void)pexpiface->theScene->EnumTree( &procCollectNodes );

	return TRUE;
}

BOOL SmdExportClass::DumpBones( FILE *pFile, ExpInterface *pexpiface )
{
	DumpNodesTEP procDumpNodes;
	procDumpNodes.m_pfile = pFile;
	procDumpNodes.m_phec  = this;
	fprintf( pFile, "nodes\n" );
	(void)pexpiface->theScene->EnumTree( &procDumpNodes );
	fprintf( pFile, "end\n" );

	return TRUE;
}

BOOL SmdExportClass::DumpRotations( FILE *pFile, ExpInterface *pexpiface )
{
	DumpFrameRotationsTEP procDumpFrameRotations;
	procDumpFrameRotations.m_pfile = pFile;
	procDumpFrameRotations.m_phec  = this;

	TimeValue m_tvTill = ( m_fReferenceFrame ) ? m_tvStart : m_tvEnd;

	fprintf( pFile, "skeleton\n" );
	for ( TimeValue tv = m_tvStart; tv <= m_tvTill; tv += m_tpf )
	{
		fprintf( pFile, "time %d\n", tv / GetTicksPerFrame() );
		procDumpFrameRotations.m_tvToDump = tv;
		(void)pexpiface->theScene->EnumTree( &procDumpFrameRotations );
	}
	fprintf( pFile, "end\n" );

	return TRUE;
}

BOOL SmdExportClass::DumpModel( FILE *pFile, ExpInterface *pexpiface )
{
	DumpModelTEP procDumpModel;
	procDumpModel.m_pfile = pFile;
	procDumpModel.m_phec  = this;
	fprintf( pFile, "triangles\n" );
	procDumpModel.m_tvToDump = m_tvStart;
	(void)pexpiface->theScene->EnumTree( &procDumpModel );
	fprintf( pFile, "end\n" );
	return TRUE;
}


#define ASSERT_AND_ABORT( f, sz ) \
	if ( !( f ) )                 \
	{                             \
		ASSERT_MBOX( FALSE, sz ); \
		cleanup();                \
		return TREE_ABORT;        \
	}

int CountNodesTEP::callback( INode *node )
{
	INode *pnode = node;

	ASSERT_MBOX( !( pnode )->IsRootNode(), "Encountered a root node!" );

	if ( ::FUndesirableNode( pnode ) )
	{
		::SetIndexOfINode( pnode, SmdExportClass::UNDESIRABLE_NODE_MARKER );
		return TREE_CONTINUE;
	}

	::SetIndexOfINode( pnode, m_cNodes );

	m_cNodes++;

	return TREE_CONTINUE;
}

int CollectNodesTEP::callback( INode *node )
{
	INode *pnode = node;

	ASSERT_MBOX( !( pnode )->IsRootNode(), "Encountered a root node!" );

	if ( ::FNodeMarkedToSkip( pnode ) )
		return TREE_CONTINUE;

	int iNode = ::GetIndexOfINode( pnode );
	ASSERT_MBOX( iNode >= 0 && iNode <= m_phec->m_imaxnodeMac - 1, "Bogus iNode" );

	TSTR strNodeName( pnode->GetName() );
	strcpy( m_phec->m_rgmaxnode[iNode].szNodeName, (char *)strNodeName );

	m_phec->m_rgmaxnode[iNode].mat3NodeTM   = pnode->GetNodeTM( 0  );
	m_phec->m_rgmaxnode[iNode].mat3ObjectTM = pnode->GetObjectTM( 0  );

	m_phec->m_rgmaxnode[iNode].imaxnodeParent = SmdExportClass::UNDESIRABLE_NODE_MARKER;

	return TREE_CONTINUE;
}

int DumpNodesTEP::callback( INode *pnode )
{
	ASSERT_MBOX( !( pnode )->IsRootNode(), "Encountered a root node!" );

	if ( ::FNodeMarkedToSkip( pnode ) )
		return TREE_CONTINUE;

	INode *pnodeParent;
	pnodeParent = pnode->GetParentNode();

	TSTR strNodeName( pnode->GetName() );
	BOOL fNodeIsRoot = pnodeParent->IsRootNode();

	int iNode       = ::GetIndexOfINode( pnode );
	int iNodeParent = ::GetIndexOfINode( pnodeParent, !fNodeIsRoot  );

	m_phec->m_rgmaxnode[iNode].imaxnodeParent = fNodeIsRoot ? SmdExportClass::UNDESIRABLE_NODE_MARKER : iNodeParent;

	if ( fNodeIsRoot )
		iNodeParent = -1;

	fprintf( m_pfile, "%3d \"%s\" %3d\n", iNode, strNodeName, iNodeParent );

	return TREE_CONTINUE;
}

int DumpFrameRotationsTEP::callback( INode *pnode )
{
	ASSERT_MBOX( !( pnode )->IsRootNode(), "Encountered a root node!" );

	if ( ::FNodeMarkedToSkip( pnode ) )
		return TREE_CONTINUE;

	int iNode = ::GetIndexOfINode( pnode );

	TSTR strNodeName( pnode->GetName() );

	INode *pnodeParent = pnode->GetParentNode();
	BOOL fNodeIsRoot   = pnodeParent->IsRootNode();

	Matrix3 mat3NodeTM   = pnode->GetNodeTM( m_tvToDump );
	Matrix3 mat3ParentTM = pnodeParent->GetNodeTM( m_tvToDump );
	mat3NodeTM.NoScale();
	mat3ParentTM.NoScale();
	Matrix3 mat3NodeLocalTM = mat3NodeTM * Inverse( mat3ParentTM );
	Point3 rowTrans         = mat3NodeLocalTM.GetTrans();

	AffineParts affparts;
	float rgflXYZRotations[3];

	decomp_affine( mat3NodeLocalTM, &affparts );
	QuatToEuler( affparts.q, rgflXYZRotations );

	float xRot = rgflXYZRotations[0];
	float yRot = rgflXYZRotations[1];
	float zRot = rgflXYZRotations[2];

	xRot = ::FlReduceRotation( xRot );
	yRot = ::FlReduceRotation( yRot );
	zRot = ::FlReduceRotation( zRot );

	fprintf( m_pfile, "%3d %f %f %f %f %f %f\n",
	         iNode,
	         rowTrans.x,
	         rowTrans.y,
	         rowTrans.z,
	         xRot,
	         yRot,
	         zRot );

	return TREE_CONTINUE;
}

Modifier *FindPhysiqueModifier( INode *nodePtr )
{
	Object *ObjectPtr = nodePtr->GetObjectRef();
	if ( !ObjectPtr )
		return NULL;

	if ( ObjectPtr->SuperClassID() == GEN_DERIVOB_CLASS_ID )
	{
		IDerivedObject *DerivedObjectPtr = static_cast< IDerivedObject * >( ObjectPtr );

		int ModStackIndex = 0;
		while ( ModStackIndex < DerivedObjectPtr->NumModifiers() )
		{
			Modifier *ModifierPtr = DerivedObjectPtr->GetModifier( ModStackIndex );

			if ( ModifierPtr->ClassID() == Class_ID( PHYSIQUE_CLASS_ID_A, PHYSIQUE_CLASS_ID_B ) )
			{
				return ModifierPtr;
			}
			ModStackIndex++;
		}
	}
	return NULL;
}


int DumpModelTEP::callback( INode *pnode )
{
	Object *pobj;
	int fHasMat = TRUE;

	m_mcExport  = NULL;
	m_phyExport = NULL;
	m_phyMod    = NULL;

	ASSERT_MBOX( !( pnode )->IsRootNode(), "Encountered a root node!" );

	if ( ::FNodeMarkedToSkip( pnode ) )
		return TREE_CONTINUE;

	int iNode = ::GetIndexOfINode( pnode );
	TSTR strNodeName( pnode->GetName() );

	if ( FStrEq( (char *)strNodeName, "Bip01 Footsteps" ) )
		return TREE_CONTINUE;

	pobj = pnode->GetObjectRef();
	if ( pobj->SuperClassID() == HELPER_CLASS_ID )
		return TREE_CONTINUE;

	INode *pnodeParent = pnode->GetParentNode();
	BOOL fNodeIsRoot   = pnodeParent->IsRootNode();

	Mtl *pmtlNode = pnode->GetMtl();
	if ( pmtlNode == NULL )
	{
		return TREE_CONTINUE;
		fHasMat = FALSE;
	}
	else if ( !( pmtlNode->ClassID() == Class_ID( MULTI_CLASS_ID, 0 ) && pmtlNode->IsMultiMtl() ) )
	{
		fHasMat = FALSE;
	}

	ObjectState os = pnode->EvalWorldState( m_tvToDump );
	pobj           = os.obj;
	TriObject *ptriobj;
	BOOL fConvertedToTriObject =
	    pobj->CanConvertToType( triObjectClassID ) &&
	    ( ptriobj = (TriObject *)pobj->ConvertToType( m_tvToDump, triObjectClassID ) ) != NULL;
	if ( !fConvertedToTriObject )
		return TREE_CONTINUE;
	Mesh *pmesh = &ptriobj->mesh;

	if ( pobj->SuperClassID() == HELPER_CLASS_ID )
	{
		sprintf( st_szDBG, "ERROR--Helper node %s has an attached mesh, and it shouldn't.", (char *)strNodeName );
		ASSERT_AND_ABORT( FALSE, st_szDBG );
	}

	pmesh->buildNormals();

	Matrix3 mat3ObjectTM = pnode->GetObjectTM( m_tvToDump );

	m_phyMod = FindPhysiqueModifier( pnode );
	if ( m_phyMod )
	{
		m_phyExport = (IPhysiqueExport *)m_phyMod->GetInterface( I_PHYINTERFACE );

		if ( m_phyExport )
		{
			m_mcExport = (IPhyContextExport *)m_phyExport->GetContextInterface( pnode );

			if ( m_mcExport )
			{
				m_mcExport->ConvertToRigid( TRUE );
			}
		}
	}

	int cFaces = pmesh->getNumFaces();
	for ( int iFace = 0; iFace < cFaces; iFace++ )
	{
		Face *pface       = &pmesh->faces[iFace];
		TVFace *ptvface   = &pmesh->tvFace[iFace];
		DWORD smGroupFace = pface->getSmGroup();

		DWORD iVertex0 = pface->getVert( 0 );
		DWORD iVertex1 = pface->getVert( 1 );
		DWORD iVertex2 = pface->getVert( 2 );
		ASSERT_AND_ABORT( (int)iVertex0 < pmesh->getNumVerts(), "Bogus Vertex 0 index" );
		ASSERT_AND_ABORT( (int)iVertex1 < pmesh->getNumVerts(), "Bogus Vertex 1 index" );
		ASSERT_AND_ABORT( (int)iVertex2 < pmesh->getNumVerts(), "Bogus Vertex 2 index" );

		Point3 pt3Vertex0 = pmesh->getVert( iVertex0 );
		Point3 pt3Vertex1 = pmesh->getVert( iVertex1 );
		Point3 pt3Vertex2 = pmesh->getVert( iVertex2 );

		RVertex *prvertex0 = pmesh->getRVertPtr( iVertex0 );
		RVertex *prvertex1 = pmesh->getRVertPtr( iVertex1 );
		RVertex *prvertex2 = pmesh->getRVertPtr( iVertex2 );

		Point3 pt3Vertex0Normal;
		Point3 pt3Vertex1Normal;
		Point3 pt3Vertex2Normal;
		if ( smGroupFace )
		{
			pt3Vertex0Normal = Pt3GetRVertexNormal( prvertex0, smGroupFace );
			pt3Vertex1Normal = Pt3GetRVertexNormal( prvertex1, smGroupFace );
			pt3Vertex2Normal = Pt3GetRVertexNormal( prvertex2, smGroupFace );
		}
		else
		{
			pt3Vertex0Normal = pmesh->getFaceNormal( iFace );
			pt3Vertex1Normal = pmesh->getFaceNormal( iFace );
			pt3Vertex2Normal = pmesh->getFaceNormal( iFace );
		}
		ASSERT_AND_ABORT( Length( pt3Vertex0Normal ) <= 1.1, "bogus orig normal 0" );
		ASSERT_AND_ABORT( Length( pt3Vertex1Normal ) <= 1.1, "bogus orig normal 1" );
		ASSERT_AND_ABORT( Length( pt3Vertex2Normal ) <= 1.1, "bogus orig normal 2" );

		TCHAR szBitmapName[256] = "null.bmp";
		if ( fHasMat )
		{
			MtlID mtlidFace = pface->getMatID();
			if ( mtlidFace >= pmtlNode->NumSubMtls() )
			{
				sprintf( st_szDBG, "ERROR--Bogus sub-material index %d in node %s; highest valid index is %d", mtlidFace, (char *)strNodeName, pmtlNode->NumSubMtls() - 1 );
				mtlidFace = 0;
			}
			Mtl *pmtlFace = pmtlNode->GetSubMtl( mtlidFace );
			ASSERT_AND_ABORT( pmtlFace != NULL, "NULL Sub-material returned" );

			if ( ( pmtlFace->ClassID() == Class_ID( MULTI_CLASS_ID, 0 ) && pmtlFace->IsMultiMtl() ) )
			{
				pmtlFace = pmtlFace->GetSubMtl( mtlidFace );
				ASSERT_AND_ABORT( pmtlFace != NULL, "NULL Sub-material returned" );
			}

			if ( !( pmtlFace->ClassID() == Class_ID( DMTL_CLASS_ID, 0 ) ) )
			{

				sprintf( st_szDBG,
				         "ERROR--Sub-material with index %d (used in node %s) isn't a 'default/standard' material [%x].",
				         mtlidFace,
				         (char *)strNodeName,
				         pmtlFace->ClassID() );
				ASSERT_AND_ABORT( FALSE, st_szDBG );
			}
			StdMat *pstdmtlFace = (StdMat *)pmtlFace;
			Texmap *ptexmap     = pstdmtlFace->GetSubTexmap( ID_DI );
			if ( ptexmap != NULL )
			{
				if ( !( ptexmap->ClassID() == Class_ID( BMTEX_CLASS_ID, 0 ) ) )
				{
					sprintf( st_szDBG,
					         "ERROR--Sub-material with index %d (used in node %s) doesn't have a bitmap as its diffuse texture.",
					         mtlidFace,
					         (char *)strNodeName );
					ASSERT_AND_ABORT( FALSE, st_szDBG );
				}
				BitmapTex *pbmptex = (BitmapTex *)ptexmap;
				strcpy( szBitmapName, pbmptex->GetMapName() );
				TSTR strPath, strFile;
				SplitPathFile( TSTR( szBitmapName ), &strPath, &strFile );
				strcpy( szBitmapName, strFile );
			}
		}

		UVVert UVvertex0( 0, 0, 0 );
		UVVert UVvertex1( 1, 0, 0 );
		UVVert UVvertex2( 0, 1, 0 );

		int numberMaps = pmesh->getNumMaps();
		for ( int mapIdx = 1; mapIdx < numberMaps; ++mapIdx )
		{
			if ( pmesh->getNumMapVerts( mapIdx ) )
			{
				UVvertex0 = pmesh->mapVerts( mapIdx )[pmesh->mapFaces( mapIdx )[iFace].getTVert( 0 )];
				UVvertex1 = pmesh->mapVerts( mapIdx )[pmesh->mapFaces( mapIdx )[iFace].getTVert( 1 )];
				UVvertex2 = pmesh->mapVerts( mapIdx )[pmesh->mapFaces( mapIdx )[iFace].getTVert( 2 )];
				break;
			}
		}




















		int iNodeV0, iNodeV1, iNodeV2;
		if ( m_mcExport )
		{
			iNodeV0 = InodeOfPhyVectex( iVertex0 );
			iNodeV1 = InodeOfPhyVectex( iVertex1 );
			iNodeV2 = InodeOfPhyVectex( iVertex2 );
		}
		else
		{
			iNodeV0 = iNode;
			iNodeV1 = iNode;
			iNodeV2 = iNode;
		}

		Point3 v0 = pt3Vertex0 * mat3ObjectTM;
		Point3 v1 = pt3Vertex1 * mat3ObjectTM;
		Point3 v2 = pt3Vertex2 * mat3ObjectTM;

		Matrix3 mat3ObjectNTM = mat3ObjectTM;
		mat3ObjectNTM.NoScale();
		ASSERT_AND_ABORT( Length( pt3Vertex0Normal ) <= 1.1, "bogus pre normal 0" );
		pt3Vertex0Normal = VectorTransform( mat3ObjectNTM, pt3Vertex0Normal );
		ASSERT_AND_ABORT( Length( pt3Vertex0Normal ) <= 1.1, "bogus post normal 0" );
		ASSERT_AND_ABORT( Length( pt3Vertex1Normal ) <= 1.1, "bogus pre normal 1" );
		pt3Vertex1Normal = VectorTransform( mat3ObjectNTM, pt3Vertex1Normal );
		ASSERT_AND_ABORT( Length( pt3Vertex1Normal ) <= 1.1, "bogus post normal 1" );
		ASSERT_AND_ABORT( Length( pt3Vertex2Normal ) <= 1.1, "bogus pre normal 2" );
		pt3Vertex2Normal = VectorTransform( mat3ObjectNTM, pt3Vertex2Normal );
		ASSERT_AND_ABORT( Length( pt3Vertex2Normal ) <= 1.1, "bogus post normal 2" );

		fprintf( m_pfile, "%s\n", szBitmapName );
		fprintf( m_pfile, "%3d %8.4f %8.4f %8.4f %8.4f %8.4f %8.4f %8.4f %8.4f\n", iNodeV0, v0.x, v0.y, v0.z, pt3Vertex0Normal.x, pt3Vertex0Normal.y, pt3Vertex0Normal.z, UVvertex0.x, UVvertex0.y );
		fprintf( m_pfile, "%3d %8.4f %8.4f %8.4f %8.4f %8.4f %8.4f %8.4f %8.4f\n", iNodeV1, v1.x, v1.y, v1.z, pt3Vertex1Normal.x, pt3Vertex1Normal.y, pt3Vertex1Normal.z, UVvertex1.x, UVvertex1.y );
		fprintf( m_pfile, "%3d %8.4f %8.4f %8.4f %8.4f %8.4f %8.4f %8.4f %8.4f\n", iNodeV2, v2.x, v2.y, v2.z, pt3Vertex2Normal.x, pt3Vertex2Normal.y, pt3Vertex2Normal.z, UVvertex2.x, UVvertex2.y );
	}

	cleanup();
	return TREE_CONTINUE;
}

void DumpModelTEP::cleanup( void )
{
	if ( m_phyMod && m_phyExport )
	{
		if ( m_mcExport )
		{
			m_phyExport->ReleaseContextInterface( m_mcExport );
			m_mcExport = NULL;
		}
		m_phyMod->ReleaseInterface( I_PHYINTERFACE, m_phyExport );
		m_phyExport = NULL;
		m_phyMod    = NULL;
	}
}

int DumpModelTEP::InodeOfPhyVectex( int iVertex )
{
	int iNode = 0;

	IPhyVertexExport *vtxExport = m_mcExport->GetVertexInterface( iVertex );

	if ( vtxExport )
	{
		if ( vtxExport->GetVertexType() & BLENDED_TYPE )
		{
		}
		else
		{
			INode *Bone = ( (IPhyRigidVertex *)vtxExport )->GetNode();

			iNode = GetIndexOfINode( Bone );
		}
		m_mcExport->ReleaseVertexInterface( vtxExport );
	}

	return iNode;
}

Point3 DumpModelTEP::Pt3GetRVertexNormal( RVertex *prvertex, DWORD smGroupFace )
{
	int cNormals = prvertex->rFlags & NORCT_MASK;

	ASSERT_MBOX( ( cNormals == 1 && prvertex->ern == NULL ) ||
	                 ( cNormals > 1 && prvertex->ern != NULL ),
	             "BOGUS RVERTEX" );

	if ( cNormals == 1 )
		return prvertex->rn.getNormal();
	else
	{
		int irn;
		for ( irn = 0; irn < cNormals; irn++ )
			if ( prvertex->ern[irn].getSmGroup() & smGroupFace )
				break;

		if ( irn >= cNormals )
		{
			irn = 0;
		}
		return prvertex->ern[irn].getNormal();
	}
}

static BOOL CALLBACK ExportOptionsDlgProc(
    HWND hDlg,
    UINT message,
    WPARAM wParam,
    LPARAM lParam )
{
	static SmdExportClass *pexp;
	switch ( message )
	{
	case WM_INITDIALOG:
		pexp = (SmdExportClass *)lParam;
		CheckRadioButton( hDlg, IDC_CHECK_SKELETAL, IDC_CHECK_REFFRAME, IDC_CHECK_SKELETAL );
		return FALSE;
	case WM_DESTROY:
		return FALSE;
	case WM_COMMAND:
		switch ( LOWORD( wParam ) )
		{
		case IDOK:
			pexp->m_fReferenceFrame = IsDlgButtonChecked( hDlg, IDC_CHECK_REFFRAME );
			EndDialog( hDlg, 1 );
			return TRUE;
		case IDCANCEL:
			EndDialog( hDlg, 0 );
			return TRUE;
		case IDC_CHECK_SKELETAL:
		case IDC_CHECK_REFFRAME:
			CheckRadioButton( hDlg, IDC_CHECK_SKELETAL, IDC_CHECK_REFFRAME, LOWORD( wParam ) );
			break;
		}
	}
	return FALSE;
}


typedef struct
{
	char szNodeName[SmdExportClass::MAX_NAME_CHARS];
	int iNode;
} NAMEMAP;
const int MAX_NAMEMAP = 512;
static NAMEMAP g_rgnm[MAX_NAMEMAP];

int GetIndexOfINode( INode *pnode, BOOL fAssertPropExists )
{
	TSTR strNodeName( pnode->GetName() );
	for ( int inm = 0; inm < g_inmMac; inm++ )
		if ( FStrEq( g_rgnm[inm].szNodeName, (char *)strNodeName ) )
			return g_rgnm[inm].iNode;
	if ( fAssertPropExists )
		ASSERT_MBOX( FALSE, "No NODEINDEXSTR property" );
	return -7777;
}

void SetIndexOfINode( INode *pnode, int inode )
{
	TSTR strNodeName( pnode->GetName() );
	NAMEMAP *pnm;
	int inm;
	for ( inm = 0; inm < g_inmMac; inm++ )
		if ( FStrEq( g_rgnm[inm].szNodeName, (char *)strNodeName ) )
			break;
	if ( inm < g_inmMac )
		pnm = &g_rgnm[inm];
	else
	{
		ASSERT_MBOX( g_inmMac < MAX_NAMEMAP, "NAMEMAP is full" );
		pnm = &g_rgnm[g_inmMac++];
		strcpy( pnm->szNodeName, (char *)strNodeName );
	}
	pnm->iNode = inode;
}

BOOL FUndesirableNode( INode *pnode )
{
	Object *pobj = pnode->GetObjectRef();

	if ( pobj->SuperClassID() == CAMERA_CLASS_ID )
		return TRUE;
	if ( pobj->SuperClassID() == LIGHT_CLASS_ID )
		return TRUE;

	return FALSE;

}

BOOL FNodeMarkedToSkip( INode *pnode )
{
	return ( ::GetIndexOfINode( pnode ) == SmdExportClass::UNDESIRABLE_NODE_MARKER );
}

static float FlReduceRotation( float fl )
{
	while ( fl >= TWOPI )
		fl -= TWOPI;
	while ( fl <= -TWOPI )
		fl += TWOPI;
	return fl;
}

bool SmdExportClass::hasStringPropertyValue(
    const char *propertyName,
    const char *propertyValue,
    Interface *ip )
{
	const PROPVARIANT *propertyVariant = getPropertyVariant( propertyName, ip );
	if ( !propertyVariant )
		return false;

	TCHAR buffer[80];
	VariantToString( propertyVariant, buffer, 80 );

	if ( strcmp( buffer, propertyValue ) == 0 )
		return true;
	return false;
}

const PROPVARIANT *SmdExportClass::getPropertyVariant(
    const char *propertyName,
    Interface *ip )
{
	TCHAR szBuf[80];
	int bufSize  = 80;
	int numProps = ip->GetNumProperties( PROPSET_USERDEFINED );

	for ( int i = 0; i < numProps; i++ )
	{
		const PROPSPEC *pPropSpec   = ip->GetPropertySpec( PROPSET_USERDEFINED, i );
		const PROPVARIANT *pPropVar = ip->GetPropertyVariant( PROPSET_USERDEFINED, i );

		if ( pPropSpec->ulKind == PRSPEC_PROPID )
			continue;
		_tcscpy( szBuf, TSTR( pPropSpec->lpwstr ) );

		if ( strcmp( propertyName, szBuf ) == 0 )
			return pPropVar;
	}

	return 0;
}

void SmdExportClass::VariantToString( const PROPVARIANT *pProp, TCHAR *szString, int bufSize )
{
	switch ( pProp->vt )
	{
	case VT_LPWSTR:
		_tcscpy( szString, TSTR( pProp->pwszVal ) );
		break;
	case VT_LPSTR:
		_tcscpy( szString, TSTR( pProp->pszVal ) );
		break;
	case VT_I4:
		_stprintf( szString, "%ld", pProp->lVal );
		break;
	case VT_R4:
		_stprintf( szString, "%f", pProp->fltVal );
		break;
	case VT_R8:
		_stprintf( szString, "%lf", pProp->dblVal );
		break;
	case VT_BOOL:
		_stprintf( szString, "%s", pProp->boolVal ? "YES" : "NO" );
		break;
	case VT_FILETIME:
		SYSTEMTIME sysTime;
		FileTimeToSystemTime( &pProp->filetime, &sysTime );
		GetDateFormat( LOCALE_SYSTEM_DEFAULT,
		               DATE_SHORTDATE,
		               &sysTime,
		               NULL,
		               szString,
		               bufSize );
		break;
	default:
		_tcscpy( szString, "" );
		break;
	}
}
