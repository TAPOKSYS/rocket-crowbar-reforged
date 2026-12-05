/***
 *
 *	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
 *
 ****/

#define CONSTRUCTOR
#define DESTRUCTOR

#define EXPORT_THIS __declspec( dllexport )

#define DEFAULT_EXT _T("smd")

#define FStrEq( sz1, sz2 ) ( strcmp( ( sz1 ), ( sz2 ) ) == 0 )

class SmdExportClass : public SceneExport
{
	friend BOOL CALLBACK ExportOptionsDlgProc( HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam );
	friend class DumpModelTEP;
	friend class DumpDeformsTEP;

  public:
	CONSTRUCTOR SmdExportClass( void );
	DESTRUCTOR ~SmdExportClass( void );

	virtual int ExtCount( void ) { return 1; }
	virtual const TCHAR *Ext( int i ) { return DEFAULT_EXT; }
	virtual const TCHAR *LongDesc( void ) { return _T("Valve Skeletal Model Exporter for 3D Studio Max"); }
	virtual const TCHAR *ShortDesc( void ) { return _T("Valve SMD"); }
	virtual const TCHAR *AuthorName( void ) { return _T("Valve, LLC"); }
	virtual const TCHAR *CopyrightMessage( void ) { return _T("Copyright (c) 1998, Valve LLC"); }
	virtual const TCHAR *OtherMessage1( void ) { return _T(""); }
	virtual const TCHAR *OtherMessage2( void ) { return _T(""); }
	virtual unsigned int Version( void ) { return 201; }
	virtual void ShowAbout( HWND hWnd ) { return; }
	virtual int DoExport( const TCHAR *name, ExpInterface *ei, Interface *i, BOOL suppressPrompts = FALSE, DWORD options = 0 );

	enum
	{
		MAX_NAME_CHARS          = 70,
		UNDESIRABLE_NODE_MARKER = -7777
	};

	typedef struct
	{
		char szNodeName[MAX_NAME_CHARS];
		Matrix3 mat3NodeTM;
		Matrix3 mat3ObjectTM;
		int imaxnodeParent;
		float xRotFirstFrame;
		float yRotFirstFrame;
		float zRotFirstFrame;
	} MaxNode;
	MaxNode *m_rgmaxnode;
	long m_imaxnodeMac;

	Interval m_intervalOfAnimation;
	TimeValue m_tvStart;
	TimeValue m_tvEnd;
	int m_tpf;

  protected:
	bool hasStringPropertyValue( const char *propertyName, const char *propertyValue, Interface *ip );
	const PROPVARIANT *getPropertyVariant( const char *propertyName, Interface *ip );
	void VariantToString( const PROPVARIANT *propertyVariant, TCHAR *buffer, int bufferSize );

  private:
	BOOL CollectNodes( ExpInterface *expiface );
	BOOL DumpBones( FILE *pFile, ExpInterface *pexpiface );
	BOOL DumpRotations( FILE *pFile, ExpInterface *pexpiface );
	BOOL DumpModel( FILE *pFile, ExpInterface *pexpiface );
	BOOL DumpDeforms( FILE *pFile, ExpInterface *pexpiface );

	BOOL m_fReferenceFrame;
};

class SmdExportClassDesc : public ClassDesc
{
  public:
	int IsPublic( void ) { return TRUE; }
	void *Create( BOOL loading = FALSE ) { return new SmdExportClass; }
	const TCHAR *ClassName( void ) { return _T("SmdExport"); }
	SClass_ID SuperClassID( void ) { return SCENE_EXPORT_CLASS_ID; }
	Class_ID ClassID( void ) { return Class_ID( 0x774a43fd, 0x794d2210 ); }
	const TCHAR *Category( void ) { return _T(""); }
};

class CountNodesTEP : public ITreeEnumProc
{
  public:
	virtual int callback( INode *node );
	int m_cNodes;
};

class CollectNodesTEP : public ITreeEnumProc
{
  public:
	virtual int callback( INode *node );
	SmdExportClass *m_phec;
};

class DumpNodesTEP : public ITreeEnumProc
{
  public:
	virtual int callback( INode *node );
	FILE *m_pfile;
	SmdExportClass *m_phec;
};

class DumpFrameRotationsTEP : public ITreeEnumProc
{
  public:
	virtual int callback( INode *node );
	void cleanup( void );
	FILE *m_pfile;
	TimeValue m_tvToDump;
	SmdExportClass *m_phec;
};

class DumpModelTEP : public ITreeEnumProc
{
  public:
	virtual int callback( INode *node );
	void cleanup( void );
	FILE *m_pfile;
	TimeValue m_tvToDump;
	SmdExportClass *m_phec;
	IPhyContextExport *m_mcExport;
	IPhysiqueExport *m_phyExport;
	Modifier *m_phyMod;

  private:
	int InodeOfPhyVectex( int iVertex0 );
	Point3 Pt3GetRVertexNormal( RVertex *prvertex, DWORD smGroupFace );
};
